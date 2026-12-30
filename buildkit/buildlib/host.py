"""Paths and processes. On Windows the Metrowerks tools run as they are, elsewhere under Wine."""
import hashlib
import os
import subprocess
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
OUT = REPO / "buildkit" / "out"
JOBS = 4            # how many files are compiled at once
# where the Docker image has the tools; for a build without Docker put your own folders in
TOOLS = Path("/opt/evnova")
PATHS = {
    # CodeWarrior for Windows 9.2 with its 9.3 update, and its licence file (the lines FEATURE Win32_Plugins_Win32...)
    "codewarrior": TOOLS / "cw-win-9.2-with-9.3-update",
    "license": TOOLS / "cw-win-9.2-with-9.3-update/license.dat",
    # CodeWarrior for Symbian OS 2.0, Personal Edition
    "symbian": TOOLS / "cw-symbian-2.0-personal",
    # CodeWarrior for Symbian OS 3.0: only its Symbian_Support/MSL folder is read
    "symbian3": TOOLS / "cw-symbian-3.0",
    # Apple's QuickTime 6 SDK for Windows: the folder with qtmlClient.lib
    "quicktime": TOOLS / "apple-quicktime-6-sdk",
    # your copy of EV Nova 1.0.10 for Windows: the folder with EV Nova.exe
    "game": TOOLS / "game",
}
OUT = REPO / "buildkit" / "out"
JOBS = 4            # how many files are compiled at once
# where the Docker image has the tools; for a build without Docker put your own folders in
TOOLS = Path("/opt/evnova")
PATHS = {
    # CodeWarrior for Windows 9.2 with its 9.3 update, and its licence file (the lines FEATURE Win32_Plugins_Win32...)
    "codewarrior": TOOLS / "cw-win-9.2-with-9.3-update",
    "license": TOOLS / "cw-win-9.2-with-9.3-update/license.dat",
    # CodeWarrior for Symbian OS 2.0, Personal Edition
    "symbian": TOOLS / "cw-symbian-2.0-personal",
    # CodeWarrior for Symbian OS 3.0: only its Symbian_Support/MSL folder is read
    "symbian3": TOOLS / "cw-symbian-3.0",
    # Apple's QuickTime 6 SDK for Windows: the folder with qtmlClient.lib
    "quicktime": TOOLS / "apple-quicktime-6-sdk",
    # your copy of EV Nova 1.0.10 for Windows: the folder with EV Nova.exe
    "game": TOOLS / "game",
}
WINDOWS = os.name == "nt"
WINE = [] if WINDOWS else ["wine"]


class BuildError(Exception):
    pass


def say(*parts):
    print(*parts, flush=True)


def winpath(p):
    """P as a Windows program sees it; Wine's Z: drive is the Unix root"""
    p = str(Path(p).resolve())
    return p if WINDOWS else "Z:" + p.replace("/", "\\")


def winlist(paths):
    return ";".join(winpath(p) for p in paths)


def exe_env(dll_dirs=(), **vars_):
    """The environment of a Windows program: VARS, plus DLL_DIRS searched for its DLLs (FlexLM)."""
    env = dict(os.environ)
    env.update(vars_)
    if WINDOWS:
        env["PATH"] = winlist(dll_dirs) + ";" + env.get("PATH", "")
    else:
        env["WINEPATH"] = winlist(dll_dirs)
        env.setdefault("WINEDEBUG", "-all")
    return env


def run_exe(exe, args, cwd=None, env=None, timeout=1800):
    """Run a Windows program; returns (exit code, output). Paths in ARGS must already be winpath()s."""
    return run(WINE + [str(exe)] + [str(a) for a in args], cwd=cwd, env=env, timeout=timeout)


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
