# MineSynth installer

Choose 0.10.0 (experimental default), 0.9, 0.8, 0.7, 0.6, 0.5, 0.4, 0.3, 0.2 or 0.1 before connecting. Disconnect to change versions. The installer targets a single standalone FM-1.
The UI is shared by the static HTTPS site, offline file and Capacitor shell.
There is no application server. Only the connected client talks to the device.

## Protocol baseline

Pinned FM1-Dock revision f3c45e82b2a9b1ee9456b381b9f5246a480d0b5c.
See firmware/src/ota.c, firmware/loader/loader.c, docs/dock.js and
docs/install/fm1ota.js there. Preserve the GPL-3.0-only notices.

- A SysEx handshake supplies model and software identity, no unique unit ID.
  FM-1_998 is shared by releases 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9 and 0.10.0. Dock INFO can supply the
  actual release. The loader's ota-FM-1_900 identity is also shared.
- Only a user-confirmed update may stage the loader. The device pulls up
  to 512 bytes per request. Preserve the original settling delays. A second
  USB enumeration starts the loader. Another returns to the application.
  Counts are requests, not bytes of flash successfully programmed.
- A disconnect during writes can leave the unit in loader mode. Never start
  recovery on discovery. Resuming re-serves the package and requires a
  separate user confirmation. A loader identity cannot establish what file
  was interrupted. Only resume a known interruption of this exact image.
- There is no general installed firmware export in the inspected protocol.
  Preset banks (.hbk) only cover compatible responding Dock modules. They
  cannot restore an operating system, arbitrary firmware or absent modules.
- Web MIDI does not expose a trustworthy physical USB bus or serial number.
  Only connect one FM-1 by USB. Exclude known virtual/network/Bluetooth
  endpoints. A bridged port can still be indistinguishable from local USB.
- Validate the board, product, loader marker, file CRCs and release digest.
  A digest bundled with HTML detects damage but cannot prove publisher
  identity. No release signing key is assumed.

## Build and deployment

The development build uses build/sdk at the revision above, esbuild 0.25.0,
Python 3.11 and Node. From the project root set ESBUILD to the executable,
run python3 build-web.py and python3 tests/web.py. Type-check the transport
with TypeScript 5.0.4 using tsc -p installer. Each pinned release in
release.json must match the package. For a fresh checkout the script reads
the corresponding embedded package from the checked-in Pi page, validates its pinned SHA
and checks its layout with the upstream installer. Update the manifest
deliberately for new firmware. The website contains no remote dependencies.

- build/pages/index.html is the static HTTPS deployment.
- minesynth-pi/index.html is the identical existing Raspberry Pi target.
- build/MineSynth-Mac.zip remains the offline file for browsers permitting
  local MIDI access. Prefer the HTTPS site.
- installer/www receives the same page for the [iOS shell](native/README.md).

Choose Settings → Pages → GitHub Actions. Pushes to the default branch
publish automatically. To redeploy, choose Actions → MineSynth installer
→ Run workflow on that branch. Pull requests and other branches only test.
The workflow checks the deployed HTTPS response against the build digest.
All assets are inline, including when hosted under a repository subpath. Review distribution rights, provide corresponding source
and license notices, and review the repository's visibility before publishing.
The workflow publishes only the static page. No uploaded device information
or firmware update requests go to GitHub.

## Using the installer

Use a secure browser with Web MIDI and SysEx support. Plug in one FM-1
with a USB data cable, close other MIDI apps and select Connect FM-1.
Check the model and save compatible presets before installing. Select Install
MineSynth and review the confirmation. Keep power connected and the window
visible through both restarts. On a timeout save the exact status message.
Use the separate recovery prompt only for this same interrupted release.

No physical platform is certified. Desktop browsers on macOS, Windows
and Linux and USB host capable Android devices need testing. iOS and
iPadOS require the native plugin when Web MIDI is unavailable.


## Android Chrome diagnostics

Open the HTTPS page in Chrome and connect one FM-1 using a data-capable
USB-C cable or USB host adapter. Expand MIDI diagnostics. Choose Connect
FM-1 and allow MIDI and SysEx access. This only requests access and
identifies the device. Look for an input and output and an OUT handshake
followed by IN data. If ports are missing, check the USB cable and host
mode. If access was denied, check Chrome's site permissions.

The log displays UTC timestamps and hexadecimal bytes on the active pair.
It retains up to 160 recent entries or 64 KiB of text in memory. Individual
messages show up to 1,024 bytes. Copy log includes the current capability
summary and recent events. Clear log removes events and the last error.
Review device names and preset data before sharing a copy.
