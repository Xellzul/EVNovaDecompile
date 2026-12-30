# syntax=docker/dockerfile:1.4
# The build host of EV Nova 1.0.10 for Windows. From the repository's root:
#   docker build --platform linux/amd64 --build-context inputs=input-files -t evnova-win-1.0.10 buildkit
# Wine runs the compilers; unpack/ lays them out from your input-files/. The image holds the Metrowerks tools, Apple's library
# and the game's exe: keep it to yourself.
FROM --platform=linux/amd64 ubuntu:20.04
ENV DEBIAN_FRONTEND=noninteractive
RUN dpkg --add-architecture i386 && apt-get update && apt-get install -y --no-install-recommends \
        wine wine32 wine64 python3 p7zip-full unar unshield \
    && rm -rf /var/lib/apt/lists/*

# a 32-bit Wine prefix, made once; no Mono or Gecko prompts
ENV WINEARCH=win32 WINEPREFIX=/root/.wine WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
RUN wineboot --init && wineserver -w

COPY unpack/ /src/unpack/
RUN --mount=type=bind,from=inputs,target=/inputs python3 /src/unpack/unpack.py /inputs /opt/evnova

WORKDIR /repo
CMD ["python3", "/repo/buildkit/build.py"]
