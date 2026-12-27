# Proposed Conexant fixup for the Z20T-B

[`z20t-speaker-clocks.patch`](z20t-speaker-clocks.patch) is a source diff, not a signed-off mailing-list submission. It changes `sound/hda/codecs/conexant.c` only. It is independent of the Arch package.

`HDA_CODEC_QUIRK` matches codec subsystem `1179:0694`, **not** PCI subsystem `1179:0001`. The callback also checks codec ID `0x14f15111`. During `HDA_FIXUP_ACT_INIT` it sends the same vendor command that restored playback manually. The Conexant driver has no separate resume callback here, so `hda_call_codec_resume()` falls back to codec initialization, which calls `cx_init()` and dispatches INIT fixups. This also runs at probe and can run on runtime resume.

## Tested trees

| Source | Verification |
| --- | --- |
| [Sound for-next](https://git.kernel.org/pub/scm/linux/kernel/git/tiwai/sound.git/commit/?id=e98de5351ed1f153c653cd434b09554201607764) `e98de5351ed1f153c653cd434b09554201607764` | Compiled `sound/hda/codecs/conexant.o` with `W=1`; `checkpatch.pl --strict` passed. Not boot-tested. |
| Linux stable `v7.3.11` (`5e357b17c0c27529e0b1b9f1cf9abac3050b4d6f`) | Same diff applied to stable sources, built as an external codec module against the installed Arch `7.3.11-arch1-2` headers. Speakers worked after a real S3 cycle with the userspace hook masked. |

## Review and compile

From this directory, set `tree` to a clean Linux checkout at the target revision. Use a separate output directory containing a suitable `.config` with `CONFIG_SND_HDA_CODEC_CONEXANT=m`. These commands modify the checkout but do not install anything.

```sh
patch=$PWD/z20t-speaker-clocks.patch
tree=/path/to/linux
out=/path/to/kernel-build
git -C "$tree" apply --check "$patch" && git -C "$tree" apply "$patch"
git -C "$tree" diff --check
(cd "$tree" && scripts/checkpatch.pl --strict "$patch")
make -C "$tree" O="$out" olddefconfig
make -C "$tree" O="$out" W=1 sound/hda/codecs/conexant.o
```

For the external module build used in the original experiment, first apply the patch to the matching stable checkout as above. Put that checkout at `$work/stable` and run the following from this directory. The supplied `Kbuild` expects this relative layout. Use the same kernel version as the target headers, not the for-next source.

```sh
work=/path/to/work
mkdir -p "$work/arch-module"
cp Kbuild "$work/arch-module/"
ln -s ../stable/sound/hda/codecs/conexant.c "$work/arch-module/conexant.c"
make -C /usr/lib/modules/7.3.11-arch1-2/build M="$work/arch-module" W=1 modules
```

Do not distribute or force-load that `.ko` on other kernels. Loading an external module taints the kernel and may be blocked by signature enforcement. For ongoing development prefer a separate test kernel and keep a stock boot option.

## Hardware validation

Remove all userspace workarounds first. Check the kernel log for `picked fixup` with codec SSID `1179:0694` and `PM: suspend entry (deep)`. Confirm speakers are audible after wake **without** a manual write. Compare with the [unpatched baseline](../docs/investigation.md). Repeated cycles, idle power management, jack switching, microphone capture and booting the upstream kernel are useful additional checks, not results claimed here.
