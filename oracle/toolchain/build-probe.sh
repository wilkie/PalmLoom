#!/bin/sh
# Builds one probe to a .prc, in the toolchain's container.
#
#     build-probe.sh SOURCE STIMULUS
#
# retroracle runs it (oracle.toml, [cases]); both paths are inside oracle/.
# The image is built the first time, from the Dockerfile beside this.

set -eu

source=$1
stimulus=$2
oracle=$(cd "$(dirname "$0")/.." && pwd)
name=$(basename "$source" .c)
image=palmloom-toolchain

inside() {
    case $1 in
    "$oracle"/*) printf '%s\n' "${1#"$oracle"/}" ;;
    *)
        echo "build-probe: $1 is not inside $oracle" >&2
        exit 2
        ;;
    esac
}
source=$(inside "$source")
stimulus=$(inside "$stimulus")

if ! docker image inspect "$image" >/dev/null 2>&1; then
    docker build -q -t "$image" "$oracle/toolchain" >/dev/null
fi

mkdir -p "$oracle/$(dirname "$stimulus")"
docker run --rm -u "$(id -u):$(id -g)" -v "$oracle":/work "$image" sh -euc '
    source=$1 stimulus=$2 name=$3
    # Every probe is the same application to the device: type appl, creator
    # PLpb. A run starts from a device that has none of them.
    m68k-palmos-gcc -palmos3.5 -O1 -Wall -Werror -o "/tmp/$name" "$source"
    # Its resources, if it has any: <name>.rcp beside it, compiled to one
    # .bin a resource.
    rcp="${source%.c}.rcp"
    mkdir /tmp/resources
    if [ -f "$rcp" ]; then
        pilrc -q -I "$(dirname "$rcp")" "$rcp" /tmp/resources >/dev/null
    fi
    build-prc -o "$stimulus" -n "$name" -c PLpb "/tmp/$name" $(ls /tmp/resources/*.bin 2>/dev/null | sort)
    # build-prc dates a database with the time it was made. The same source
    # is to give the same bytes, so its creation and modification dates (at
    # 36 and 40 of the header) are set to 2026-01-01 00:00:00 UTC, in
    # seconds from 1904.
    for at in 36 40; do
        printf "\\345\\173\\151\\200" | dd of="$stimulus" bs=1 seek="$at" conv=notrunc status=none
    done
' sh "$source" "$stimulus" "$name"
