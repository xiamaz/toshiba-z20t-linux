# Publishing notes

There are two independent deliverables: an Arch package with a userspace workaround, and a proposed Linux driver fix. Publishing one does not install or submit the other.

## Arch package

Run in `audio/` on Arch as a normal user. Review changes, bump `pkgrel` or `pkgver` as appropriate, and update source checksums if the hook or tests changed.

```sh
bash test-hook.sh
makepkg --verifysource
makepkg --printsrcinfo > .SRCINFO
makepkg -s --cleanbuild --clean
makepkg --source
```

Before a public release, build in a clean Arch chroot (for example with `pkgctl build`), inspect `pacman -Qip` and `pacman -Qlp` for the resulting package, and test installation, resume and removal on the stock kernel. Check `.BUILDINFO` before publishing binaries: local builds can disclose the build host's package inventory. Prefer a signed release from a clean build with checksums. Do not commit generated packages, private logs, Windows files, registry hives or raw ACPI dumps.

For a future AUR submission, check the name is available and follow the [Arch submission guidelines](https://wiki.archlinux.org/title/AUR_submission_guidelines). Use a separate AUR Git checkout with only `PKGBUILD`, `.SRCINFO`, `z20t-speaker-resume` and `test-hook.sh`. The two scripts are local package sources. No compiled package or kernel module belongs in AUR Git.

## Linux sound maintainers

Check for an existing fix and rebase on the maintainers' current tree. See the [build notes](../kernel/README.md), [test results](investigation.md) and [unsent report](linux-sound-report.txt). Turn the reviewed diff into a single commit in a kernel checkout with a concise explanation of the symptom, hardware scope, OEM command and tested results. The project repository commit is **not** the kernel patch submission.

AI assistance was used to investigate the logs and OEM configuration, draft the fix, run build checks and write documentation. The device owner performed the listening tests. Follow the target tree's `Documentation/process/generated-content.rst` and `Documentation/process/submitting-patches.rst`. The human submitter must review the contribution and personally certify the DCO if appropriate. Do not invent a regression commit or claim more hardware testing than was performed.

Generate the submission with `git format-patch -1` in the kernel tree. Run `scripts/checkpatch.pl` and `scripts/get_maintainer.pl` on that file. Review recipients and send plain text inline to the maintainers and `linux-sound@vger.kernel.org`. See [Submitting patches](https://docs.kernel.org/process/submitting-patches.html).
