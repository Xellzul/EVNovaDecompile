"""Paths and processes. The kit runs in its Linux container; the Windows programs run under Wine."""
import hashlib
import os
import subprocess
import threading
from pathlib import Path

KIT = Path(__file__).resolve().parents[1]          # buildkit/
REPO = KIT.parent                                  # the repository: sources/, the input
OUT = KIT / "out"                                  # a folder for each target
JOBS = 4                                           # how many files are compiled at once
WINE = ["wine"]
SERVER, server_lock = [], threading.Lock()


# Where the image keeps each tool: unpack/unpack.py lays them out as their installers do, applegcc/ builds Apple's
TOOLS = Path("/opt/evnova")
PATHS = {
    # a folder for each target with your copy of the game: win*/EV Nova.exe; mac1*/EV Nova and .rsrc/EV Nova, its two forks;
    # mac111/MacOS/EV Nova and mac111/Frameworks
    "games": TOOLS / "game",

    # Windows
    # CodeWarrior for Windows 9.2 with its 9.3 update: mwcc, mwld, mwwinrc 3.2.4 build 418, MSL; and your licence for it
    "codewarrior": TOOLS / "cw-win-9.2-with-9.3-update",
    "license": TOOLS / "cw-win-9.2-with-9.3-update/license.dat",
    # CodeWarrior for Windows 8.3, for 1.0.6 and 1.0.6.1: mwcc 3.0.3 build 343, mwld, MSL, that disc's licence
    "codewarrior83": TOOLS / "cw-win-8.3",
    # CodeWarrior for Symbian Personal 2.0: mwccsym2 2.4.7 build 335, the compiler of zlib, libpng and REGGIE
    "symbian": TOOLS / "cw-symbian-2.0-personal",
    # CodeWarrior for Symbian OS 3.0: the 2001 MSL headers that libpng was built against
    "symbian3": TOOLS / "cw-symbian-3.0",
    # the QuickTime client library, qtmlClient.lib, of Apple's SDK 6, and of 4.0 for 1.0.6 and 1.0.6.1
    "quicktime": TOOLS / "apple-quicktime-6-sdk",
    "quicktime4": TOOLS / "apple-quicktime-4-sdk",

    # classic Mac OS, 1.0.0 to 1.0.10. Of each compiler or linker plugin its two forks as files and its disc's licence
    # MW C/C++ PPC 2.4.1 build 0160, of the Pro 6.2 update: the game
    "plugin_b0160": TOOLS / "cw-mac-pro6.2-plugin",
    # 2.4.6 build 222, of the Pro 7.1 update: the libraries; 2.4.5 build 199, of Pro 7.0: four library objects of 1.0.1 to 1.0.6
    "plugin_b222": TOOLS / "cw-mac-pro7.1-plugin",
    "plugin_b199": TOOLS / "cw-mac-pro7.0-plugin",
    # 2.4.1 build 0167, of Pro 6.3: RezLib
    "plugin_b0167": TOOLS / "cw-mac-pro6.3-plugin",
    # the 68k program: MW C/C++ 68K 2.4.1 build 0160 and MacOS 68K Linker 2.4 build 0131
    "plugin68k": TOOLS / "cw-mac-pro6.2-plugin68k",
    "linker68k": TOOLS / "cw-mac-pro6.3-linker68k",
    # CodeWarrior Pro 6 for Windows: its licence, stub libraries, Open Transport; MWLinkPPC, MWC68K, MWLink68K
    "pro6": TOOLS / "cw-mac-pro6",
    "pro6_tools": TOOLS / "cw-mac-pro6/Other Metrowerks Tools/Command Line Tools",
    # CodeWarrior Pro 6.3 for the Mac: Universal Interfaces, MSL, the runtime; Pro 7.0: Universal Interfaces 3.4 (RezLib, the 68k
    # program), Internet Config's 68k glue
    "pro63": TOOLS / "cw-mac-pro6.3",
    "pro7": TOOLS / "cw-mac-pro7.0",
    # the stub libraries of Apple's Internet Config 2.0.2 kit, and of the CarbonLib SDKs 1.4 (the game) and 1.3.1 (RezLib)
    "ic_sdk": TOOLS / "apple-ic-sdk-2.0.2",
    "carbonlib_sdk": TOOLS / "apple-carbonlib-sdk-1.4",
    "carbonlib131_sdk": TOOLS / "apple-carbonlib-sdk-1.3.1",

    # Mac OS X, 1.1.1
    # Apple's gcc 4.0.1, assembler, archive tools, linker and qsort, and in sdk/ and xcode326/ the 10.4u SDK and libgcc of Xcode 3.2.6
    "applegcc": Path("/opt/applegcc"),
}


class BuildError(Exception):
    pass


def say(*parts):
    print(*parts, flush=True)


# -- Windows programs: every path handed to one is written as Wine's Z: drive (the Unix root) sees it --
def winpath(p):
    return "Z:" + str(Path(p).resolve()).replace("/", "\\")


def winlist(paths):
    return ";".join(winpath(p) for p in paths)


def exe_env(dll_dirs=(), **vars_):
    """The environment of a Windows program: VARS, plus DLL_DIRS searched for its DLLs (FlexLM)."""
    env = dict(os.environ)
    env.update(vars_)
    if dll_dirs:
        env["WINEPATH"] = winlist(dll_dirs)
    env.setdefault("WINEDEBUG", "-all")
    return env


def run_exe(exe, args, cwd=None, env=None, timeout=1800):
    """Run a Windows program; returns (exit code, output). Paths in ARGS must already be winpath()s."""
    with server_lock:
        if WINE and not SERVER:         # one server up before the first programs: of several started together one may find it half up and give up
            quiet = dict.fromkeys(("stdin", "stdout", "stderr"), subprocess.DEVNULL)        # it outlives the call and would keep a pipe open
            SERVER.append(subprocess.run(["wineserver", "-p60"], env=env, **quiet).returncode)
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
