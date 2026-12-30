#!/usr/bin/env python3
"""Build EV Nova from this repository's sources into byte-identical copies of the original programs. Pictures, texts and
signatures are copied from your own files: README.md, "What is copied".

    python buildkit/build.py win                EV Nova.exe 1.0.10 for Windows
    python buildkit/build.py win109             1.0.9; win1061 and win106 are 1.0.6.1 and 1.0.6
    python buildkit/build.py ce                 the EV Nova CE build of the same sources (-DCEFIX)
    python buildkit/build.py mac1010            EV Nova 1.0.10 for Mac OS: the data fork (Classic + Carbon)
                                                and the resource fork (the 68k program, resources); mac109,
                                                mac108, mac106, mac104, mac103, mac102, mac101, mac100 are the older ones
    python buildkit/build.py mac111             the mac 1.1.1 Universal binary (i386 + ppc)
    python buildkit/build.py all                all of them (those the image has the inputs of)

Options:
    --no-pin-date    keep the link time in the headers instead of the original's date
    --unsigned       leave the code signature off (win, mac111): runs the same, not identical

Every output goes to buildkit/out/<target>/. At the end each one's SHA-256 is printed beside the
SHA-256 of the original it reproduces: IDENTICAL or DIFFERENT (ce has no original: BUILT).
"""
import argparse
import sys
import time
import traceback
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from buildlib import host  # noqa: E402
from buildlib.host import PATHS, BuildError, say  # noqa: E402

# The originals, by SHA-256: what an identical build reproduces.
PINS = {
    "win": "43e8db386caa0fd32d48e8b5a45b81c894063870a0b52e95ef89a1c6471a248c",      # EV Nova.exe 1.0.10, signed
    "win109": "f2a8dcf8a984546cd83ec2167cc5474e1a00ee099951210304cd0cfc6b5b6229",   # EV Nova.exe 1.0.9
    "win1061": "c4967daab5c743b67c3c5752198d9ee896af11f8adf7ec6494bd271c729d173c",  # EV Nova.exe 1.0.6.1
    "win106": "2218edb93509f52ab142840e48d1dd865305f3add1cc3161954b87eca158366c",   # EV Nova.exe 1.0.6
    "ce": None,                                                                     # no original: it has to build and link
    "mac1010": "b81b382b28bb539991f2097371fd596ef2d8ae2e312aeefc2d3f104f01c8ed10",  # EV Nova 1.0.10 for Mac OS, data fork
    "mac109": "61d2027ce6113c1a04945612e3952b42bbc4d58facc2937780f58c6e2965b4c6",   # EV Nova 1.0.9 for Mac OS, data fork
    "mac108": "f5f2c831524940abfb79e0809f95ad9c371440c07451ac222071edd40c7dc726",   # EV Nova 1.0.8 for Mac OS, data fork
    "mac106": "20b1f71614f3908e0833e02663778e5287f696a1a4e6d7ea2eced4c39ae4cac1",   # EV Nova 1.0.6 for Mac OS, data fork
    "mac104": "549ae0cce74f90bf57ff8d67fb65ed02fefae3f5af589863824d8ed8962c750c",   # EV Nova 1.0.4 for Mac OS, data fork
    "mac103": "005e8c2f2121d8549fb686b78c6c3a0b4ff956013a981653a14668032542ef82",   # EV Nova 1.0.3 for Mac OS, data fork
    "mac102": "c7ac5d5313130d704efaa617a48cf89d6f50fe24fedf421933b0c154b9835ed4",   # EV Nova 1.0.2 for Mac OS, data fork
    "mac101": "6a3ac8c37dbea161262381dc5e5ea32e5f193c2a984e011656203bf4f72800af",   # EV Nova 1.0.1 for Mac OS, data fork
    "mac100": "c14cadb667b751a6c17a9bb6d9c13ea791f50ca60268ca040b0d63c9b68cb84a",   # EV Nova 1.0.0 for Mac OS, data fork
    "mac111": "3f880767606bb9219c0f541b747c334d09b70723cc07f11fe1bdf962ec2a1942",   # EV Nova.app 1.1.1, Contents/MacOS/EV Nova
}
TARGETS = list(PINS)
GAME = {"ce": "win"}            # whose copy of the game a target reads, where not its own

# The same of the old Mac versions' resource forks: the 68k program and the resources.
RSRC = {
    "mac1010": "7445011314a0cd8c579fc85c46c53b2973a7294a5e6ce76f74334de5064fbb12",
    "mac109": "d8069be6c4e55e0e87ebb7934c453eb17d1fcfbefaf2e0943ef6f2fa7cd73934",
    "mac108": "0c75e168cb58bab2dd497233703ac78fdd3d3665770a89f06b373e1c2a9f2737",
    "mac106": "09db85be936f9deae186586173c82e6cec33a2e7fd6e5f6fb9e3216838006073",
    "mac104": "2f88b890574c412f6d7464cab8a9436d983a0ed66e749e78cfc2b634bb659a03",
    "mac103": "788a0a3cbb2888e46c821a3d890dc819a6dfaaa71d46fa330405c5479c004511",
    "mac102": "a7d46872c2dd2680fd55ae502bb13fb63f7953269f1c9a2c47efa271aa53ea7e",
    "mac101": "602d86f3f6ef3aa391a035992e6beeacd1982b8ecf4d132106633eb677854aef",
    "mac100": "507016a67bd71b94ab8a0a9a7e46efaa9fd1869c9a3c226e6f8f34e99797ff5b",
}


def build_one(target, out, a):
    """Build TARGET into OUT; returns the output file."""
    if target == "mac111":
        from buildlib import mac111
        return mac111.build(out, signed=not a.unsigned)
    if target.startswith("mac"):
        from buildlib import macppc
        return macppc.build(target, out, pin_date=not a.no_pin_date)
    from buildlib import win
    return win.build(target, out, pin_date=not a.no_pin_date, signed=not a.unsigned)


def build_rsrc(target, out, data_fork):
    """Build the resource fork of old Mac version TARGET, whose data fork is built; returns (SHA-256, verdict)."""
    from buildlib import mac68k
    try:
        f, differ = mac68k.build(target, out, data_fork)
    except Exception as e:          # whatever it is, the data fork keeps its verdict
        say("FAILED: %s" % (e if isinstance(e, BuildError) else traceback.format_exc()))
        return "-", "FAILED"
    sha = host.sha256(f)
    return sha, "IDENTICAL" if sha == RSRC[target] else "DIFFERENT " + ", ".join(differ)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0], formatter_class=argparse.RawDescriptionHelpFormatter,
                                 epilog=__doc__.split("\n\n", 1)[1])
    ap.add_argument("target", choices=TARGETS + ["all"])
    ap.add_argument("--no-pin-date", action="store_true")
    ap.add_argument("--unsigned", action="store_true")
    a = ap.parse_args()
    have = [t for t in TARGETS if (PATHS["games"] / GAME.get(t, t)).is_dir()]       # the image has a game only where it has its tools too
    if a.target != "all" and a.target not in have:
        raise BuildError("%s was left out when the image was built: its inputs were not in the folder "
                         "(README.md); the image has %s" % (a.target, " ".join(have) or "none"))
    targets = have if a.target == "all" else [a.target]
    results, rsrc = [], {}
    for t in targets:
        out = host.OUT / t
        out.mkdir(parents=True, exist_ok=True)
        say("== %s -> %s" % (t, out))
        t0 = time.time()
        try:
            f = build_one(t, out, a)
        except BuildError as e:
            say("FAILED: %s" % e)
            results.append((t, "-", "FAILED"))
            continue
        sha = host.sha256(f)
        plain = not a.no_pin_date and not a.unsigned
        results.append((t, sha, "BUILT" if PINS[t] is None else "IDENTICAL" if sha == PINS[t] else "DIFFERENT" if plain else
                        "different (expected: %s)" % ("--no-pin-date" if a.no_pin_date else "--unsigned")))
        if t in RSRC:
            rsrc[t] = build_rsrc(t, out, f)
        say("   %s, %.0f s" % (f, time.time() - t0))

    say("")
    say("%-8s %-64s %s" % ("target", "SHA-256 of the build", "against the original"))
    for t, sha, verdict in results:
        say("%-8s %-64s %s" % (t, sha, verdict))
        say("%-8s %-64s (%s)" % ("", PINS[t] or "-", "the original's" if PINS[t] else "it has no original"))
        if t in rsrc:
            say("%-8s %-64s RSRC %s" % ((t,) + rsrc[t]))
            say("%-8s %-64s (%s)" % ("", RSRC[t], "the original's"))
    good = all(r[2] in ("IDENTICAL", "BUILT") for r in results) and all(r[1] == "IDENTICAL" for r in rsrc.values())
    return 0 if good else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except BuildError as e:
        say("ERROR: %s" % e)
        sys.exit(2)
