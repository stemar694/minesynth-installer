# MineSynth 0.2 · M-VAVE FM-1 installer

Open the published GitHub Pages site in Chrome over HTTPS. Connect a single
standalone M-VAVE FM-1 with a USB data cable, choose **Connect FM-1** and
allow MIDI access. Expand MIDI diagnostics to inspect the available ports
and traffic. Connecting alone does not install firmware.

This is experimental firmware. Hardware compatibility remains unverified.
Save important presets and make sure you have a recovery option before
confirming an update. Do not disconnect power or USB during transfer.
The protocol does not support a full backup of installed firmware.
Device communication and diagnostic data stay on the client.

## Source and build

The [installer guide](installer/README.md) covers the web build and tests.
Use [FM1-Dock at the pinned revision](https://github.com/joakimeriksson/fm1-dock/tree/f3c45e82b2a9b1ee9456b381b9f5246a480d0b5c)
for the updater, host firmware, loader, and packaging tools. See its
[license notices](https://github.com/joakimeriksson/fm1-dock/blob/f3c45e82b2a9b1ee9456b381b9f5246a480d0b5c/LICENSING.md).
The source for the bundled instrument is in src/core and src/MineSynth.
The installer uses the FM1-Dock and Felucca updater, GPL-3.0-only.

For developers rebuilding the firmware on Linux, put that checkout at
build/sdk and follow the upstream toolchain instructions. Set JIELI_TOOLCHAIN
to the JieLi Linux compiler directory and AC79_SDK to JieLi AC79NN SDK
V1.2.1 (2023-12-13). Run build-firmware.sh from this directory. The web
workflow verifies the pinned package independently of firmware compilation.
