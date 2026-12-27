#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
# Test only a private copy with fake sysfs and a logging stub, never real hardware.
set -eu
sandbox=$(mktemp -d)
trap 'rm -rf -- "$sandbox"' EXIT
hook=$(<z20t-speaker-resume)
hook=${hook//\/sys\/class/./class}
hook=${hook//\/usr\/bin\/hda-verb/./log-verb}
hook=${hook//\/dev\/snd/./snd}
cd "$sandbox"
printf '%s\n' "$hook" > hook
printf '%s\n' '#!/bin/sh' 'echo "$@" >> calls' > log-verb
chmod +x log-verb
mkdir -p class/dmi/id class/sound/{hwC0D0,hwC4D2}
echo TOSHIBA > class/dmi/id/sys_vendor
echo 'PORTEGE Z20T-B' > class/dmi/id/product_name
echo 0x80862808 > class/sound/hwC0D0/vendor_id
echo 0x11790694 > class/sound/hwC0D0/subsystem_id
sh hook post suspend  # missing codec attributes
echo 0x14f15111 > class/sound/hwC4D2/vendor_id
echo 0x11790001 > class/sound/hwC4D2/subsystem_id
sh hook post suspend  # PCI SSID instead of codec SSID
echo 0x11790694 > class/sound/hwC4D2/subsystem_id
sh hook pre suspend
sh hook post hibernate
sh hook post hybrid-sleep
echo OTHER > class/dmi/id/product_name
sh hook post suspend
echo 'PORTEGE Z20T-B' > class/dmi/id/product_name
echo OTHER > class/dmi/id/sys_vendor
sh hook post suspend
[[ ! -e calls ]]
echo TOSHIBA > class/dmi/id/sys_vendor
sh hook post suspend
[[ $(<calls) == './snd/hwC4D2 0x1b 0x3a0 0x03' ]]
echo 'Hook dispatch tests passed.'
