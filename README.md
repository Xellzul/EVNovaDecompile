# EvNovaDecompile

A matching decompilation of Escape Velocity Nova

Versions (link = branch for only that version): 
 - [Community Edition r5 (Win 1.0.10)](https://github.com/Xellzul/EVNovaDecompile/tree/win-1.0.10-CE)
 - Windows - 1.0.6, 1.0.6.1, 1.0.9, [1.0.10](https://github.com/Xellzul/EVNovaDecompile/tree/win-1.0.10)
 - Mac - 1.0.0, 1.0.1, 1.0.2, 1.0.3, 1.0.4, 1.0.6, 1.0.8, 1.0.9, 1.0.10, [1.1.1](https://github.com/Xellzul/EVNovaDecompile/tree/mac-1.1.1)

You need:
Provide files from input-files/README.md
Docker

Prepare build enviroment (takes ages):

`docker build --platform linux/amd64 --build-context inputs=input-files -t evnova-buildkit buildkit`

Run build:

`docker run --rm --platform linux/amd64 --security-opt seccomp=unconfined -v "$PWD":/repo evnova-buildkit   # = build.py all`

# Code:

Possbile mistakes of the original are kept and marked `/* BUG: what goes wrong */`.

## Credits:
andrews05 for CE patches - https://github.com/ev-community/EV-Nova-CE
