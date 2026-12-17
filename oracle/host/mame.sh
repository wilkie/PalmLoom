#!/bin/sh
# One run of the reference under MAME, with no window: what retroracle runs
# as PalmLoom's host (oracle.toml, [host.mame]).
#
#     mame.sh -version
#     mame.sh RUN STIMULUS OUTPUT DRIVER BIOS RAMSIZE ROM ROMFILE LAUNCH WITH TIMELINE
#
# RUN is the run's own directory: MAME's ROM path is laid out in it, with
# ROMFILE under the name MAME knows it by (ROM), and nothing of MAME's own
# settings is read or kept. WITH and TIMELINE are a program case's own
# files and its timeline (record.lua). record.lua does the rest.

set -eu

# MAME is given no display: with none it does not wait on one. It waits even
# to say its version, a minute or more where a display is named and does not
# answer.
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
unset DISPLAY WAYLAND_DISPLAY

if [ "${1:-}" = -version ]; then
    exec mame -version
fi

run=$1 stimulus=$2 output=$3 driver=$4 bios=$5 ramsize=$6 rom=$7 romfile=$8
PALMLOOM_LAUNCH=$9 PALMLOOM_WITH=${10:-} PALMLOOM_TIMELINE=${11:-[]}
here=$(cd "$(dirname "$0")" && pwd)
PALMLOOM_HOST=$here
export PALMLOOM_WITH PALMLOOM_TIMELINE PALMLOOM_HOST

mkdir -p "$run/roms/$driver"
ln -sf "$romfile" "$run/roms/$driver/$rom"

PALMLOOM_STIMULUS=$stimulus
PALMLOOM_OUTPUT=$output
PALMLOOM_NAME=$(basename "$stimulus" .prc)
export PALMLOOM_STIMULUS PALMLOOM_OUTPUT PALMLOOM_NAME PALMLOOM_LAUNCH
# For looking: PALMLOOM_INSTRUCTIONS, "FILE FROM TO", has every instruction
# the processor runs from FROM to TO emulated seconds written to FILE, by
# MAME's debugger, run with no window of its own (record.lua).
debug=
if [ -n "${PALMLOOM_INSTRUCTIONS:-}" ]; then
    debug="-debug -debugger none"
fi
cd "$run"
# shellcheck disable=SC2086
exec mame "$driver" -bios "$bios" -ramsize "$ramsize" -rompath roms $debug \
    -video none -sound none -nothrottle -skip_gameinfo \
    -noreadconfig -nonvram_save \
    -cfg_directory cfg -nvram_directory nvram -snapshot_directory snap \
    -seconds_to_run 90 -autoboot_script "$here/record.lua"
