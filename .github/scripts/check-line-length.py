#!/usr/bin/env python3
"""List C/C++ lines added or changed since BASE that are longer than 120 characters.

Usage: check-line-length.py [BASE]

BASE defaults to the merge base of HEAD and origin/master. The working tree is
compared with BASE, so uncommitted changes to tracked files are checked too.
Lines are measured in characters, not bytes, with tab stops every 4 columns.
"""
import os
import re
import subprocess
import sys

LIMIT = 120
TAB_WIDTH = 4

PATHSPECS = [
    f"{directory}/*.{extension}"
    for directory in ("src", "include", "tests")
    for extension in ("h", "hpp", "inl", "c", "cpp", "mm")
] + [
    ":!include/lua.h",
    ":!include/luaconf.h",
    ":!include/lauxlib.h",
    ":!include/lualib.h",
    ":!include/lua_tinker.h",
]

HUNK_HEADER = re.compile(rb"^@@ -\d+(?:,\d+)? \+(\d+)(?:,\d+)? @@")


def git(*args):
    return subprocess.run(["git", *args], check=True, stdout=subprocess.PIPE).stdout


def long_lines(diff):
    path = None
    line_number = 0
    in_header = False
    for raw in diff.split(b"\n"):
        if raw.startswith(b"diff --git "):
            in_header = True
            path = None
        elif in_header:
            if raw.startswith(b"+++ "):
                # git ends the path with a tab when it contains a space.
                if raw == b"+++ /dev/null":
                    path = None
                else:
                    path = raw[len(b"+++ b/"):].rstrip(b"\t").decode("utf-8", "replace")
            elif match := HUNK_HEADER.match(raw):
                in_header = False
                line_number = int(match.group(1))
        elif match := HUNK_HEADER.match(raw):
            line_number = int(match.group(1))
        elif raw.startswith(b"+"):
            text = raw[1:].rstrip(b"\r").decode("utf-8", "replace")
            length = len(text.expandtabs(TAB_WIDTH))
            if length > LIMIT and path is not None:
                yield path, line_number, length
            line_number += 1


def main():
    if len(sys.argv) > 2 or sys.argv[1:2] in (["-h"], ["--help"]):
        print(__doc__.strip(), file=sys.stderr)
        return 2
    try:
        os.chdir(git("rev-parse", "--show-toplevel").decode().strip())
        base = sys.argv[1] if len(sys.argv) == 2 else git("merge-base", "HEAD", "origin/master").decode().strip()
        diff = git(
            "-c", "core.quotePath=false",
            "diff", "--no-color", "--no-ext-diff", "--no-relative", "--src-prefix=a/", "--dst-prefix=b/",
            "-M", "-U0", base, "--", *PATHSPECS,
        )
    except subprocess.CalledProcessError:
        print("git failed; see the message above.", file=sys.stderr)
        return 2
    found = list(long_lines(diff))
    for path, line_number, length in found:
        print(f"{path}:{line_number}: {length} characters")
    if found:
        sys.stdout.flush()
        print(
            f"{len(found)} added or changed line(s) above are longer than {LIMIT} characters. "
            "Break them, for example after a comma or before an operator.",
            file=sys.stderr,
        )
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
