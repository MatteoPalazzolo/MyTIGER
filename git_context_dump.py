import argparse
import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent
OUTPUT_FILE = REPO_ROOT / "git_context_dump.txt"

# Estensioni incluse nel dump finale (ordine e filtro esplicito)
ALLOWED_EXTENSIONS = [".c", ".h"]
ALLOWED_EXT_SET = {e.lower() for e in ALLOWED_EXTENSIONS}

EXT_TO_HEADER = {".c": ".h", ".cpp": ".hpp", ".cc": ".hh"}
HEADER_TO_SRC = {".h": ".c", ".hpp": ".cpp", ".hh": ".cc"}
SKIP_NAME_SUBSTRINGS = ("_old",)
MAX_CHARS_PER_FILE = 120_000


def run_git(args: list[str]) -> str:
    proc = subprocess.run(
        ["git", *args],
        cwd=REPO_ROOT,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
    )
    if proc.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)} fallito:\n{proc.stderr.strip()}")
    return proc.stdout


def collect_files(
    include_modified: bool,
    include_untracked: bool,
    include_staged: bool,
    include_counterparts: bool,
) -> list[Path]:
    raw = run_git(["status", "--porcelain", "-z", "-uall"])
    tokens = raw.split("\0")
    files: set[Path] = set()

    i = 0
    while i < len(tokens):
        entry = tokens[i]
        i += 1
        if not entry or len(entry) < 4:
            continue

        x, y = entry[0], entry[1]
        rel_path = entry[3:]

        if x in {"R", "C"} and i < len(tokens):
            i += 1

        is_untracked = (x == "?" and y == "?")
        is_unstaged_mod = (y in {"M", "A", "T"})
        is_staged = (x in {"M", "A", "R", "C", "T"})

        keep = (
            (include_untracked and is_untracked)
            or (include_modified and is_unstaged_mod)
            or (include_staged and is_staged)
        )
        if keep:
            files.add(Path(rel_path))

    if include_counterparts:
        expanded = set(files)
        for p in files:
            ext = p.suffix.lower()
            counterparts = []
            if ext in EXT_TO_HEADER:
                counterparts.append(p.with_suffix(EXT_TO_HEADER[ext]))
            elif ext in HEADER_TO_SRC:
                counterparts.append(p.with_suffix(HEADER_TO_SRC[ext]))
            for cp in counterparts:
                if (REPO_ROOT / cp).is_file():
                    expanded.add(cp)
        files = expanded

    # Filtro stretto sulle estensioni supportate (solo .c e .h di default)
    filtered = [p for p in files if p.suffix.lower() in ALLOWED_EXT_SET]
    return sorted(filtered, key=lambda x: x.as_posix().lower())


def copy_to_clipboard_windows(text: str) -> bool:
    try:
        subprocess.run(["clip"], input=text.encode("utf-16le"), check=True)
        return True
    except Exception:
        pass
    try:
        import tkinter as tk

        r = tk.Tk()
        r.withdraw()
        r.clipboard_clear()
        r.clipboard_append(text)
        r.update()
        r.destroy()
        return True
    except Exception:
        return False


def run_export(
    *,
    include_modified: bool = True,
    include_untracked: bool = False,
    include_staged: bool = False,
    include_counterparts: bool = True,
    pause_on_exit: bool = True,
) -> None:
    try:
        branch = run_git(["rev-parse", "--abbrev-ref", "HEAD"]).strip()
        status_short = run_git(["status", "--short"]).strip()
        files = collect_files(
            include_modified=include_modified,
            include_untracked=include_untracked,
            include_staged=include_staged,
            include_counterparts=include_counterparts,
        )
    except Exception as exc:
        print(f"Errore: {exc}")
        if pause_on_exit:
            input("Premi Invio per chiudere...")
        sys.exit(1)

    parts = [
        "# Git Context Dump",
        f"Repo: {REPO_ROOT}",
        f"Branch: {branch}",
        f"Extensions: {', '.join(ALLOWED_EXTENSIONS)}",
        f"Flags: modified={include_modified}, untracked={include_untracked}, staged={include_staged}, counterparts={include_counterparts}",
        "",
        "## git status --short",
        "```text",
        status_short or "(nessuna modifica)",
        "```",
        "",
    ]

    included = 0
    for rel in files:
        if any(s in rel.name.lower() for s in SKIP_NAME_SUBSTRINGS):
            continue
        full_path = REPO_ROOT / rel
        if not full_path.is_file():
            continue
        content = full_path.read_text(encoding="utf-8", errors="replace")
        truncated = False
        if len(content) > MAX_CHARS_PER_FILE:
            content = content[:MAX_CHARS_PER_FILE]
            truncated = True

        lang = "c" if rel.suffix.lower() in {".c", ".h"} else ""
        parts.append(f"## File: `{rel.as_posix()}`")
        if truncated:
            parts.append(f"*(troncato a {MAX_CHARS_PER_FILE} caratteri)*")
        parts.append(f"```{lang}")
        parts.append(content)
        parts.append("```")
        parts.append("")
        included += 1

    dump = "\n".join(parts)
    OUTPUT_FILE.write_text(dump, encoding="utf-8")
    copied = copy_to_clipboard_windows(dump)

    print(f"File inclusi: {included}")
    print(f"Salvato in: {OUTPUT_FILE}")
    print(f"Clipboard: {'OK' if copied else 'non riuscito'}")
    if pause_on_exit:
        input("Premi Invio per chiudere...")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Esporta contesto Git per LLM.")
    parser.add_argument("--modified", action="store_true", help="Includi modificati non in stage")
    parser.add_argument("--untracked", action="store_true", help="Includi file non tracciati (??)")
    parser.add_argument("--staged", action="store_true", help="Includi file gia aggiunti (staged)")
    parser.add_argument("--no-counterparts", action="store_true", help="Non aggiungere .c/.h gemelli")
    parser.add_argument("--no-pause", action="store_true", help="Non attendere Invio a fine esecuzione")
    return parser.parse_args()


if __name__ == "__main__":
    # Doppio clic (nessun argomento): default = solo modificati non in stage + controparti .c/.h
    if len(sys.argv) == 1:
        run_export(
            include_modified=True,
            include_untracked=True,
            include_staged=False,
            include_counterparts=True,
            pause_on_exit=True,
        )
    else:
        args = parse_args()
        run_export(
            include_modified=args.modified,
            include_untracked=args.untracked,
            include_staged=args.staged,
            include_counterparts=not args.no_counterparts,
            pause_on_exit=not args.no_pause,
        )