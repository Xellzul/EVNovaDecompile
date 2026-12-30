#!/usr/bin/env python3
"""Builds EV Nova 1.1.1 for Mac OS X from sources/ and compares it with the original.

    python3 buildkit/build.py            build it into buildkit/out/

Exit code 0: identical. Runs on Linux.
"""
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from buildlib import host, steps  # noqa: E402
from buildlib.host import BuildError, say  # noqa: E402

ORIGINAL = "3f880767606bb9219c0f541b747c334d09b70723cc07f11fe1bdf962ec2a1942"


def main():
    out = host.OUT
    out.mkdir(parents=True, exist_ok=True)
    t0 = time.time()
    program = steps.build(out)
    sha = host.sha256(program)
    say("  %s, %.0f s" % (program, time.time() - t0))
    say("SHA-256 %s" % sha)
    say("IDENTICAL to the original" if sha == ORIGINAL else "DIFFERENT: the original's is %s" % ORIGINAL)
    return 0 if sha == ORIGINAL else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except BuildError as e:
        say("ERROR: %s" % e)
        sys.exit(2)
