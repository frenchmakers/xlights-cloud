#!/usr/bin/env python3
"""Resolve `git apply --3way` conflicts by keeping the release's side.

  python ci_scripts/xlights_keep_release_in_conflicts.py <file> [<file> ...]
  python ci_scripts/xlights_keep_release_in_conflicts.py --check <base> <head> <file> [<file> ...]

Used by the xLights Cloud workflow when the xLights team changed, after the
release tag, lines that the branch also changes. Keeping the release's lines
there is safe only when the branch's side of every conflict is the official
code (from the official master) with at most texts marked for translation:
those texts stay in English in that build and the rest applies as usual.

--check lists the conflicts whose branch side holds any other line (cloud
backup, the language choice, code the translation needs such as
GetEnglishSelection...), and exits with 1 if there is any: those must be fixed
by hand. <head> is kept for the workflow's call and not used. It does not
change the files.
"""
import re
import subprocess
import sys


def conflict_blocks(lines):
    """Yield (start line, ours lines, theirs lines) for each conflict block."""
    state, ours, theirs, start = None, [], [], 0
    for n, line in enumerate(lines, 1):
        if line.startswith("<<<<<<< "):
            state, ours, theirs, start = "ours", [], [], n
        elif line.startswith("||||||| ") and state == "ours":
            state = "base"
        elif line.rstrip("\r\n") == "=======" and state in ("ours", "base"):
            state = "theirs"
        elif line.startswith(">>>>>>> ") and state == "theirs":
            yield start, ours, theirs
            state = None
        elif state == "ours":
            ours.append(line)
        elif state == "theirs":
            theirs.append(line)
    if state is not None:
        raise SystemExit("unterminated conflict block")


def resolve(path):
    with open(path, encoding="utf-8", newline="") as f:
        lines = f.read().splitlines(keepends=True)
    out, state, blocks = [], None, 0
    for line in lines:
        if line.startswith("<<<<<<< "):
            state = "ours"
            blocks += 1
        elif line.startswith("||||||| ") and state == "ours":
            state = "base"
        elif line.rstrip("\r\n") == "=======" and state in ("ours", "base"):
            state = "theirs"
        elif line.startswith(">>>>>>> ") and state == "theirs":
            state = None
        elif state in (None, "ours"):
            out.append(line)
    if state is not None:
        raise SystemExit(f"{path}: unterminated conflict block")
    with open(path, "w", encoding="utf-8", newline="") as f:
        f.writelines(out)
    return blocks


def git(*args):
    return subprocess.run(["git", *args], check=True, capture_output=True, text=True,
                          encoding="utf-8", errors="replace").stdout


TRANSLATED = re.compile(r'\b(?:_|wxTRANSLATE|wxGetTranslation)\(\s*("(?:[^"\\]|\\.)*")\s*\)')


def untranslated(line):
    """The line with _("...") / wxTRANSLATE("...") reduced to "..."."""
    return TRANSLATED.sub(lambda m: m.group(1), line.strip())


def official_lines(base, path):
    """Lines of the official file the branch starts from."""
    try:
        return {l.strip() for l in git("show", f"{base}:{path}").splitlines()}
    except subprocess.CalledProcessError:
        return set()


def check(base, head, paths):
    problems = []
    for path in paths:
        with open(path, encoding="utf-8", newline="") as f:
            lines = f.read().splitlines(keepends=True)
        official = official_lines(base, path)
        for start, _ours, theirs in conflict_blocks(lines):
            hit = [t.strip() for t in theirs if t.strip() and untranslated(t) not in official]
            if hit:
                problems.append(f"{path}:{start}: {hit[0][:120]}")
    for p in problems:
        print(p)
    return 1 if problems else 0


if __name__ == "__main__":
    args = sys.argv[1:]
    if len(args) >= 4 and args[0] == "--check":
        sys.exit(check(args[1], args[2], args[3:]))
    if not args or args[0].startswith("--"):
        print(__doc__)
        sys.exit(2)
    for p in args:
        print(f"{p}: kept the release's lines in {resolve(p)} conflict(s)")
