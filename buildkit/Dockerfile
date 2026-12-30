# syntax=docker/dockerfile:1.4
# The build host of EV Nova 1.1.1 for Mac OS X. From the repository's root:
#   docker build --platform linux/amd64 --build-context inputs=input-files -t evnova-mac-1.1.1 buildkit
# It builds Apple's compiler, assembler and linker from their published source and takes the SDK and your copy of the game out of
# your input-files/. The image holds Apple's SDK and parts of the game: keep it to yourself.
FROM --platform=linux/amd64 ubuntu:20.04
SHELL ["/bin/bash", "-ec"]
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        python3 p7zip-full cpio gzip ca-certificates patch build-essential gcc-7 g++-7 flex bison texinfo m4 make file \
        clang llvm-dev libxml2-dev uuid-dev libssl-dev libblocksruntime-dev autoconf automake libtool \
    && rm -rf /var/lib/apt/lists/*

COPY applegcc/ /src/

# gcc 4.0.1 for both processors, the assembler and the archive tools, the Mac's qsort
RUN --mount=type=bind,from=inputs,target=/inputs cd /inputs; \
    grep mac111-source/ SHA256SUMS | sha256sum -c -; \
    bash /src/build_applegcc.sh /inputs/mac111-source

# the 10.4u SDK out of Xcode 3.2.6, then the linker, which needs that Xcode's headers
RUN --mount=type=bind,from=inputs,target=/inputs cd /inputs; \
    grep xcode SHA256SUMS | sha256sum -c -; \
    bash /src/extract_sdk.sh /inputs/xcode_3.2.6_and_ios_sdk_4.3.dmg; \
    bash /src/build_ld64.sh /inputs/mac111-source

# from your copy of the game: the program, to compare with, and Ambrosia's three frameworks, to link with
RUN --mount=type=bind,from=inputs,target=/inputs cd /inputs; \
    grep EV_Nova_1.1.1 SHA256SUMS | sha256sum -c -; \
    app="EV Nova/EV Nova.app/Contents"; \
    files=("$app/MacOS/EV Nova"); \
    for f in AmbrosiaTools ASWDebug ShortcutRecorder; do files+=("$app/Frameworks/$f.framework/Versions/A/$f"); done; \
    7z x -y -o/tmp/dmg EV_Nova_1.1.1_for_Mac_OS_X.dmg "${files[@]}" > /dev/null; \
    mkdir -p /opt/evnova; mv "/tmp/dmg/$app" /opt/evnova/game; rm -rf /tmp/dmg

WORKDIR /repo
CMD ["python3", "/repo/buildkit/build.py"]
