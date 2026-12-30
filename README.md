# EvNovaDecompile

A matching decompilation of Escape Velocity Nova Windows 1.0.10 with r5 CE patch

You need:
Provide files from input-files/README.md
Docker

Prepare build enviroment (takes ages):

`docker build --platform linux/amd64 --build-context inputs=input-files -t evnova-buildkit buildkit`

Run build:

`docker run --rm --platform linux/amd64 --security-opt seccomp=unconfined -v "$PWD":/repo evnova-buildkit`

# Code:

Possbile mistakes of the original are kept and marked `/* BUG: what goes wrong */`.

## Credits:
andrews05 for CE patches - https://github.com/ev-community/EV-Nova-CE