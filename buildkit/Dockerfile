# syntax=docker/dockerfile:1.4
# The build host of every target. From the repository's root:
#   docker build --platform linux/amd64 --build-context inputs=input-files -t evnova-buildkit buildkit
# Wine runs the Metrowerks tools, Unicorn the Mac compiler plugins; Apple's compiler, assembler and linker are built from their published source;
# unpack/ lays out the rest from your input-files/. The image holds Apple's SDK, the Metrowerks tools and your game copies: keep it private.
FROM --platform=linux/amd64 ubuntu:20.04
ENV DEBIAN_FRONTEND=noninteractive
RUN dpkg --add-architecture i386 && apt-get update && apt-get install -y --no-install-recommends \
        wine wine32 wine64 python3 python3-pip p7zip-full unar unshield cpio gzip ca-certificates patch \
        build-essential gcc-7 g++-7 flex bison texinfo m4 make file clang llvm-dev libxml2-dev uuid-dev \
        libssl-dev libblocksruntime-dev autoconf automake libtool \
    && rm -rf /var/lib/apt/lists/*
RUN python3 -m pip install --no-cache-dir unicorn==2.1.4 importlib_resources

# a 32-bit Wine prefix, made once; no Mono or Gecko prompts
ENV WINEARCH=win32 WINEPREFIX=/root/.wine WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
RUN wineboot --init && wineserver -w

COPY applegcc/ /src/

# mac111's compilers and assembler; without their source in input-files/mac111-source, or the Xcode dmg, mac111 is left out
RUN --mount=type=bind,from=inputs,target=/inputs cd /inputs; \
    if [ -f mac111-source/gcc_40-5494.tar.gz ]; then \
        grep mac111-source/ SHA256SUMS | sha256sum -c - && bash /src/build_applegcc.sh /inputs/mac111-source; \
    fi

# the 10.4u SDK out of your Xcode dmg, then the linker, which needs that Xcode's headers
RUN --mount=type=bind,from=inputs,target=/inputs cd /inputs; \
    if [ -f xcode_3.2.6_and_ios_sdk_4.3.dmg ] && [ -d /opt/applegcc/cctools ]; then \
        grep xcode_ SHA256SUMS | sha256sum -c - && bash /src/extract_sdk.sh xcode_3.2.6_and_ios_sdk_4.3.dmg \
        && bash /src/build_ld64.sh /inputs/mac111-source; \
    fi

# the Metrowerks tools, Apple's stub libraries and the game copies, unpacked from the inputs folder (unpack/)
COPY unpack/ /src/unpack/
RUN --mount=type=bind,from=inputs,target=/inputs python3 /src/unpack/unpack.py /inputs /opt/evnova

WORKDIR /repo
CMD ["python3", "/repo/buildkit/build.py", "all"]
