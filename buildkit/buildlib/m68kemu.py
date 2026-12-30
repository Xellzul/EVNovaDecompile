#!/usr/bin/env python3
"""m68kemu.py -- the stock Mac "MW C/C++ 68K" IDE plugin on the command line: mwppcemu.py's stand-in for the IDE, with the 68k target and the 68k panels.

    python3 m68kemu.py --plugin DIR [mwppcemu's options] [68k flags] -o obj.o src.c

DIR holds `MW C++ 68K`, `MW C++ 68K.rsrc` and that install's `license.dat`. -macsbug old writes each function's name behind it; -xm c makes a code
resource, whose compiler leaves A4 alone.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mwppcemu as emu  # noqa: E402

CG68 = dict(MODEL=2, ALIGN=3, MC020=5, FARDATA=10, MACSBUG=14, A6=15)


PROJECT_VERSION, CODE_RESOURCE = 8, 2      # the panel `68K Project` begins with its version and the project's type


class Opts68(emu.Opts):
    """mwppcemu's options and the 68k panel's."""

    WORDS = {'-model': ('smart', {'MODEL': 1}), '-intsize': ('2', {}), '-double': ('10', {}), '-align': ('power', {'ALIGN': 2}),
             '-far': ('data', {'FARDATA': 1}), '-macsbug': ('old', {'MACSBUG': 1}), '-xm': ('c', {})}       # an option, its one value here, the panel's fields

    def __init__(self, argv):
        self.b68 = bytearray(32)
        self.b68[CG68['MODEL']] = 1
        self.b68[CG68['A6']] = 1
        self.project = bytes(64)
        super().__init__(self.own(argv))

    def own(self, argv):
        out, i = [], 0
        while i < len(argv):
            a = argv[i]
            if a == '-mc68020':
                self.b68[CG68['MC020']] = 1
            elif a in self.WORDS:
                i += 1
                if argv[i] != self.WORDS[a][0]:
                    raise SystemExit('unsupported %s %s' % (a, argv[i]))
                for k, v in self.WORDS[a][1].items():
                    self.b68[CG68[k]] = v
                if a == '-xm':
                    self.project = struct.pack('>HH60x', PROJECT_VERSION, CODE_RESOURCE)
            else:
                out.append(a)
            i += 1
        return out


class Host68(emu.Host):
    PLUGIN, MACHINE = 'MW C++ 68K', b'68k mac '

    def panel(self, name):
        o = self.o
        return {'C/C++ Compiler': o.fe, 'C/C++ Warnings': o.warn, '68K Global Optimizer': o.go, '68K CodeGen': o.b68,
                '68K Project': o.project, 'CFM68K': bytes(64)}.get(name)

    def write(self, obj):
        """The wrapper MWC68K.exe writes round a one-member library"""
        self.write_mwob(b'M68K', 2, 0, 0, obj)


if __name__ == '__main__':
    sys.exit(emu.main(Opts68, Host68))
