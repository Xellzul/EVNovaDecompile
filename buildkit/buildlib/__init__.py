"""The EV Nova build kit's build path: buildkit/build.py is the entry point.

Modules, in the order a build uses them:
  host       paths, running a Windows exe under Wine, hashes
  coff, pe   the small object, archive and PE edits the Windows link needs
  win        EV Nova.exe 1.0.10 and the CE build: compile, archives, resources, link, post-steps
  macppc     the data fork of mac 1.0.0 to 1.0.10: the Mac compiler plugin under Unicorn, MWLinkPPC, the fork
  mac68k     their resource fork: the 68k program, compiled and linked by the Mac plugins; rfork writes the fork, rfile holds one
  mwppcemu   the plugin host; m68kemu, mwlinkemu: the same for the 68k compiler and the 68k linker
  mac111     the mac 1.1.1 Universal binary: Apple gcc 4.0.1, ld64-97.17, lipo
"""
