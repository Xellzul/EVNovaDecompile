#!/usr/bin/env python3
"""Builds EV Nova.exe 1.0.10 from sources/ and compares it with the original.

    python buildkit/build.py            build it into buildkit/out/

Exit code 0: identical.
"""
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from buildlib import host, steps  # noqa: E402
from buildlib.host import BuildError, say  # noqa: E402

ORIGINAL = "43e8db386caa0fd32d48e8b5a45b81c894063870a0b52e95ef89a1c6471a248c"


def main():
    out = host.OUT
    out.mkdir(parents=True, exist_ok=True)
    t0 = time.time()
    exe, _original = steps.build(out)
    sha = host.sha256(exe)
    say("  %s, %.0f s" % (exe, time.time() - t0))
    say("SHA-256 %s" % sha)
    say("%s" % ("IDENTICAL to the original" if sha == ORIGINAL else "DIFFERENT: the original's is %s" % ORIGINAL))
    return 0 if sha == ORIGINAL else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except BuildError as e:
        say("ERROR: %s" % e)
        sys.exit(2)
