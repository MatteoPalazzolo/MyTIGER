"""
Compositore per:   struct Chunk { uint8_t note; uint8_t time; };
                   struct Chunk song[128];

Codifica usata (modificala qui sotto se la tua libreria è diversa):
  note = numero MIDI (60 = C4, 69 = A4 = 440 Hz), 0 = pausa
  time = durata in "tick"; 1 tick = TICK_MS millisecondi (regolabile da GUI)

Uso CLI opzionale:
  python MyCOMPOSER.py input.mid [output.h] [--tick-ms 100]

Anteprima audio: winsound (Windows). Altrove l'anteprima è disattivata.
"""
import argparse
from bisect import bisect_right
import io
import math
import os
import re
import struct
import sys
import tempfile
import wave
import tkinter as tk
from tkinter import filedialog, messagebox

try:
    import winsound
except ImportError:
    winsound = None

MAX_CHUNKS = 128
FIRST_NOTE, LAST_NOTE = 48, 84          # C3 .. C6 mostrati sulla tastiera
NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
BLACK = {1, 3, 6, 8, 10}


# ---- codifica: cambia qui se la tua tabella note è diversa -----------------
def note_to_value(midi):
    return midi            # valore scritto nel campo `note` (0 = pausa)

def value_to_note(v):
    return v
# ---------------------------------------------------------------------------


def note_name(m):
    return "PAUSA" if m == 0 else f"{NAMES[m % 12]}{m // 12 - 1}"


def freq(m):
    return 440.0 * 2 ** ((m - 69) / 12)


RATE = 22050


def render_wav(chunks, tick_ms):
    """Genera in memoria un WAV mono 16 bit (onda quadra morbida) per i chunk dati."""
    frames = bytearray()
    for m, t in chunks:
        n = int(RATE * t * tick_ms / 1000)
        if m == 0:
            frames += b"\x00\x00" * n
            continue
        f = freq(m)
        fade = min(n // 2, int(RATE * 0.005))
        for i in range(n):
            a = 0.3
            if fade and i < fade:
                a *= i / fade
            elif fade and i > n - fade:
                a *= (n - i) / fade
            v = 1.0 if math.sin(2 * math.pi * f * i / RATE) >= 0 else -1.0
            frames += struct.pack("<h", int(32767 * a * v))
    buf = io.BytesIO()
    with wave.open(buf, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(bytes(frames))
    return buf.getvalue()


# ---- parser MIDI monofonico / singolo canale (solo stdlib) ----------------
def _read_vlq(data, pos, end):
    val = 0
    for _ in range(4):
        if pos >= end:
            raise ValueError("VLQ troncato nella traccia MIDI.")
        b = data[pos]
        pos += 1
        val = (val << 7) | (b & 0x7F)
        if not (b & 0x80):
            return val, pos
    raise ValueError("VLQ non valido (> 4 byte) nella traccia MIDI.")


def parse_midi_single_channel(data):
    """Restituisce (segments, info) da un file MIDI con un solo canale con note."""
    if len(data) < 14 or data[:4] != b"MThd":
        raise ValueError("File MIDI non valido (header MThd mancante).")

    hdr_len = struct.unpack_from(">I", data, 4)[0]
    if hdr_len < 6 or 8 + hdr_len > len(data):
        raise ValueError("Header MIDI troncato o non valido.")

    fmt, num_tracks, division = struct.unpack_from(">HHH", data, 8)
    if fmt not in (0, 1):
        raise ValueError(f"Formato MIDI {fmt} non supportato (ammessi 0 e 1).")

    if division & 0x8000:
        fps = -struct.unpack(">b", bytes([(division >> 8) & 0xFF]))[0]
        if fps == 29:
            fps = 29.97
        ticks_per_frame = division & 0xFF
        if fps <= 0 or ticks_per_frame == 0:
            raise ValueError("Divisione temporale SMPTE non valida.")
        smpte_ms_per_tick = 1000.0 / (fps * ticks_per_frame)
        tpqn = None
    else:
        if division == 0:
            raise ValueError("Divisione temporale MIDI non valida (0).")
        tpqn = division
        smpte_ms_per_tick = None

    offset = 8 + hdr_len
    tempo_events = []      # (abs_tick, seq, tempo_us)
    raw_events = []        # (abs_tick, prio, seq, ch, kind, note)
    note_channels = set()
    channel_end_tick = {}
    tempo_seq = 0
    ev_seq = 0

    for _ in range(num_tracks):
        if offset + 8 > len(data):
            raise ValueError("Traccia MIDI mancante o troncata.")
        chunk_id = data[offset:offset + 4]
        chunk_len = struct.unpack_from(">I", data, offset + 4)[0]
        offset += 8
        track_end = offset + chunk_len
        if track_end > len(data):
            raise ValueError("Chunk traccia MIDI troncato.")

        if chunk_id != b"MTrk":
            offset = track_end
            continue

        pos = offset
        abs_tick = 0
        running_status = None
        track_note_channels = set()

        while pos < track_end:
            delta, pos = _read_vlq(data, pos, track_end)
            abs_tick += delta

            if pos >= track_end:
                raise ValueError("Evento MIDI troncato.")
            first = data[pos]

            if first & 0x80:
                status = first
                pos += 1
                if status < 0xF0:
                    running_status = status
                elif status == 0xFF:
                    running_status = None
                    if pos >= track_end:
                        raise ValueError("Meta evento MIDI troncato.")
                    meta_type = data[pos]
                    pos += 1
                    length, pos = _read_vlq(data, pos, track_end)
                    if pos + length > track_end:
                        raise ValueError("Payload meta evento MIDI troncato.")
                    payload = data[pos:pos + length]
                    pos += length
                    if meta_type == 0x51 and length == 3:
                        tempo_us = (payload[0] << 16) | (payload[1] << 8) | payload[2]
                        tempo_events.append((abs_tick, tempo_seq, tempo_us))
                        tempo_seq += 1
                    elif meta_type == 0x2F:
                        break
                    continue
                elif status in (0xF0, 0xF7):
                    running_status = None
                    length, pos = _read_vlq(data, pos, track_end)
                    if pos + length > track_end:
                        raise ValueError("Evento SysEx troncato.")
                    pos += length
                    continue
                elif status in (0xF1, 0xF3):
                    running_status = None
                    if pos + 1 > track_end:
                        raise ValueError("Evento System Common troncato.")
                    pos += 1
                    continue
                elif status == 0xF2:
                    running_status = None
                    if pos + 2 > track_end:
                        raise ValueError("Evento Song Position troncato.")
                    pos += 2
                    continue
                elif status in (0xF4, 0xF5, 0xF6):
                    running_status = None
                    continue
                else:
                    # System Real-Time (0xF8..0xFE): 0 byte, non altera running_status
                    continue
            else:
                if running_status is None:
                    raise ValueError("Running status assente nel file MIDI.")
                status = running_status

            msg_type = status & 0xF0
            ch = status & 0x0F

            if msg_type in (0xC0, 0xD0):
                if pos + 1 > track_end:
                    raise ValueError("Dati evento MIDI troncati.")
                pos += 1
            else:
                if pos + 2 > track_end:
                    raise ValueError("Dati evento MIDI troncati.")
                d1 = data[pos] & 0x7F
                d2 = data[pos + 1] & 0x7F
                pos += 2

                if msg_type == 0x90 and d2 > 0:
                    note_channels.add(ch)
                    track_note_channels.add(ch)
                    raw_events.append((abs_tick, 1, ev_seq, ch, "on", d1))
                    ev_seq += 1
                elif msg_type == 0x80 or (msg_type == 0x90 and d2 == 0):
                    raw_events.append((abs_tick, 0, ev_seq, ch, "off", d1))
                    ev_seq += 1

        for ch in track_note_channels:
            channel_end_tick[ch] = max(channel_end_tick.get(ch, 0), abs_tick)

        offset = track_end

    if not note_channels:
        raise ValueError("Nessuna nota (Note On) trovata nel file MIDI.")
    if len(note_channels) > 1:
        ch_list = ", ".join(str(c + 1) for c in sorted(note_channels))
        raise ValueError(
            f"Il file MIDI usa {len(note_channels)} canali con note ({ch_list}). "
            "Sono supportati solo file MIDI con un singolo canale."
        )

    only_ch = next(iter(note_channels))

    # Mappa tempo -> millisecondi
    if smpte_ms_per_tick is not None:
        def tick_to_ms(t):
            return t * smpte_ms_per_tick
    else:
        tempo_events.sort(key=lambda item: (item[0], item[1]))
        breakpoints = [(0, 0.0, 500000)]  # default 120 BPM
        for tick, _, tempo_us in tempo_events:
            if tempo_us == 0:
                continue
            prev_tick, prev_ms, prev_tempo = breakpoints[-1]
            if tick == prev_tick:
                breakpoints[-1] = (tick, prev_ms, tempo_us)
            else:
                new_ms = prev_ms + (tick - prev_tick) * (prev_tempo / 1000.0) / tpqn
                breakpoints.append((tick, new_ms, tempo_us))
        bp_ticks = [bp[0] for bp in breakpoints]

        def tick_to_ms(t):
            idx = bisect_right(bp_ticks, t) - 1
            bt, bms, btempo = breakpoints[idx]
            return bms + (t - bt) * (btempo / 1000.0) / tpqn

    # Ordina gli eventi sul canale unico (Note Off prima di Note On allo stesso tick)
    ch_events = [ev for ev in raw_events if ev[3] == only_ch]
    ch_events.sort(key=lambda ev: (ev[0], ev[1], ev[2]))

    active = {}
    current_note = 0
    current_start_ms = 0.0
    segments = []
    had_overlap = False

    for abs_tick, _, _, _, kind, note in ch_events:
        t_ms = tick_to_ms(abs_tick)
        if kind == "on":
            active[note] = active.get(note, 0) + 1
            if len(active) > 1:
                had_overlap = True
        else:
            if note in active:
                if active[note] <= 1:
                    del active[note]
                else:
                    active[note] -= 1

        new_note = max(active) if active else 0
        if new_note != current_note:
            if t_ms > current_start_ms:
                segments.append((current_start_ms, t_ms, current_note))
            current_note = new_note
            current_start_ms = t_ms

    if current_note != 0:
        end_ms = tick_to_ms(channel_end_tick.get(only_ch, 0))
        if end_ms > current_start_ms:
            segments.append((current_start_ms, end_ms, current_note))

    return segments, {
        "channel": only_ch + 1,
        "format": fmt,
        "had_overlap": had_overlap,
    }


def quantize_segments(segments, tick_ms, max_chunks=MAX_CHUNKS):
    """Quantizza i segmenti (start_ms, end_ms, midi) in chunk (midi, tick)."""
    chunks = []
    prev_q = 0
    dropped_notes = 0

    for _, end_ms, midi in segments:
        end_q = int(round(end_ms / tick_ms))
        dur = end_q - prev_q
        if dur <= 0:
            if midi != 0:
                dropped_notes += 1
            continue
        prev_q = end_q

        # Unisce pause consecutive; mantiene separate note uguali consecutive
        if midi == 0 and chunks and chunks[-1][0] == 0:
            chunks[-1] = (0, chunks[-1][1] + dur)
        else:
            chunks.append((midi, dur))

    while chunks and chunks[-1][0] == 0:
        chunks.pop()

    # Spezza durate > 255 per restare nel range uint8_t
    split_chunks = []
    split_count = 0
    for midi, dur in chunks:
        while dur > 255:
            split_chunks.append((midi, 255))
            dur -= 255
            split_count += 1
        if dur > 0:
            split_chunks.append((midi, dur))

    total_chunks = len(split_chunks)
    return split_chunks[:max_chunks], {
        "dropped_notes": dropped_notes,
        "split_count": split_count,
        "truncated": total_chunks > max_chunks,
        "total_chunks": total_chunks,
    }


def midi_to_chunks(path, tick_ms, max_chunks=MAX_CHUNKS):
    with open(path, "rb") as f:
        data = f.read()
    segments, parse_info = parse_midi_single_channel(data)
    song, q_info = quantize_segments(segments, tick_ms, max_chunks)
    if not song:
        raise ValueError(
            "Nessuna nota rimasta dopo la quantizzazione. "
            "Prova ad abbassare il valore di '1 tick (ms)'."
        )
    info = {**parse_info, **q_info}
    return song, info


def format_midi_warnings(info):
    warnings = []
    if info["had_overlap"]:
        warnings.append("Note sovrapposte/accordi convertiti in monofonia (nota più alta).")
    if info["dropped_notes"]:
        warnings.append(
            f"{info['dropped_notes']} note troppo brevi scartate "
            "(abbassa '1 tick (ms)' per conservarle)."
        )
    if info["split_count"]:
        warnings.append(
            f"{info['split_count']} chunk aggiuntivi creati per durate > 255 tick."
        )
    if info["truncated"]:
        warnings.append(
            f"Canzone troncata da {info['total_chunks']} a {MAX_CHUNKS} chunk."
        )
    return warnings


def write_header(path, song):
    rows = [f"\t{{{note_to_value(m)}, {t}}}" for m, t in song]
    body = ",\n".join(rows)
    with open(path, "w", encoding="utf-8") as f:
        f.write(f"#define SONG_LEN {len(song)}\n\n")
        f.write(f"struct Chunk song[{MAX_CHUNKS}] = {{\n{body}\n}};\n")
        f.write("/* le posizioni oltre SONG_LEN sono azzerate dal compilatore */\n")
# ---------------------------------------------------------------------------


class App:
    def __init__(self, root):
        self.root = root
        root.title("Song composer - struct Chunk")
        self.song = []                  # lista di (midi, tick)
        self.playing = False
        self._jobs = []
        self._tmp = tempfile.mkdtemp(prefix="composer_")
        self._n = 0

        top = tk.Frame(root); top.pack(fill="x", padx=8, pady=6)
        tk.Label(top, text="Durata (tick):").pack(side="left")
        self.dur = tk.IntVar(value=4)
        for label, v in [("1", 1), ("2", 2), ("4", 4), ("8", 8), ("16", 16)]:
            tk.Radiobutton(top, text=label, variable=self.dur, value=v,
                           indicatoron=False, width=3).pack(side="left", padx=1)
        tk.Label(top, text=" custom:").pack(side="left")
        tk.Spinbox(top, from_=1, to=255, width=4, textvariable=self.dur).pack(side="left")
        tk.Label(top, text="   1 tick (ms):").pack(side="left")
        self.tick_ms = tk.IntVar(value=100)
        tk.Spinbox(top, from_=10, to=1000, increment=10, width=5,
                   textvariable=self.tick_ms).pack(side="left")
        tk.Button(top, text="Pausa", command=lambda: self.add(0)).pack(side="left", padx=10)

        # tastiera
        W, H = 28, 130
        n_white = sum(1 for m in range(FIRST_NOTE, LAST_NOTE + 1) if m % 12 not in BLACK)
        self.kb = tk.Canvas(root, width=n_white * W, height=H, bg="gray")
        self.kb.pack(padx=8)
        x = 0
        pos = {}
        for m in range(FIRST_NOTE, LAST_NOTE + 1):
            if m % 12 not in BLACK:
                r = self.kb.create_rectangle(x, 0, x + W, H, fill="white", outline="black")
                self.kb.create_text(x + W / 2, H - 10, text=note_name(m), font=("Arial", 7))
                self.kb.tag_bind(r, "<Button-1>", lambda e, m=m: self.add(m))
                pos[m] = x
                x += W
        for m in range(FIRST_NOTE, LAST_NOTE + 1):
            if m % 12 in BLACK:
                bx = pos[m - 1] + W - 9
                r = self.kb.create_rectangle(bx, 0, bx + 18, H * 0.6, fill="black")
                self.kb.tag_bind(r, "<Button-1>", lambda e, m=m: self.add(m))

        # lista
        mid = tk.Frame(root); mid.pack(fill="both", expand=True, padx=8, pady=6)
        self.lb = tk.Listbox(mid, height=14, font=("Consolas", 10), selectmode="extended")
        sb = tk.Scrollbar(mid, command=self.lb.yview)
        self.lb.config(yscrollcommand=sb.set)
        self.lb.pack(side="left", fill="both", expand=True); sb.pack(side="left", fill="y")

        btns = tk.Frame(mid); btns.pack(side="left", padx=6, anchor="n")
        for text, cmd in [("▶ Play", self.play), ("■ Stop", self.stop),
                          ("Elimina", self.delete), ("Su", lambda: self.move(-1)),
                          ("Giù", lambda: self.move(1)), ("Svuota", self.clear),
                          ("Esporta .h", self.export), ("Importa .h", self.load),
                          ("Importa .mid", self.load_midi),
                          ("MIDI → .h", self.convert_midi_to_h)]:
            tk.Button(btns, text=text, width=12, command=cmd).pack(pady=2)

        self.status = tk.Label(root, anchor="w"); self.status.pack(fill="x", padx=8)
        self.refresh()

    def _get_tick_ms(self):
        try:
            return max(1, int(self.tick_ms.get()))
        except (tk.TclError, ValueError):
            return 100

    # --- modifica ---
    def add(self, midi):
        if len(self.song) >= MAX_CHUNKS:
            messagebox.showwarning("Pieno", f"Massimo {MAX_CHUNKS} chunk.")
            return
        try:
            t = max(1, min(255, int(self.dur.get())))
        except (tk.TclError, ValueError):
            t = 4
        self.song.append((midi, t))
        self.refresh()
        self.lb.see("end")
        if midi and winsound and not self.playing:
            self._play_wav(render_wav([(midi, 2)], 100))

    def delete(self):
        for i in reversed(self.lb.curselection()):
            del self.song[i]
        self.refresh()

    def move(self, d):
        sel = self.lb.curselection()
        if len(sel) != 1:
            return
        i, j = sel[0], sel[0] + d
        if 0 <= j < len(self.song):
            self.song[i], self.song[j] = self.song[j], self.song[i]
            self.refresh(); self.lb.selection_set(j)

    def clear(self):
        if messagebox.askyesno("Svuota", "Cancellare tutta la canzone?"):
            self.song.clear(); self.refresh()

    def refresh(self):
        self.lb.delete(0, "end")
        for i, (m, t) in enumerate(self.song):
            self.lb.insert("end", f"{i:3d}  {note_name(m):6s} note={note_to_value(m):3d}  time={t}")
        total = sum(t for _, t in self.song)
        self.status.config(text=f"{len(self.song)}/{MAX_CHUNKS} chunk  |  {total} tick "
                                f"(~{total * self._get_tick_ms() / 1000:.1f} s)")

    # --- riproduzione ---
    def play(self):
        if not winsound:
            messagebox.showinfo("Audio", "Anteprima disponibile solo su Windows (winsound).")
            return
        if not self.song:
            return
        self.stop()
        tick = self._get_tick_ms()
        self._play_wav(render_wav(self.song, tick))
        self.playing = True
        start = 0
        for i, (_, t) in enumerate(self.song):
            self._jobs.append(self.root.after(start * tick, lambda i=i: self._show(i)))
            start += t
        self._jobs.append(self.root.after(start * tick, lambda: setattr(self, "playing", False)))

    def _play_wav(self, data):
        """winsound non permette memoria+async: uso un file temporaneo."""
        self._n += 1
        path = os.path.join(self._tmp, f"s{self._n}.wav")
        with open(path, "wb") as f:
            f.write(data)
        winsound.PlaySound(path, winsound.SND_FILENAME | winsound.SND_ASYNC)
        try:
            os.remove(os.path.join(self._tmp, f"s{self._n - 3}.wav"))
        except OSError:
            pass

    def _show(self, i):
        self.lb.selection_clear(0, "end")
        self.lb.selection_set(i)
        self.lb.see(i)

    def stop(self):
        for j in self._jobs:
            self.root.after_cancel(j)
        self._jobs.clear()
        self.playing = False
        if winsound:
            winsound.PlaySound(None, winsound.SND_PURGE)

    # --- file ---
    def export(self, initial_name="song.h"):
        path = filedialog.asksaveasfilename(defaultextension=".h", initialfile=initial_name,
                                            filetypes=[("Header C", "*.h"), ("Tutti", "*.*")])
        if not path:
            return
        write_header(path, self.song)

    def load(self):
        path = filedialog.askopenfilename(filetypes=[("Header C", "*.h"), ("Tutti", "*.*")])
        if not path:
            return
        with open(path, encoding="utf-8") as f:
            text = f.read()
        pairs = re.findall(r"\{\s*(\d+)\s*,\s*(\d+)\s*\}", text)
        self.song = [(value_to_note(int(n)), int(t)) for n, t in pairs][:MAX_CHUNKS]
        self.refresh()

    def _import_midi_file(self, path):
        tick_ms = self._get_tick_ms()
        try:
            song, info = midi_to_chunks(path, tick_ms, MAX_CHUNKS)
        except Exception as exc:
            messagebox.showerror("Errore import MIDI", str(exc))
            return None

        self.stop()
        self.song = song
        self.refresh()

        warnings = format_midi_warnings(info)
        if warnings:
            messagebox.showwarning(
                "MIDI importato con avvisi",
                f"Canale MIDI: {info['channel']} (formato {info['format']})\n"
                f"Chunk caricati: {len(song)}/{MAX_CHUNKS}\n\n"
                + "\n".join(f"• {w}" for w in warnings),
            )
        return song, info

    def load_midi(self):
        path = filedialog.askopenfilename(
            filetypes=[("File MIDI", "*.mid *.midi"), ("Tutti", "*.*")]
        )
        if not path:
            return
        self._import_midi_file(path)

    def convert_midi_to_h(self):
        path = filedialog.askopenfilename(
            filetypes=[("File MIDI", "*.mid *.midi"), ("Tutti", "*.*")]
        )
        if not path:
            return
        if self._import_midi_file(path) is None:
            return
        default_h = os.path.splitext(os.path.basename(path))[0] + ".h"
        self.export(initial_name=default_h)


def main():
    parser = argparse.ArgumentParser(
        description="Composer GUI e convertitore MIDI (1 canale) -> header C (.h)"
    )
    parser.add_argument("midi", nargs="?", help="File MIDI (.mid/.midi) da convertire")
    parser.add_argument("output", nargs="?", help="File header C (.h) di output")
    parser.add_argument("--tick-ms", type=int, default=100,
                        help="Durata di 1 tick in millisecondi (default: 100)")
    args = parser.parse_args()

    if args.midi:
        if args.tick_ms < 1:
            parser.error("--tick-ms deve essere >= 1")
        out_path = args.output or (os.path.splitext(args.midi)[0] + ".h")
        try:
            song, info = midi_to_chunks(args.midi, args.tick_ms, MAX_CHUNKS)
            write_header(out_path, song)
        except Exception as exc:
            print(f"Errore: {exc}", file=sys.stderr)
            sys.exit(1)
        print(
            f"Convertito '{args.midi}' (canale {info['channel']}) -> "
            f"'{out_path}' ({len(song)}/{MAX_CHUNKS} chunk)"
        )
        for w in format_midi_warnings(info):
            print(f"Avviso: {w}")
        return

    root = tk.Tk()
    App(root)
    root.mainloop()


if __name__ == "__main__":
    main()