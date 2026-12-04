# The toolchain the probes are built with: prc-tools 2.3 (GCC for Palm OS,
# as patched to build on current systems by prc-tools-remix) and Palm's SDK.
#
# Everything is pinned: the base image by its digest, the toolchain's
# package by its SHA-256, the SDK by its commit. Nothing here is committed
# but this file; the SDK's headers are Palm's, and stay in the image.

FROM debian@sha256:e67eeead736ff7bbe258ef088bff683635c561b1fcfefad0806c1df4ab49ce0e

RUN apt-get update \
 && apt-get install -y --no-install-recommends ca-certificates curl git \
 && rm -rf /var/lib/apt/lists/*

ARG PRC_TOOLS=https://github.com/jichu4n/prc-tools-remix/releases/download/v2.3.6/prc-tools-remix_2.3.6.bookworm_amd64.deb
ARG PRC_TOOLS_SHA256=2fc6ca21ef3af1590fe660ec3b9a351078718acfe75b33f2c9f8d9ecc6e96663
RUN curl -fsSL -o /tmp/prc-tools.deb "$PRC_TOOLS" \
 && echo "$PRC_TOOLS_SHA256  /tmp/prc-tools.deb" | sha256sum -c \
 && dpkg -i /tmp/prc-tools.deb \
 && rm /tmp/prc-tools.deb

# PilRC, the resource compiler: a probe with resources (forms, menus,
# alerts) has them in a .rcp beside its .c.
ARG PILRC=https://github.com/jichu4n/pilrc/releases/download/2.3.91/pilrc_3.2.91.bookworm_amd64.deb
ARG PILRC_SHA256=5236d9ac977219701221c3b4a5bf0678a6b22d4bb35f0eb92207a376c159e156
RUN curl -fsSL -o /tmp/pilrc.deb "$PILRC" \
 && echo "$PILRC_SHA256  /tmp/pilrc.deb" | sha256sum -c \
 && dpkg -i /tmp/pilrc.deb \
 && rm /tmp/pilrc.deb

# PilRC again, from the source of the same release, with one line
# mended: on a 64-bit host it keeps a table's column widths as longs in room
# made for ints, and a table of three columns or more overruns the heap.
# Its binary takes the package's place.
ARG PILRC_SOURCE=https://github.com/jichu4n/pilrc
ARG PILRC_COMMIT=981f88186a1aee57c4c19adc5c497016f01a4743
RUN apt-get update \
 && apt-get install -y --no-install-recommends build-essential autoconf automake \
 && git init -q /tmp/pilrc \
 && git -C /tmp/pilrc fetch -q --depth 1 "$PILRC_SOURCE" "$PILRC_COMMIT" \
 && git -C /tmp/pilrc checkout -q FETCH_HEAD \
 && grep -q 'numColumns), sizeof(int))' /tmp/pilrc/pilrc.c \
 && sed -i 's/numColumns), sizeof(int))/numColumns), sizeof(p_int))/' /tmp/pilrc/pilrc.c \
 && cd /tmp/pilrc/unix && aclocal && automake --add-missing && autoconf \
 && CFLAGS="-std=gnu89 -w" ./configure -q --prefix=/usr >/dev/null \
 && make -s >/dev/null && install -m 0755 pilrc /usr/bin/pilrc \
 && cd / && rm -rf /tmp/pilrc /var/lib/apt/lists/*

# Palm's SDKs, 1.0 to 5.0, as archived. The probes are built against 3.5,
# the first whose headers are the ones the documentation of 3.0's calls
# names (<PalmOS.h>).
ARG PALM_SDK=https://github.com/jichu4n/palm-os-sdk
ARG PALM_SDK_COMMIT=1fa22066ca0f8b74949c14dd1d626294145d1c09
RUN git init -q /opt/palmdev \
 && git -C /opt/palmdev fetch -q --depth 1 "$PALM_SDK" "$PALM_SDK_COMMIT" \
 && git -C /opt/palmdev checkout -q FETCH_HEAD \
 && rm -rf /opt/palmdev/.git \
 && palmdev-prep -d sdk-3.5

WORKDIR /work
