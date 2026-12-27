# Toshiba Portégé Z20T-B: internal speakers silent after S3

## Result

On this Z20T-B, the internal speakers work after boot and go silent after real S3 suspend/resume. Wired headphones still work. With the speakers silent, one Conexant vendor command restores playback without rebooting, restarting the sound server or reloading a driver:

```sh
sudo hda-verb /dev/snd/hwC1D0 0x1b 0x3a0 0x03
```

The owner heard sound return in two separate experiments, including a normal suspend with the driver bound. The second test confirmed silence immediately before the write and audible playback afterward. The fix is reproducible in userspace. The same command in the Conexant INIT fixup passed its first real S3 test with the userspace hook masked.

The command matches the OEM driver's clock configuration. The evidence supports a clock-related failure in the speaker path, but we have not measured the clocks, established the physical wiring or observed the Windows driver's resume sequence.

## Test system

| Item | Observed value |
|---|---|
| DMI | TOSHIBA PORTEGE Z20T-B, PT15AE-00900JGR |
| BIOS | 6.40, 2016-03-17 |
| OS / kernel | Arch Linux, `7.3.11-arch1-2` |
| Audio stack | ALSA, PulseAudio 17; `snd_hda_intel`, `snd_hda_codec_conexant` |
| Analog HDA controller | Intel Wildcat Point-LP, `0000:00:1b.0`, PCI `8086:9ca0` |
| **PCI subsystem** | `1179:0001` |
| Codec | Conexant CX20753/4, `0x14f15111`, revision `0x100100` |
| **Codec subsystem** | `0x11790694` (`1179:0694`) |
| ALSA mapping on this boot | PCH card 1, codec 0, PCM device 0; HDMI is a separate card |
| Sleep | `/sys/power/mem_sleep`: `s2idle [deep]`; `deep` enters ACPI S3 |

The owner reports this has occurred for about a decade under Linux and that Windows 10 resumes with working speakers. No first bad kernel or last known-good Linux kernel has been established. Do not label it a recent regression.

## Reproduction and verification

Use this specific machine, unplug headphones, select internal speakers, set a moderate volume, and keep it unchanged. Save work before suspend. Run playback as the logged-in user. `hda-verb` is from `alsa-tools` on Arch.

**Important:** Test the stock baseline and the patched driver **without** any userspace workaround. Remove the package or temporarily move any local hook outside `/usr/lib/systemd/system-sleep/` first. Do not change permissions on bind-mounted files.

```sh
grep . /sys/power/{mem_sleep,pm_test}  # expect [deep] and [none]
grep . /sys/class/sound/hwC*D*/{vendor_id,subsystem_id}
paplay /usr/share/sounds/alsa/Front_Center.wav  # audible at boot
systemctl suspend
```

Wake the machine and reconnect if using SSH. Confirm the kernel actually entered deep suspend. Check the codec IDs again before writing: the card number is not stable. The example below is only for `hwC1D0` with `0x14f15111` / `0x11790694`.

```sh
journalctl -b -k -g 'PM: suspend (entry|exit)|Low-level resume'
paplay /usr/share/sounds/alsa/Front_Center.wav  # silent on unpatched kernel
grep . /sys/class/sound/hwC1D0/{vendor_id,subsystem_id}
# Unpatched baseline only, after confirming the IDs and silence:
sudo hda-verb /dev/snd/hwC1D0 0x1b 0x3a0 0x03
paplay /usr/share/sounds/alsa/Front_Center.wav  # audible
```

For patched-kernel testing, do **not** issue the manual write. To compare the standard ALSA state, run `bash tools/snapshot.sh working` before suspend and `bash tools/snapshot.sh resumed` after wake. The script assumes PCH at PCM device 0, uses PulseAudio-compatible tools and writes under `${XDG_STATE_HOME:-$HOME/.local/state}/z20t-speaker-fix/`. Review diagnostics for personal information before sharing.

## What the tests established

| Test | Result and limits |
|---|---|
| Cold/normal boot vs real deep suspend | Speakers audible after boot, silent after S3. Wired headphones remained usable. No obvious HDA error at resume. |
| Playback while silent | PulseAudio selected the analog speaker port, unmuted at about 70%. ALSA Master and Speaker enabled. PCM reached RUNNING and the hardware pointer advanced. Direct `plughw:PCH,0` playback via `pasuspender` was also silent. |
| Standard HDA and mixer state | During matched silent PCM playback, `working/codec`, `resumed/codec` and `broken/codec` are byte-identical; the three mixer dumps also match. The paired PulseAudio sink dumps differ only in reported latency. These dumps do not expose all vendor state. |
| Speaker pin output toggle | Disabling and restoring pin `0x1d` output did not recover sound. No audible click reported. |
| Codec reconfiguration | With PulseAudio and its socket stopped, `reconfig` successfully reprobed the pins according to the kernel log. Still silent. Attempts with PulseAudio holding the control device failed with `EBUSY` and are not counted. |
| Rebind after S3 | A fresh probe following unbind/bind did not restore sound. A separate PCI reset attempt reported `ENOTTY` in the sequence. Do not claim a successful hardware reset. |
| `s2idle` | Sound survived a single immediate wake (IRQ 9, ACPI). Not evidence for sustained s2idle or an identified wake source. |
| `pm_test` with `deep` selected | Speakers survived `devices`, `platform`, `processors`, and `core`. These exercise suspend preparation and unwind, not actual S3 entry. |
| Driver unbound across real S3 | Unbound `0000:00:1b.0` before suspend and rebound after wake. Probe succeeded but speakers were silent. The normal bound-driver suspend callbacks were not necessary to reproduce the symptom. |
| Alternate DAC | Requested DAC `0x10` instead of `0x11` on pin `0x1d`, then restored selection and mute. Still silent. No known-good boot control trial for this route, so this does not exclude a DAC issue. |
| OEM clock verb | First successful recovery after the unbind/rebind experiment; subsequent normal deep suspend reproduced silence and the same single write restored playback again. No other OEM commands needed for the observed recovery. |

### Relevant local log timeline (local time, same boot)

- 11:05:18 unbind requested; 11:05:22 deep suspend; 11:07:39 resume; 11:08:11 bind and Conexant reprobe.
- 11:13:06 first successful manual clock command.
- 11:22:41–11:26:38 and 11:27:30–11:27:48 further deep cycles. 11:28:16 second successful manual command. The owner verified the audible result; the journal only confirms the suspend and command timing. Do not count the two cycles as two separately verified recoveries.
- 11:29 hook installed. Its effectiveness as a userspace workaround is separate from the kernel test below.

### Patched hardware test 1 — PASS (2026-12-27, local time)

- 11:41:53 the patched v7.3.11 Conexant module (srcversion `60FF3BE128254E793824DBB`) loaded on Arch `7.3.11-arch1-2`. Kernel reported `picked fixup ... for codec SSID 1179:0694`. The unsigned external module tainted this boot.
- 11:41:55 the systemd sleep hook was masked with a temporary bind mount over the hook file. No manual hda-verb command appears in the sudo journal during the test.
- 11:53:10–11:55:54 deep suspend (164 seconds). Low-level resume completed. The owner confirmed audible internal speaker playback after wake. Loaded srcversion and mask rechecked at 11:57. This tests the patched stable module, not a boot of the for-next kernel. Further cycles and jack/mic testing pending.

### Codec observations

The speaker pin `0x1d` was enabled (`0x40`, OUT), powered D0, with DAC `0x11` selected. That DAC was unmuted (`0x41 0x41`) and assigned an active stream during playback. Headphone pin `0x16` selected DAC `0x10`. The speaker pin does not advertise standard EAPD. All three reported codec GPIOs were disabled in both states. Nodes `0x1b` and `0x1c` are vendor-defined. The ACPI HDEF block exposes wake handling; inspection of the DSDT and nine SSDTs did not identify an explicit speaker amplifier control. This does not exclude firmware involvement.

## Why this command

The installed Windows 10 partition was mounted read-only. The SYSTEM hive linked the exact HDA device to `oem18.inf`, section `HdAud2075x4.TAE`, Conexant version `8.66.47.53` (2017-03-20). The hardware ID is `HDAUDIO\FUNC_01&VEN_14F1&DEV_5111&SUBSYS_11790694`. The model section includes `HdAud2075x.AddReg`.

- Local INF lines 140, 228–236 and 1172–1184 establish the device-to-profile-to-command mapping. At line 1184 the OEM describes override 7, `0x01b3a003`, as setting MCLK to 12.288 MHz and bit clock to 3.072 MHz with 32-bit width.
- The active control set's `Control\Conexant\OverrideVerbs` contains that same value at index 7. The device's `Settings\OEM` values include `SyncI2SOutWithSPK=1`, `SyncI2SOutWithHP=0` and `ResumeDelayPeriodInMs=64` (INF lines 1254–1258). These are configuration data, not a trace. No added delay has been demonstrated necessary.
- For codec address 0, node `0x1b`, `hda-verb` arguments `0x3a0 0x03` encode `(0x1b << 20) | (0x3a0 << 8) | 0x03 = 0x01b3a003`. Preserve that exact command on the wire. The hardware-specific meaning is from the OEM description, not from standard HDA controls.

The original Windows configuration, registry, firmware tables and raw logs are not distributed. The evidence supports a clock-related failure, not a confirmed amplifier topology.
