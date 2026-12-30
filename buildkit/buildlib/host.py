"""Paths and processes."""
import hashlib
import subprocess
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
OUT = REPO / "buildkit" / "out"
JOBS = 4            # how many files are compiled at once
# where the Docker image has the tools; for a build without Docker put your own folders in
PATHS = {
    # Apple's gcc 4.0.1 (i686/ and powerpc/), assembler and archive tools (cctools/), linker (ld64/) and qsort (lib/), as the scripts
    # in applegcc/ build them from their published source
    "applegcc": Path("/opt/applegcc"),
    # the Mac OS X 10.4u SDK out of Xcode 3.2.6
    "sdk": Path("/opt/applegcc/sdk/MacOSX10.4u.sdk"),
    # the other packages of that Xcode; read is gcc4.0, for libgcc
    "xcode": Path("/opt/applegcc/xcode326"),
    # a folder for the work files, on a Linux file system. The link also writes to the paths that the original's debug map records:
    # /Users/jerome/Ambrosia/... and /Developer
    "workdir": Path("/var/tmp/evnova-mac-1.1.1"),
    # your copy of EV Nova 1.1.1: EV Nova.app/Contents/MacOS/EV Nova, read for its signature
    "program": Path("/opt/evnova/game/MacOS/EV Nova"),
    # and EV Nova.app/Contents/Frameworks: AmbrosiaTools, ASWDebug, ShortcutRecorder
    "frameworks": Path("/opt/evnova/game/Frameworks"),
}


class BuildError(Exception):
    pass


def say(*parts):
    print(*parts, flush=True)


def run(cmd, cwd=None, env=None, timeout=1800):
    """Run a program; returns (exit code, stdout and stderr as text)."""
    try:
        r = subprocess.run([str(c) for c in cmd], cwd=cwd and str(cwd), env=env, timeout=timeout,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    except FileNotFoundError:
        raise BuildError("cannot run %s: not found" % cmd[0])
    except subprocess.TimeoutExpired:
        raise BuildError("%s timed out after %d s" % (Path(str(cmd[0])).name, timeout))
    return r.returncode, r.stdout.decode("latin-1")


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

