#!/usr/bin/env python3
"""Builds EV Nova CE.exe from sources/.

    python buildkit/build.py            build it into buildkit/out/

Exit code 0: the exe is the expected one.
"""
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from buildlib import host, steps  # noqa: E402
from buildlib.host import BuildError, say  # noqa: E402

# what the sources give; after a change of the code the new sum goes in here
EXPECTED = "d122b8bc5f684e93800ef1aacf7d2e37f9493aacabc0b6ae83cc2bedc7df2a90"


def main():
    out = host.OUT
    out.mkdir(parents=True, exist_ok=True)
    t0 = time.time()
    exe = steps.build(out)
    sha = host.sha256(exe)
    say("  %s, %.0f s" % (exe, time.time() - t0))
    say("SHA-256 %s" % sha)
    say("%s" % ("the EXPECTED exe" if sha == EXPECTED else "ANOTHER exe than expected: %s" % EXPECTED))
    return 0 if sha == EXPECTED else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except BuildError as e:
        say("ERROR: %s" % e)
        sys.exit(2)
