# Toshiba Portégé Z20T-B tablet mode

`z20t_tablet` is a standalone Linux input driver. It reports `EV_SW / SW_TABLET_MODE` so desktops can react to the detachable, reversible keyboard dock. It runs alongside `toshiba_acpi` and does not patch the kernel or require `acpi_call`.

## Install on Arch Linux

For a **fresh install**, install `base-devel` and headers matching your kernel (`linux-headers` for `linux`, `linux-lts-headers` for `linux-lts`). Review `PKGBUILD` and `dkms.conf`, then run from this directory as a regular user:

```sh
makepkg -si
dkms status z20t-tablet/1.0
sudo modprobe z20t_tablet
```

Check that DKMS reports `installed` for `uname -r`. The package installs a modules-load file for subsequent boots. Module builds require matching headers after kernel upgrades, too.

If you already installed `z20t-tablet/1.0` manually, skip installation. The package uses the same DKMS name and `/usr/src/z20t-tablet-1.0` directory. Do not overwrite an existing manual installation with pacman.

## Verify

Run `sudo evtest` and select **Toshiba Z20T Tablet Mode Switch**. Check the initial switch state, then detach the panel, attach it backwards and return it to laptop orientation. Allow the dock to settle after each change. Moving between two tablet positions does not generate a redundant switch event.

| Panel position | ACPI `PLST` | `SW_TABLET_MODE` |
| --- | --- | --- |
| Normal, closed / open | `0x00` / `0x02` | 0 |
| Reversed, closed / open | `0x01` / `0x03` | 1 |
| Detached | `0x04` | 1 |

Repeat after suspend and resume. To inspect the firmware readings, run `journalctl -k -b -g z20t_tablet`. The driver only reports the switch; the desktop decides whether to rotate the screen or show a touch keyboard.

## Firmware interface

The module checks for DMI vendor `TOSHIBA` and product `PORTEGE Z20T-B`. It reads the one-byte buffer returned by `\_SB.VALZ.PLST` on load, then rechecks 300 ms after ACPI notifications `0x86` or `0x94` and after resume. The delay lets paired dock notifications settle. A failed initial read prevents loading; a later failed read releases tablet mode.

The packaged source was compiled against Arch Linux `7.3.11-arch1-2`. Other kernel versions and Z20T variants have not been verified here.

## Remove the Arch package

```sh
sudo modprobe -r z20t_tablet
sudo pacman -R z20t-tablet-dkms
```
