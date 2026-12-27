#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
set -euo pipefail
umask 077
case ${1:-} in working|broken|resumed) ;; *) echo 'Usage: bash tools/snapshot.sh working|broken|resumed' >&2; exit 2;; esac
out="${XDG_STATE_HOME:-$HOME/.local/state}/z20t-speaker-fix/$1"
mkdir -p "$out"
# Keep playback active with silence so power and routing states are comparable.
dd if=/dev/zero bs=192000 count=4 status=none | timeout 8 pacat --playback --raw --rate=48000 --channels=2 --latency-msec=100 &
pid=$!
sleep 1
grep -q RUNNING /proc/asound/PCH/pcm0p/sub0/status || { echo 'PCH not playing' >&2; exit 1; }
cp /proc/asound/PCH/codec#0 "$out/codec"
amixer -c PCH contents > "$out/mixer"
LC_ALL=C pactl list sinks > "$out/sinks"
wait "$pid"
echo "Saved $out"
