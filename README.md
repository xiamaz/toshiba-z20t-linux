# Toshiba Portégé Z20T on Linux

## [Internal speakers after suspend](audio/)

On the Z20T-B, the built-in speakers can go silent after deep suspend while headphones still work. The [audio directory](audio/) contains an Arch Linux workaround, a proposed Linux kernel patch and the investigation that led to both.

### Arch Linux quick start

With `base-devel` and `git` installed, run as a regular user:

```sh
git clone https://github.com/xiamaz/toshiba-z20t-linux.git
cd toshiba-z20t-linux/audio
# Review PKGBUILD and the accompanying scripts before installing.
makepkg -si
```

This installs a systemd sleep hook, **not** a replacement kernel. It only acts on the matching Toshiba model and Conexant codec. See [installation and removal](audio/README.md) or [kernel development notes](audio/kernel/README.md).
