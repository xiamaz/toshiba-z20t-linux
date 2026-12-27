# z20t-speaker-fix for Arch Linux

On the Toshiba Portégé Z20T-B, the internal speakers can go silent after Linux resumes from deep sleep (S3), even though wired headphones still work. This project provides two alternatives:

- **Arch Linux users:** install the systemd sleep hook below. It runs on the stock kernel and needs no DKMS, kernel headers or manual service activation.
- **Kernel developers:** review the [Conexant driver patch](kernel/z20t-speaker-clocks.patch) and [build notes](kernel/README.md). The patched codec passed one real S3 cycle on the affected laptop with the hook masked. It has not been submitted upstream.

Use only one method at a time. See the [investigation and hardware results](docs/investigation.md) for the evidence and limitations.

## Install

From a trusted checkout, review `PKGBUILD` and the scripts, then run as a normal user with `base-devel` installed:

```sh
makepkg -si
```

Alternatively, if you already have the locally built Arch package:

```sh
sudo pacman -U ./z20t-speaker-fix-1.0-1-any.pkg.tar.zst
```

Pacman pulls in `alsa-tools` for `hda-verb`. The local package is unsigned. No package has been published to the AUR. No reboot is required on a clean installation.

## Test and remove

Unplug headphones, play a familiar sound, suspend with `systemctl suspend`, wake and play the sound again. The package acts on the **next resume**, not at installation. To remove it:

```sh
sudo pacman -R z20t-speaker-fix
```

## Existing installations and kernel testing

Do not install while testing a patched driver. If the driver was swapped temporarily and the hook masked, reboot first. If pacman reports an existing `/usr/lib/systemd/system-sleep/z20t-speaker-resume`, check its owner with `pacman -Qo`. Only move it aside if it is your own unowned regular file, not a mount point or symlink. Keep the backup outside system-sleep, where executable backups would also be run. Remove redundant hooks and remove this workaround once a kernel with the fix is in use.

## Scope

On `post suspend`, the hook checks DMI vendor `TOSHIBA`, model `PORTEGE Z20T-B`, Conexant codec ID `0x14f15111` and codec subsystem `0x11790694`. Card numbers are discovered dynamically. It sends `0x1b 0x3a0 0x03` to restore the speaker clocks; no mixer settings or configuration files are changed. Hibernate and other hardware are skipped. The command restored speakers manually on this system. The package's matching logic was tested with mock devices and a dry run on the Z20T-B; end-to-end testing of the packaged hook on the stock kernel remains pending.

## Contributing

Run `bash test-hook.sh` to test device matching and dispatch without touching any hardware. See [publishing notes](docs/publishing.md) for package builds, AUR preparation and the upstream submission plan. The [mailing-list report](docs/linux-sound-report.txt) is an unsent draft.

License: [GPL-2.0-only](LICENSE).
