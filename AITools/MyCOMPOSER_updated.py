"""
Compositore e convertitore MIDI multi-traccia per il formato MyMUSIC.h:

    typedef struct {
        uint8_t midi_note;
        uint8_t duration;
        uint8_t velocity;
    } MyMUSIC_chunk_t;

    typedef struct {
        const MyAUDIO_samples_buffer_t *track_samples;
        const MyMUSIC_chunk_t *chunks;
        uint32_t track_len;
    } MyMUSIC_track_t;

    typedef struct {
        uint32_t song_len;
        uint16_t song_bpm;
        const MyMUSIC_track_t tracks[MYMUSIC_MAX_TRACKS];
    } MyMUSIC_song_t;

Codifica usata:
  midi_note = numero MIDI (60 = C4, 69 = A4 = 440 Hz), 0 = pausa
  duration  = durata in "tick" (1..255); in MyMUSIC.c: 1 tick = 60000 / song_bpm ms
  velocity  = dinamica MIDI (0..127; 0 per le pause)
  track_samples = lasciato a NULL (usa il default configurato in MyMUSIC_play_song)

Uso CLI:
  python MyCOMPOSER_updated.py input.mid [output.h] --tracks 4 [--tick-ms 50]
                               [--max-chunks 0] [--name song] [--channels 1,2,3]
                               [--include-drums] [--stdout]

Uso come modulo Python:
  from MyCOMPOSER_updated import midi_to_song, render_song_header, write_song_header
  tracks, info = midi_to_song("melody.mid", tick_ms=50, num_tracks=4)
  header_text = render_song_header(tracks, info["song_bpm"], song_name="melody")

Anteprima audio GUI: winsound (Windows). Altrove l'anteprima è disattivata.
"""
import argparse
from bisect import bisect_right
from collections import defaultdict, deque
import io
import math
import os
import re
import struct
import sys
import tempfile
import wave

try:
    import winsound
except ImportError:
    winsound = None

try:
    import tkinter as tk
    from tkinter import filedialog, messagebox
except ImportError:
    tk = None
    filedialog = None
    messagebox = None

TIME_UNIT_NUM_MS = 60000
DEFAULT_NUM_TRACKS = 4          # corrisponde a MYMUSIC_MAX_TRACKS in MyMUSIC.h
DEFAULT_MAX_CHUNKS = 0          # 0 = illimitato (MyMUSIC_track_t usa puntatore + track_len)
DEFAULT_TICK_MS = 100
DEFAULT_VELOCITY = 100          # velocity predefinita per inserimento manuale / header legacy
MYMUSIC_MAX_TRACKS = 4
MIDI_MAX = 127
MIDI_MAX_VELOCITY = 127         # velocity MIDI standard a 7 bit (0..127)
DRUM_CHANNEL = 9                # canale MIDI 10 (indicizzato da 0)

FIRST_NOTE, LAST_NOTE = 48, 84  # C3 .. C6 mostrati sulla tastiera GUI
NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
BLACK = {1, 3, 6, 8, 10}

_CHUNK_RE = re.compile(r"\{\s*(\d+)\s*,\s*(\d+)(?:\s*,\s*(\d+))?\s*\}")


# ---- codifica: cambia qui se la tua tabella note è diversa -----------------
def note_to_value(midi):
    return midi            # valore scritto nel campo `midi_note` (0 = pausa)


def value_to_note(v):
    return v
# ---------------------------------------------------------------------------


def clamp_velocity(vel, midi_note=None):
    """Limita la velocity a [0..MIDI_MAX_VELOCITY] e forza 0 per le pause."""
    if midi_note == 0:
        return 0
    return max(0, min(MIDI_MAX_VELOCITY, int(vel)))


def _unpack_chunk(chunk):
    """Estrae (midi_note, duration, velocity) da chunk a 2 (legacy) o 3 elementi."""
    if len(chunk) == 2:
        m, dur = chunk
        return m, dur, 0 if m == 0 else DEFAULT_VELOCITY
    m, dur, vel = chunk
    return m, dur, clamp_velocity(vel, m)


def note_name(m):
    return "PAUSA" if m == 0 else f"{NAMES[m % 12]}{m // 12 - 1}"


def freq(m):
    return 440.0 * 2 ** ((m - 69) / 12)


def tick_ms_to_bpm(tick_ms):
    """Converte la durata di 1 tick (ms) nel song_bpm usato da MyMUSIC.c (60000 / bpm)."""
    tick_ms = max(1, int(tick_ms))
    bpm = int(round(TIME_UNIT_NUM_MS / tick_ms))
    return max(1, min(TIME_UNIT_NUM_MS, bpm))


def bpm_to_effective_tick_ms(bpm):
    """Durata effettiva di 1 tick (ms) secondo la divisione intera in MyMUSIC.c."""
    bpm = max(1, int(bpm))
    return max(1, TIME_UNIT_NUM_MS // bpm)


def sanitize_c_identifier(name, default="song"):
    """Converte una stringa in un identificatore C valido in minuscolo."""
    cleaned = re.sub(r"[^0-9a-zA-Z_]+", "_", name).strip("_").lower()
    if not cleaned:
        return default
    if cleaned[0].isdigit():
        cleaned = f"song_{cleaned}"
    return cleaned


RATE = 22050


def render_wav(tracks, tick_ms):
    """Genera in memoria un WAV mono 16 bit mixando una o più tracce."""
    if not tracks:
        tracks = [[]]
    # Supporta anche chiamata legacy con lista singola di tuple [(midi, dur[, vel]), ...]
    if tracks and isinstance(tracks[0], tuple):
        tracks = [tracks]

    active_tracks = [t for t in tracks if t]
    if not active_tracks:
        buf = io.BytesIO()
        with wave.open(buf, "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(RATE)
            w.writeframes(b"")
        return buf.getvalue()

    total_ticks = max(sum(_unpack_chunk(c)[1] for c in t) for t in active_tracks)
    total_samples = int(RATE * total_ticks * tick_ms / 1000)
    mix = [0.0] * total_samples
    gain = 0.6 / max(1, len(active_tracks))

    for track in active_tracks:
        pos = 0
        for chunk in track:
            m, dur, vel = _unpack_chunk(chunk)
            n = int(RATE * dur * tick_ms / 1000)
            if m == 0 or vel <= 0 or n <= 0:
                pos += max(0, n)
                continue
            f = freq(m)
            # Curva quadratica GM2: (velocity / 127)^2
            vel_norm = vel / MIDI_MAX_VELOCITY
            note_gain = gain * (vel_norm ** 2)
            fade = min(n // 2, int(RATE * 0.005))
            end = min(total_samples, pos + n)
            for i in range(end - pos):
                a = note_gain
                if fade and i < fade:
                    a *= i / fade
                elif fade and i > n - fade:
                    a *= (n - i) / fade
                v = 1.0 if math.sin(2 * math.pi * f * i / RATE) >= 0 else -1.0
                mix[pos + i] += a * v
            pos += n

    frames = bytearray()
    for sample in mix:
        clamped = max(-1.0, min(1.0, sample))
        frames += struct.pack("<h", int(32767 * clamped))

    buf = io.BytesIO()
    with wave.open(buf, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(bytes(frames))
    return buf.getvalue()


# ---- parser MIDI multi-canale / polifonico (solo stdlib) ------------------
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


def parse_midi_notes(data, include_drums=False, selected_channels=None):
    """Estrae intervalli nota (start_ms, end_ms, midi_note, channel, velocity)
    da file MIDI formato 0 o 1 senza dipendenze esterne.
    selected_channels: insieme opzionale di canali indicizzati da 0 (0..15).
    """
    if len(data) < 14 or data[:4] != b"MThd":
        raise ValueError("File MIDI non valido (header MThd mancante).")

    hdr_len = struct.unpack_from(">I", data, 4)[0]
    if hdr_len < 6 or 8 + hdr_len > len(data):
        raise ValueError("Header MIDI troncato o non valido.")

    fmt, num_midi_tracks, division = struct.unpack_from(">HHH", data, 8)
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
    tempo_events = []          # (abs_tick, seq, tempo_us)
    raw_events = []            # (abs_tick, prio, seq, ch, kind, note, vel)
    all_note_channels = set()
    channel_end_tick = {}
    song_end_tick = 0
    tempo_seq = 0
    ev_seq = 0

    for _ in range(num_midi_tracks):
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
                    all_note_channels.add(ch)
                    track_note_channels.add(ch)
                    if 1 <= d1 <= MIDI_MAX:
                        raw_events.append((abs_tick, 1, ev_seq, ch, "on", d1, d2))
                        ev_seq += 1
                elif msg_type == 0x80 or (msg_type == 0x90 and d2 == 0):
                    if 1 <= d1 <= MIDI_MAX:
                        raw_events.append((abs_tick, 0, ev_seq, ch, "off", d1, 0))
                        ev_seq += 1

        song_end_tick = max(song_end_tick, abs_tick)
        for ch in track_note_channels:
            channel_end_tick[ch] = max(channel_end_tick.get(ch, 0), abs_tick)

        offset = track_end

    if not all_note_channels:
        raise ValueError("Nessuna nota (Note On) trovata nel file MIDI.")

    skipped_drums = False
    allowed_channels = set(all_note_channels)
    if selected_channels is not None:
        allowed_channels &= set(selected_channels)
        if not allowed_channels:
            avail = ", ".join(str(c + 1) for c in sorted(all_note_channels))
            raise ValueError(
                f"Nessuno dei canali richiesti contiene note (disponibili: {avail})."
            )
    elif not include_drums and DRUM_CHANNEL in allowed_channels:
        allowed_channels.remove(DRUM_CHANNEL)
        skipped_drums = True
        if not allowed_channels:
            raise ValueError(
                "Il file MIDI contiene solo note sul canale batteria (10). "
                "Usa --include-drums per convertirlo comunque."
            )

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

    # Ordina tutti gli eventi (Note Off prima di Note On allo stesso tick)
    filtered_events = [ev for ev in raw_events if ev[3] in allowed_channels]
    filtered_events.sort(key=lambda ev: (ev[0], ev[1], ev[2]))

    active_notes = defaultdict(deque)   # (ch, note) -> deque[(start_ms, vel)]
    notes = []                          # (start_ms, end_ms, midi_note, ch, vel)

    for abs_tick, _, _, ch, kind, note, vel in filtered_events:
        t_ms = tick_to_ms(abs_tick)
        key = (ch, note)
        if kind == "on":
            active_notes[key].append((t_ms, vel))
        else:
            if active_notes[key]:
                start_ms, on_vel = active_notes[key].popleft()
                if t_ms > start_ms:
                    notes.append((start_ms, t_ms, note, ch, on_vel))

    # Chiudi eventuali note lasciate aperte a fine traccia
    for (ch, note), queue in active_notes.items():
        end_ms = tick_to_ms(channel_end_tick.get(ch, song_end_tick))
        while queue:
            start_ms, on_vel = queue.popleft()
            if end_ms > start_ms:
                notes.append((start_ms, end_ms, note, ch, on_vel))

    if not notes:
        raise ValueError("Nessuna nota con durata positiva trovata nel file MIDI.")

    notes.sort(key=lambda item: (item[0], -item[2], -item[4], item[3]))
    return notes, {
        "format": fmt,
        "midi_tracks": num_midi_tracks,
        "channels_all": sorted(c + 1 for c in all_note_channels),
        "channels_used": sorted(c + 1 for c in allowed_channels),
        "skipped_drums": skipped_drums,
        "initial_bpm": round(60000000.0 / (tempo_events[0][2] if tempo_events else 500000))
        if smpte_ms_per_tick is None else None,
    }


def allocate_voices(notes, tick_ms, num_tracks):
    """Distribuisce le note quantizzate su `num_tracks` tracce monofoniche sincronizzate.

    - Mantiene affinità di canale quando una traccia libera è disponibile.
    - Allo stesso tick, assegna prima la nota più acuta (melodia -> traccia 0).
    - Se tutte le tracce sono occupate, protegge la nota più acuta (melodia)
      e quella più grave (basso), sacrificando/troncando una voce interna o più vecchia.
    - Preserva la velocity MIDI (mantenendo la più alta in caso di unisono unito).
    """
    if num_tracks < 1:
        raise ValueError("Il numero di tracce deve essere >= 1.")

    quantized = []
    dropped_short = 0
    for start_ms, end_ms, midi_note, ch, vel in notes:
        s_q = int(round(start_ms / tick_ms))
        e_q = int(round(end_ms / tick_ms))
        if e_q <= s_q:
            dropped_short += 1
            continue
        quantized.append((s_q, e_q, midi_note, ch, clamp_velocity(vel, midi_note)))

    if not quantized:
        raise ValueError(
            "Nessuna nota rimasta dopo la quantizzazione. "
            "Prova ad abbassare il valore di '1 tick (ms)'."
        )

    # Ordina: prima le note che iniziano prima, a parità la più acuta ha priorità
    quantized.sort(key=lambda item: (item[0], -item[2], -item[4], item[3]))

    # Pre-assegna un canale "di casa" alle tracce (se presenti canali multipli)
    ch_counts = defaultdict(int)
    for _, _, _, ch, _ in quantized:
        ch_counts[ch] += 1
    ordered_channels = sorted(ch_counts.keys())

    track_notes = [[] for _ in range(num_tracks)]   # [s_q, e_q, midi, ch, vel]
    track_home_ch = [None] * num_tracks
    if len(ordered_channels) <= num_tracks:
        for idx, ch in enumerate(ordered_channels):
            track_home_ch[idx] = ch

    stolen_count = 0
    dropped_poly = 0
    merged_unison = 0

    for s_q, e_q, midi_note, ch, vel in quantized:
        # 1. Cerca una traccia libera al tick s_q
        free_same_ch = []
        free_unassigned = []
        free_other = []
        for t in range(num_tracks):
            last_end = track_notes[t][-1][1] if track_notes[t] else 0
            if last_end <= s_q:
                if track_home_ch[t] == ch:
                    free_same_ch.append(t)
                elif track_home_ch[t] is None:
                    free_unassigned.append(t)
                else:
                    free_other.append(t)

        chosen = None
        if free_same_ch:
            chosen = free_same_ch[0]
        elif free_unassigned:
            chosen = free_unassigned[0]
            track_home_ch[chosen] = ch
        elif free_other:
            chosen = free_other[0]

        if chosen is not None:
            track_notes[chosen].append([s_q, e_q, midi_note, ch, vel])
            continue

        # 2. Tutte le tracce sono occupate: se esiste già identica nota allo stesso tick, uniscila
        merged = False
        for t in range(num_tracks):
            cur = track_notes[t][-1]
            if cur[0] == s_q and cur[2] == midi_note:
                cur[1] = max(cur[1], e_q)
                cur[4] = max(cur[4], vel)
                merged_unison += 1
                merged = True
                break
        if merged:
            continue

        # 3. Gestione polifonia in eccesso: proteggi nota più acuta e più grave
        active_pitches = [track_notes[t][-1][2] for t in range(num_tracks)] + [midi_note]
        highest = max(active_pitches)
        lowest = min(active_pitches)

        candidates = []
        for t in range(num_tracks):
            prev_s, prev_e, prev_m, _, _ = track_notes[t][-1]
            protected = (prev_m == highest or prev_m == lowest) and num_tracks >= 2
            if prev_m == highest and active_pitches.count(highest) > 1:
                protected = False
            if prev_m == lowest and active_pitches.count(lowest) > 1:
                protected = False
            if not protected:
                # Preferisci rubare note iniziate prima (più vecchie), poi quelle con fine più vicina
                candidates.append((prev_s, prev_e, t))

        new_is_inner = (lowest < midi_note < highest) if num_tracks >= 2 else False
        if not candidates or (new_is_inner and all(track_notes[t][-1][0] == s_q for t in range(num_tracks))):
            dropped_poly += 1
            continue

        candidates.sort()
        victim_t = candidates[0][2]
        victim = track_notes[victim_t][-1]
        if victim[0] < s_q:
            victim[1] = s_q   # tronca la nota precedente senza sovrapposizioni
            stolen_count += 1
        else:
            track_notes[victim_t].pop()
            dropped_poly += 1
        track_notes[victim_t].append([s_q, e_q, midi_note, ch, vel])

    # Compatta eventuali tracce vuote alla fine preservando l'ordine delle altre
    non_empty = [tn for tn in track_notes if tn]
    while len(non_empty) < num_tracks:
        non_empty.append([])

    return non_empty, {
        "dropped_short": dropped_short,
        "stolen_voices": stolen_count,
        "dropped_polyphony": dropped_poly,
        "merged_unison": merged_unison,
        "populated_tracks": sum(1 for tn in non_empty if tn),
    }


def track_notes_to_chunks(note_list, max_chunks=DEFAULT_MAX_CHUNKS):
    """Converte una lista non sovrapposta di [start_q, end_q, midi, ch, vel]
    in chunk (midi_note, duration, velocity) con duration in [1..255] e velocity in [0..127].
    """
    raw_chunks = []
    cursor = 0

    for s_q, e_q, midi_note, _, vel in note_list:
        if s_q > cursor:
            raw_chunks.append((0, s_q - cursor, 0))
        dur = e_q - s_q
        if dur > 0:
            raw_chunks.append((midi_note, dur, clamp_velocity(vel, midi_note)))
            cursor = e_q

    # Unisce pause consecutive; mantiene separate note identiche consecutive
    merged = []
    for midi_note, dur, vel in raw_chunks:
        if midi_note == 0 and merged and merged[-1][0] == 0:
            merged[-1] = (0, merged[-1][1] + dur, 0)
        else:
            merged.append((midi_note, dur, vel))

    while merged and merged[-1][0] == 0:
        merged.pop()

    # Spezza durate > 255 per il tipo uint8_t mantenendo la velocity originale
    split_chunks = []
    split_count = 0
    for midi_note, dur, vel in merged:
        while dur > 255:
            split_chunks.append((midi_note, 255, vel))
            dur -= 255
            split_count += 1
        if dur > 0:
            split_chunks.append((midi_note, dur, vel))

    truncated = False
    orig_len = len(split_chunks)
    if max_chunks and max_chunks > 0 and orig_len > max_chunks:
        split_chunks = split_chunks[:max_chunks]
        truncated = True

    return split_chunks, split_count, truncated, orig_len


def midi_to_song(
    path,
    tick_ms=DEFAULT_TICK_MS,
    num_tracks=DEFAULT_NUM_TRACKS,
    max_chunks=DEFAULT_MAX_CHUNKS,
    include_drums=False,
    selected_channels=None,
):
    """Legge un file MIDI e restituisce (tracks, info).

    tracks: lista di lunghezza `num_tracks`, ciascuna contenente chunk (midi_note, duration, velocity).
    info:   dizionario con song_bpm, effective_tick_ms, song_len, total_ticks e diagnostica.
    """
    if num_tracks < 1:
        raise ValueError("Il numero di tracce deve essere >= 1.")

    song_bpm = tick_ms_to_bpm(tick_ms)
    effective_tick_ms = bpm_to_effective_tick_ms(song_bpm)

    with open(path, "rb") as f:
        data = f.read()

    notes, parse_info = parse_midi_notes(
        data,
        include_drums=include_drums,
        selected_channels=selected_channels,
    )
    allocated, alloc_info = allocate_voices(notes, effective_tick_ms, num_tracks)

    tracks = []
    total_splits = 0
    truncated_tracks = []
    for idx, note_list in enumerate(allocated):
        chunks, split_count, truncated, orig_len = track_notes_to_chunks(
            note_list, max_chunks=max_chunks
        )
        tracks.append(chunks)
        total_splits += split_count
        if truncated:
            truncated_tracks.append((idx, orig_len, max_chunks))

    if not any(tracks):
        raise ValueError(
            "Nessuna nota rimasta dopo la quantizzazione. "
            "Prova ad abbassare il valore di '1 tick (ms)'."
        )

    track_lens = [len(t) for t in tracks]
    total_ticks = max((sum(d for _, d, _ in t) for t in tracks), default=0)

    info = {
        **parse_info,
        **alloc_info,
        "num_tracks": num_tracks,
        "requested_tick_ms": tick_ms,
        "effective_tick_ms": effective_tick_ms,
        "song_bpm": song_bpm,
        "track_lens": track_lens,
        "song_len": max(track_lens) if track_lens else 0,
        "total_ticks": total_ticks,
        "split_count": total_splits,
        "truncated_tracks": truncated_tracks,
    }
    return tracks, info


def format_midi_warnings(info):
    warnings = []
    if info["num_tracks"] > MYMUSIC_MAX_TRACKS:
        warnings.append(
            f"Richieste {info['num_tracks']} tracce ma MYMUSIC_MAX_TRACKS in MyMUSIC.h è "
            f"{MYMUSIC_MAX_TRACKS}: aggiorna la macro in MyMUSIC.h."
        )
    if info.get("skipped_drums"):
        warnings.append("Canale batteria (10) ignorato (usa --include-drums per includerlo).")
    if info.get("effective_tick_ms") != info.get("requested_tick_ms"):
        warnings.append(
            f"tick_ms arrotondato da {info['requested_tick_ms']} ms a "
            f"{info['effective_tick_ms']} ms per corrispondere a song_bpm={info['song_bpm']} "
            "(60000 / song_bpm)."
        )
    if info.get("dropped_short"):
        warnings.append(
            f"{info['dropped_short']} note troppo brevi scartate "
            "(abbassa '1 tick (ms)' per conservarle)."
        )
    if info.get("stolen_voices"):
        warnings.append(
            f"{info['stolen_voices']} note precedenti troncate per polifonia > "
            f"{info['num_tracks']} tracce."
        )
    if info.get("dropped_polyphony"):
        warnings.append(
            f"{info['dropped_polyphony']} note interne scartate per polifonia > "
            f"{info['num_tracks']} tracce."
        )
    if info.get("merged_unison"):
        warnings.append(
            f"{info['merged_unison']} note identiche simultanee unite (unisono)."
        )
    if info.get("split_count"):
        warnings.append(
            f"{info['split_count']} chunk aggiuntivi creati per durate > 255 tick."
        )
    for idx, orig_len, cap in info.get("truncated_tracks", []):
        warnings.append(f"Traccia {idx} troncata da {orig_len} a {cap} chunk.")
    return warnings


def _format_chunk_array(chunks, chunks_per_line=8):
    items = [
        f"{{{note_to_value(m)}, {d}, {clamp_velocity(v, m)}}}"
        for m, d, v in (_unpack_chunk(c) for c in chunks)
    ]
    lines = []
    for i in range(0, len(items), chunks_per_line):
        lines.append("\t" + ", ".join(items[i:i + chunks_per_line]))
    return ",\n".join(lines)


def render_song_header(
    tracks,
    song_bpm,
    song_name="song",
    source_name=None,
    info=None,
    chunks_per_line=8,
):
    """Restituisce il contenuto completo del file header C nel formato MyMUSIC.h."""
    ident = sanitize_c_identifier(song_name)
    upper = ident.upper()
    num_tracks = len(tracks)
    track_lens = [len(t) for t in tracks]
    song_len = max(track_lens) if track_lens else 0
    total_ticks = max((sum(_unpack_chunk(c)[1] for c in t) for t in tracks), default=0)
    eff_ms = bpm_to_effective_tick_ms(song_bpm)
    duration_s = total_ticks * eff_ms / 1000.0
    populated = sum(1 for l in track_lens if l > 0)

    lines = [
        "#pragma once",
        "#include <stddef.h>",
        '#include "MyMUSIC.h"',
        "",
        "/* Generated by MyCOMPOSER_updated.py"
        + (f" from '{source_name}'" if source_name else ""),
        f" * Tracks generated: {num_tracks} (populated: {populated})",
        f" * song_bpm = {song_bpm}  (MyMUSIC.c tick = 60000 / {song_bpm} = {eff_ms} ms)",
        f" * Total duration: {total_ticks} ticks (~{duration_s:.2f} s)",
        " * Chunk layout: {midi_note, duration, velocity} (velocity: 0..127, 0 for rests).",
        " * track_samples is left NULL (configure per track or rely on MyMUSIC default).",
        " * Arrays are static const to live in Flash and prevent L6200E duplicate symbols.",
        " */",
        "",
        f"#if MYMUSIC_MAX_TRACKS < {num_tracks}",
        f'#error "MYMUSIC_MAX_TRACKS in MyMUSIC.h must be >= {num_tracks} for {ident}_song"',
        "#endif",
        "",
        f"#define {upper}_TRACK_COUNT {num_tracks}U",
        f"#define {upper}_SONG_BPM    {song_bpm}U",
        f"#define {upper}_SONG_LEN    {song_len}U",
    ]
    for i, tlen in enumerate(track_lens):
        lines.append(f"#define {upper}_TRACK_{i}_LEN {tlen}U")
    lines.append("")

    for i, chunks in enumerate(tracks):
        if chunks:
            lines.append(f"static const MyMUSIC_chunk_t {ident}_track_{i}_chunks[{upper}_TRACK_{i}_LEN] = {{")
            lines.append(_format_chunk_array(chunks, chunks_per_line=chunks_per_line))
            lines.append("};")
            lines.append("")
        else:
            lines.append(f"/* Track {i} is empty; chunks pointer left NULL. */")
            lines.append("")

    lines.append(f"static const MyMUSIC_song_t {ident}_song = {{")
    lines.append(f"\t.song_len = {upper}_SONG_LEN, /* max track_len in chunks (total ticks: {total_ticks}) */")
    lines.append(f"\t.song_bpm = {upper}_SONG_BPM,")
    lines.append("\t.tracks = {")
    for i, chunks in enumerate(tracks):
        comma = "," if i < num_tracks - 1 else ""
        chunks_expr = f"{ident}_track_{i}_chunks" if chunks else "NULL"
        len_expr = f"{upper}_TRACK_{i}_LEN" if chunks else "0U"
        lines.append("\t\t{")
        lines.append("\t\t\t.track_samples = NULL,")
        lines.append(f"\t\t\t.chunks = {chunks_expr},")
        lines.append(f"\t\t\t.track_len = {len_expr}")
        lines.append(f"\t\t}}{comma}")
    lines.append("\t}")
    if num_tracks < MYMUSIC_MAX_TRACKS:
        lines.append(f"\t/* Remaining slots [{num_tracks}..MYMUSIC_MAX_TRACKS-1] are zero-initialized. */")
    lines.append("};")
    lines.append("")
    return "\n".join(lines)


def write_song_header(path, tracks, song_bpm, song_name=None, source_name=None, info=None):
    """Scrive il file header C e restituisce il testo generato."""
    if not song_name:
        song_name = os.path.splitext(os.path.basename(path))[0]
    header_text = render_song_header(
        tracks,
        song_bpm=song_bpm,
        song_name=song_name,
        source_name=source_name,
        info=info,
    )
    with open(path, "w", encoding="utf-8") as f:
        f.write(header_text)
    return header_text


def _parse_chunk_tuples(body):
    chunks = []
    for n_str, d_str, v_str in _CHUNK_RE.findall(body):
        m = value_to_note(int(n_str))
        d = int(d_str)
        v = int(v_str) if v_str != "" else (0 if m == 0 else DEFAULT_VELOCITY)
        chunks.append((m, d, clamp_velocity(v, m)))
    return chunks


def parse_header_tracks(text, default_num_tracks=DEFAULT_NUM_TRACKS):
    """Carica un header nel formato MyMUSIC_song_t (con o senza velocity) o nel vecchio formato song[]."""
    bpm_match = re.search(r"\.song_bpm\s*=\s*(\d+)U?", text)
    if not bpm_match:
        bpm_match = re.search(r"#define\s+\w+_SONG_BPM\s+(\d+)U?", text)
    song_bpm = int(bpm_match.group(1)) if bpm_match else tick_ms_to_bpm(DEFAULT_TICK_MS)

    array_pattern = re.compile(
        r"MyMUSIC_chunk_t\s+(\w+)\s*\[[^\]]*\]\s*=\s*\{(.*?)\}\s*;",
        re.DOTALL,
    )
    found_arrays = {}
    for m in array_pattern.finditer(text):
        arr_name, body = m.group(1), m.group(2)
        found_arrays[arr_name] = _parse_chunk_tuples(body)

    tracks = []
    if found_arrays:
        chunk_refs = re.findall(r"\.chunks\s*=\s*(\w+)", text)
        if chunk_refs:
            for ref in chunk_refs:
                if ref == "NULL":
                    tracks.append([])
                else:
                    tracks.append(found_arrays.get(ref, []))
        else:
            tracks = list(found_arrays.values())
    else:
        # Fallback: vecchio formato struct Chunk song[128]
        tracks = [_parse_chunk_tuples(text)]

    while len(tracks) < max(default_num_tracks, 1):
        tracks.append([])
    return tracks, song_bpm
# ---------------------------------------------------------------------------


class App:
    def __init__(self, root, initial_tracks=DEFAULT_NUM_TRACKS):
        self.root = root
        root.title("Song composer - MyMUSIC multi-track")
        self.num_tracks = tk.IntVar(value=max(1, int(initial_tracks)))
        self.active_track = tk.IntVar(value=0)
        self.tracks = [[] for _ in range(self.num_tracks.get())]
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
        tk.Label(top, text="   Vel:").pack(side="left")
        self.vel = tk.IntVar(value=DEFAULT_VELOCITY)
        tk.Spinbox(top, from_=1, to=MIDI_MAX_VELOCITY, width=4,
                   textvariable=self.vel).pack(side="left")
        tk.Label(top, text="   1 tick (ms):").pack(side="left")
        self.tick_ms = tk.IntVar(value=DEFAULT_TICK_MS)
        tk.Spinbox(top, from_=1, to=1000, increment=5, width=5,
                   textvariable=self.tick_ms, command=self.refresh).pack(side="left")
        tk.Button(top, text="Pausa", command=lambda: self.add(0)).pack(side="left", padx=10)

        opts = tk.Frame(root); opts.pack(fill="x", padx=8, pady=2)
        tk.Label(opts, text="Tracce totali:").pack(side="left")
        tk.Spinbox(opts, from_=1, to=16, width=4, textvariable=self.num_tracks,
                   command=self._resize_tracks).pack(side="left", padx=(2, 10))
        tk.Label(opts, text="Traccia attiva:").pack(side="left")
        self.track_spin = tk.Spinbox(opts, from_=0, to=max(0, self.num_tracks.get() - 1),
                                     width=4, textvariable=self.active_track,
                                     command=self.refresh)
        self.track_spin.pack(side="left", padx=(2, 10))
        tk.Label(opts, text="Max chunk/traccia (0=∞):").pack(side="left")
        self.max_chunks = tk.IntVar(value=DEFAULT_MAX_CHUNKS)
        tk.Spinbox(opts, from_=0, to=8192, increment=32, width=5,
                   textvariable=self.max_chunks).pack(side="left", padx=(2, 10))
        self.include_drums = tk.BooleanVar(value=False)
        tk.Checkbutton(opts, text="Includi batteria (ch 10)",
                       variable=self.include_drums).pack(side="left")

        # tastiera
        W, H = 28, 130
        n_white = sum(1 for m in range(FIRST_NOTE, LAST_NOTE + 1) if m % 12 not in BLACK)
        self.kb = tk.Canvas(root, width=n_white * W, height=H, bg="gray")
        self.kb.pack(padx=8, pady=(4, 0))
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
        for text, cmd in [("▶ Play tutto", self.play), ("■ Stop", self.stop),
                          ("Elimina", self.delete), ("Su", lambda: self.move(-1)),
                          ("Giù", lambda: self.move(1)), ("Svuota traccia", self.clear_track),
                          ("Svuota tutto", self.clear_all),
                          ("Esporta .h", self.export), ("Importa .h", self.load),
                          ("Importa .mid", self.load_midi),
                          ("MIDI → .h", self.convert_midi_to_h)]:
            tk.Button(btns, text=text, width=13, command=cmd).pack(pady=2)

        self.status = tk.Label(root, anchor="w"); self.status.pack(fill="x", padx=8, pady=(0, 6))
        self.refresh()

    def _get_tick_ms(self):
        try:
            return max(1, int(self.tick_ms.get()))
        except (tk.TclError, ValueError):
            return DEFAULT_TICK_MS

    def _get_velocity(self):
        try:
            return max(1, min(MIDI_MAX_VELOCITY, int(self.vel.get())))
        except (tk.TclError, ValueError):
            return DEFAULT_VELOCITY

    def _get_num_tracks(self):
        try:
            return max(1, int(self.num_tracks.get()))
        except (tk.TclError, ValueError):
            return DEFAULT_NUM_TRACKS

    def _get_max_chunks(self):
        try:
            return max(0, int(self.max_chunks.get()))
        except (tk.TclError, ValueError):
            return DEFAULT_MAX_CHUNKS

    def _resize_tracks(self):
        n = self._get_num_tracks()
        while len(self.tracks) < n:
            self.tracks.append([])
        if len(self.tracks) > n:
            self.tracks = self.tracks[:n]
        self.track_spin.config(to=max(0, n - 1))
        if self.active_track.get() >= n:
            self.active_track.set(n - 1)
        self.refresh()

    def _cur_track(self):
        self._resize_tracks()
        idx = max(0, min(len(self.tracks) - 1, int(self.active_track.get())))
        return self.tracks[idx]

    # --- modifica ---
    def add(self, midi):
        track = self._cur_track()
        cap = self._get_max_chunks()
        if cap > 0 and len(track) >= cap:
            messagebox.showwarning("Pieno", f"Massimo {cap} chunk per traccia.")
            return
        try:
            t = max(1, min(255, int(self.dur.get())))
        except (tk.TclError, ValueError):
            t = 4
        v = 0 if midi == 0 else self._get_velocity()
        track.append((midi, t, v))
        self.refresh()
        self.lb.see("end")
        if midi and winsound and not self.playing:
            self._play_wav(render_wav([[(midi, 2, v)]], 100))

    def delete(self):
        track = self._cur_track()
        for i in reversed(self.lb.curselection()):
            del track[i]
        self.refresh()

    def move(self, d):
        track = self._cur_track()
        sel = self.lb.curselection()
        if len(sel) != 1:
            return
        i, j = sel[0], sel[0] + d
        if 0 <= j < len(track):
            track[i], track[j] = track[j], track[i]
            self.refresh(); self.lb.selection_set(j)

    def clear_track(self):
        idx = self.active_track.get()
        if messagebox.askyesno("Svuota traccia", f"Cancellare la traccia {idx}?"):
            self._cur_track().clear(); self.refresh()

    def clear_all(self):
        if messagebox.askyesno("Svuota tutto", "Cancellare tutte le tracce?"):
            for t in self.tracks:
                t.clear()
            self.refresh()

    def refresh(self):
        n = self._get_num_tracks()
        while len(self.tracks) < n:
            self.tracks.append([])
        idx = max(0, min(len(self.tracks) - 1, int(self.active_track.get())))
        cur = self.tracks[idx]

        self.lb.delete(0, "end")
        for i, chunk in enumerate(cur):
            m, t, v = _unpack_chunk(chunk)
            self.lb.insert(
                "end",
                f"{i:3d}  {note_name(m):6s} midi_note={note_to_value(m):3d}  duration={t:3d}  velocity={v:3d}",
            )

        bpm = tick_ms_to_bpm(self._get_tick_ms())
        eff_ms = bpm_to_effective_tick_ms(bpm)
        total_ticks = max((sum(_unpack_chunk(c)[1] for c in t) for t in self.tracks[:n]), default=0)
        lens_str = ", ".join(str(len(t)) for t in self.tracks[:n])
        self.status.config(
            text=f"Traccia {idx} ({len(cur)} chunk)  |  Tutte: [{lens_str}]  |  "
                 f"BPM={bpm} ({eff_ms} ms/tick)  |  {total_ticks} tick (~{total_ticks * eff_ms / 1000:.1f} s)"
        )

    # --- riproduzione ---
    def play(self):
        if not winsound:
            messagebox.showinfo("Audio", "Anteprima disponibile solo su Windows (winsound).")
            return
        if not any(self.tracks):
            return
        self.stop()
        bpm = tick_ms_to_bpm(self._get_tick_ms())
        eff_ms = bpm_to_effective_tick_ms(bpm)
        self._play_wav(render_wav(self.tracks, eff_ms))
        self.playing = True
        cur = self._cur_track()
        start = 0
        for i, chunk in enumerate(cur):
            _, t, _ = _unpack_chunk(chunk)
            self._jobs.append(self.root.after(start * eff_ms, lambda i=i: self._show(i)))
            start += t
        total_ticks = max((sum(_unpack_chunk(c)[1] for c in t) for t in self.tracks), default=0)
        self._jobs.append(self.root.after(total_ticks * eff_ms, lambda: setattr(self, "playing", False)))

    def _play_wav(self, data):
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
    def export(self, initial_name="song.h", source_name=None):
        path = filedialog.asksaveasfilename(defaultextension=".h", initialfile=initial_name,
                                            filetypes=[("Header C", "*.h"), ("Tutti", "*.*")])
        if not path:
            return
        bpm = tick_ms_to_bpm(self._get_tick_ms())
        write_song_header(
            path,
            self.tracks[:self._get_num_tracks()],
            song_bpm=bpm,
            source_name=source_name,
        )

    def load(self):
        path = filedialog.askopenfilename(filetypes=[("Header C", "*.h"), ("Tutti", "*.*")])
        if not path:
            return
        with open(path, encoding="utf-8") as f:
            text = f.read()
        tracks, song_bpm = parse_header_tracks(text, default_num_tracks=self._get_num_tracks())
        self.num_tracks.set(len(tracks))
        self.tracks = tracks
        self.track_spin.config(to=max(0, len(tracks) - 1))
        self.active_track.set(0)
        self.tick_ms.set(bpm_to_effective_tick_ms(song_bpm))
        self.refresh()

    def _import_midi_file(self, path):
        tick_ms = self._get_tick_ms()
        num_tracks = self._get_num_tracks()
        max_chunks = self._get_max_chunks()
        try:
            tracks, info = midi_to_song(
                path,
                tick_ms=tick_ms,
                num_tracks=num_tracks,
                max_chunks=max_chunks,
                include_drums=self.include_drums.get(),
            )
        except Exception as exc:
            messagebox.showerror("Errore import MIDI", str(exc))
            return None

        self.stop()
        self.tracks = tracks
        self.active_track.set(0)
        self.tick_ms.set(info["effective_tick_ms"])
        self.refresh()

        warnings = format_midi_warnings(info)
        if warnings:
            messagebox.showwarning(
                "MIDI importato con avvisi",
                f"Canali MIDI usati: {info['channels_used']} (formato {info['format']})\n"
                f"Tracce popolate: {info['populated_tracks']}/{num_tracks}\n"
                f"Chunk per traccia: {info['track_lens']}\n"
                f"song_bpm: {info['song_bpm']} ({info['effective_tick_ms']} ms/tick)\n\n"
                + "\n".join(f"• {w}" for w in warnings),
            )
        return tracks, info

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
        self.export(initial_name=default_h, source_name=os.path.basename(path))


def _parse_channels_arg(raw):
    if not raw:
        return None
    channels = set()
    for part in raw.split(","):
        part = part.strip()
        if not part:
            continue
        ch_num = int(part)
        if not (1 <= ch_num <= 16):
            raise ValueError(f"Canale MIDI non valido: {ch_num} (deve essere 1..16).")
        channels.add(ch_num - 1)
    return channels


def main():
    parser = argparse.ArgumentParser(
        description="Composer GUI e convertitore MIDI multi-traccia -> header C MyMUSIC (.h)"
    )
    parser.add_argument("midi", nargs="?", help="File MIDI (.mid/.midi) da convertire")
    parser.add_argument("output", nargs="?", help="File header C (.h) di output")
    parser.add_argument("-t", "--tracks", type=int, default=DEFAULT_NUM_TRACKS,
                        help=f"Numero di tracce da generare (default: {DEFAULT_NUM_TRACKS})")
    parser.add_argument("--tick-ms", type=int, default=DEFAULT_TICK_MS,
                        help=f"Durata desiderata di 1 tick in ms (default: {DEFAULT_TICK_MS})")
    parser.add_argument("--max-chunks", type=int, default=DEFAULT_MAX_CHUNKS,
                        help="Limite massimo di chunk per traccia; 0 = illimitato (default: 0)")
    parser.add_argument("--name", help="Prefisso C per array e struttura song (default: nome file output)")
    parser.add_argument("--channels", help="Lista canali MIDI (1..16) separati da virgola, es. 1,2,3")
    parser.add_argument("--include-drums", action="store_true",
                        help="Include anche il canale batteria MIDI 10")
    parser.add_argument("--stdout", action="store_true",
                        help="Stampa il codice header generato su stdout")
    args = parser.parse_args()

    if args.tracks < 1:
        parser.error("--tracks deve essere >= 1")
    if args.tick_ms < 1:
        parser.error("--tick-ms deve essere >= 1")
    if args.max_chunks < 0:
        parser.error("--max-chunks deve essere >= 0")

    if args.midi:
        try:
            selected_channels = _parse_channels_arg(args.channels)
            tracks, info = midi_to_song(
                args.midi,
                tick_ms=args.tick_ms,
                num_tracks=args.tracks,
                max_chunks=args.max_chunks,
                include_drums=args.include_drums,
                selected_channels=selected_channels,
            )
            out_path = args.output or (os.path.splitext(args.midi)[0] + ".h")
            song_name = args.name or os.path.splitext(os.path.basename(out_path))[0]
            if args.stdout and not args.output:
                header_text = render_song_header(
                    tracks,
                    song_bpm=info["song_bpm"],
                    song_name=song_name,
                    source_name=os.path.basename(args.midi),
                    info=info,
                )
                print(header_text)
            else:
                header_text = write_song_header(
                    out_path,
                    tracks,
                    song_bpm=info["song_bpm"],
                    song_name=song_name,
                    source_name=os.path.basename(args.midi),
                    info=info,
                )
                if args.stdout:
                    print(header_text)
                print(
                    f"Convertito '{args.midi}' -> '{out_path}' | "
                    f"tracce={info['populated_tracks']}/{args.tracks} "
                    f"len={info['track_lens']} | song_bpm={info['song_bpm']} "
                    f"({info['effective_tick_ms']} ms/tick) | durata={info['total_ticks']} tick",
                    file=sys.stderr if args.stdout else sys.stdout,
                )
        except Exception as exc:
            print(f"Errore: {exc}", file=sys.stderr)
            sys.exit(1)

        for w in format_midi_warnings(info):
            print(f"Avviso: {w}", file=sys.stderr if args.stdout else sys.stdout)
        return

    if tk is None:
        parser.error("tkinter non disponibile in questo ambiente: passa un file MIDI da riga di comando.")

    root = tk.Tk()
    App(root, initial_tracks=args.tracks)
    root.mainloop()


if __name__ == "__main__":
    main()