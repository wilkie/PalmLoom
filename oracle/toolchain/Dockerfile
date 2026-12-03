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
