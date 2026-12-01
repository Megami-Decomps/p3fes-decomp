#!/usr/bin/env python3
"""Line-ending check for a change set: the lines you added must end the way the file already does.

    python tools/eol_check.py [BASE]          # BASE defaults to HEAD (the working tree against the last commit); e.g. HEAD~3, origin/main

The tree mixes CRLF and LF files, and a text-mode rewrite (or `sed -i` under Git Bash) silently converts a whole file. For every file changed
since BASE this looks at the lines the diff ADDS (`git diff -U0`) and compares each one's ending with the file's ending at BASE:

  * a file that was pure CRLF (or pure LF) at BASE must only gain lines of that ending;
  * a file that was mixed at BASE is reported only when every one of its lines changed ending (a wholesale conversion);
  * a file that merely lost lines is never reported (that is what the old line-count heuristic got wrong).

Exit status 1 and one line per offending file when anything is wrong; 0 otherwise. New files are not checked (their ending is a choice).
"""
from __future__ import annotations

import subprocess
import sys


def _git(*args: str) -> bytes:
    return subprocess.run(['git', *args], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL).stdout


def profile(data: bytes):
    """(crlf lines, lf-only lines)"""
    crlf = data.count(b'\r\n')
    return crlf, data.count(b'\n') - crlf


def added_endings(base: str, path: str):
    """[(is_crlf)] for every line the working tree adds to `path` relative to base"""
    out = _git('diff', '--no-color', '-U0', base, '--', path)
    ends = []
    for line in out.split(b'\n'):
        if line.startswith(b'+') and not line.startswith(b'+++'):
            ends.append(line.endswith(b'\r'))
    return ends


def check(base: str):
    files = _git('diff', '--name-only', base).decode('utf-8', 'replace').split()
    bad = []
    for path in files:
        old = _git('show', '%s:%s' % (base, path))
        if not old:
            continue  # new file
        try:
            new = open(path, 'rb').read()
        except OSError:
            continue  # deleted
        crlf, lf = profile(old)
        ncrlf, nlf = profile(new)
        ends = added_endings(base, path)
        if crlf == 0 and lf > 0:
            wrong = sum(1 for e in ends if e)
            kind = 'LF file gains CRLF lines'
        elif lf == 0 and crlf > 0:
            wrong = sum(1 for e in ends if not e)
            kind = 'CRLF file gains LF lines'
        else:
            # mixed: only a wholesale conversion is certain
            wrong = 0
            kind = ''
            if crlf and lf and ((ncrlf == 0 and nlf >= crlf + lf * 0.9) or (nlf == 0 and ncrlf >= crlf * 0.9 + lf)):
                wrong = 1
                kind = 'mixed file converted to one ending'
        if wrong:
            bad.append((path, kind, wrong, (crlf, lf), (ncrlf, nlf)))
    return files, bad


def main(argv):
    base = argv[1] if len(argv) > 1 else 'HEAD'
    files, bad = check(base)
    for path, kind, wrong, po, pn in bad:
        print('%s: %s (%d line(s)); crlf/lf at %s %s, now %s' % (path, kind, wrong, base, po, pn))
    print('%d changed file(s); %d with a wrong line ending' % (len(files), len(bad)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
