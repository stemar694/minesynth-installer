# MineSynth 0.10.0, 0.9, 0.8, 0.7, 0.6, 0.5, 0.4, 0.3, 0.2 and 0.1 · M-VAVE FM-1 installer

Choose a version before connecting. In 0.3 and 0.4, play the keyboard to strike at the played pitch. ALGORITHM sets rock life from 1 to 24 hits.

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

For 0.1 use releases/0.1 as the build root. For 0.2 use [the original source tree](https://github.com/stemar694/minesynth-installer/tree/123f329). For 0.3 use [its source tree](https://github.com/stemar694/minesynth-installer/tree/f256a77). For 0.4 use [its source tree](https://github.com/stemar694/minesynth-installer/tree/485ca36). For 0.5 use [its source tree](https://github.com/stemar694/minesynth-installer/tree/daa1cb9). For 0.6 use [its source tree](https://github.com/stemar694/minesynth-installer/tree/3d488c7). For 0.7 use [its source tree](https://github.com/stemar694/minesynth-installer/tree/fa2f6a8). For 0.8 use [its source tree](https://github.com/stemar694/minesynth-installer/tree/ed5b648). For 0.9 use [its source tree](https://github.com/stemar694/minesynth-installer/tree/f67d349). The current build root contains 0.10.0.

### Experimental 0.4

The FM-1 mixer runs from RAM to reduce the risk of the TOO SLOW fallback
reported with 0.3. Physical timing remains unverified. If sine takes over,
note the status and use HOME, SELECT MineSynth, then PLAY.

The firmware build stages a copy of the pinned SDK and applies
src/loader/prepare.py to it. During installation, the previous firmware
controls the first stage. After handoff, the new loader displays sector
progress and waits for validation before reporting success. Leave USB
connected through restart and check the installer result.

### MineSynth 0.5 controls

- Knob 4 selects one of 32 stones. Quarry preserves pitch. The display shows the keyboard shift in semitones.
- EDIT toggles equipment. SELECT chooses a worker. PRESETS equips a pickaxe, hammer, axe or sword.
- SEQ toggles the sequencer page. PRESETS selects one of eight slots. SELECT chooses the step, knob 4 sets its stone and ALGORITHM sets length from one to eight.
- PLAY toggles sequencing. Each strike advances one step. Automatic reverse playback goes backwards.
- FX sets grit, ENV sets decay and LFO sets the depth of an eight-strike volume cycle. Turn SELECT to adjust and press the same button to exit.
- SAVE writes all eight patterns, their sound settings and worker tools together. Audio may pause briefly. Wait for BANK SAVED. Playback starts off after reload.

### MineSynth 0.6

Equip a tool with EDIT, SELECT and PRESETS. The pickaxe has a sharp steel
ping. The hammer rebounds after a low thud. The axe bites twice and scrapes.
The sword rings longer. The FM-1 synthesizes four impact buffers at startup.
Playback rate varies with material, damage and contact point, while the
pitched oscillator follows the selected stone and note. FX adjusts grit.

Press ARP for an original two-second percussion roll with a dancing miner
on a rolling stone. Playback continues underneath. No song sample or
third-party game audio is included.

### MineSynth 0.7

Each worker starts with a pickaxe, hammer, axe and sword. A forward or
keyboard strike earns 1 XP. A shattering strike earns 4 XP total. Reverse
playback leaves XP unchanged. Workers take turns starting with worker 1
on each new stone. Set ALGORITHM at least as high as the worker count
to give everyone a turn.

| Level | XP | Unlock |
| --- | --- | --- |
| 2 | 8 | Chisel |
| 3 | 24 | Maul |
| 4 | 48 | Drill |
| 5 | 80 | Tuning fork |

Press EDIT and turn SELECT to inspect a worker. PRESETS cycles unlocked
equipment. Press GLO and turn SELECT for Quarry, Frost, Magma, Grove,
Geode or Abyss. Each has a different reverb decay. PRESETS sets the hall
mix from 0 (dry) to 8. Press the same menu button again to close it.

Press SAVE before powering off. Wait for BANK SAVED. This stores levels,
equipment, biome, hall and all sequence slots. A 0.5 or 0.6 bank still on
the device is read with new workers at level 1. Saving writes the new
format, which older releases cannot read. Keep an older backup before
upgrading. The installer checks the exact module version on restore.
Physical playback and flash persistence have not been verified.

### MineSynth 0.8

Press GLO and set PRESETS to 6 or 7 for a clear comparison. Turn SELECT
to change biome. Hall 0 bypasses the effect. Each room uses different
delay lengths, high-frequency absorption, diffusion, gain and decay.

| Room | First reflection | Character |
| --- | --- | --- |
| Quarry | 19 ms | Separated stone echoes |
| Frost | 35 ms | Bright, spacious wash |
| Magma | 14 ms | Dark, muffled reflections |
| Grove | 7 ms | Close and short |
| Geode | 24 ms | Bright, closely spaced ringing |
| Abyss | 54 ms | Deep, distant echo |

Press EDIT and select the worker. Turn PRESETS to equip an unlocked
tool. Each worker can now reach level 9. The mace unlocks at 100 XP,
saw at 130, bell at 165 and spear at 205. Use SAVE to store progress.

0.8 reads the 0.7 bank already on the device. Back it up before updating.
A 0.7 install rejects banks containing more than 80 XP or newer equipment.
The installer also checks the module version before restoring backups.

### MineSynth 0.9

Keyboard strikes follow the incoming MIDI note by default, including during
sequencing. The FM-1 octave and transpose settings still apply. The automatic
miners keep their own pitch control. Keyboard hits use less tool noise.

- Press ENV and turn knob 1 for attack from 0 to 250 ms per slot. This affects
  keyboard and forward strikes. Reverse swells keep their own envelope.
- In ENV, turn SELECT for decay. Turn knob 2 left for KEYS EXACT or right
  for KEYS STONE to restore stone transposition across all slots.
- Press ENV again to exit. SAVE writes all slots and keyboard tuning.
- Press GLO, choose Abyss with SELECT and compare PRESETS at 0 and 8.
  At 8 the direct strike drops to a quarter of its original amplitude.

Back up the bank before updating. Older banks open with immediate attack
and exact tuning. Older firmware cannot read banks saved by 0.9.
Hardware timing and listening tests are pending.

### MineSynth 0.10.0

- FX knob 1 selects Stone (automatic), Round, Hollow, Brass or Buzz.
  Knob 2 shortens or extends the ring. Knob 3 or SELECT blends the
  pitched body (0) with the tool (8). At 8 there is no pitched oscillator.
  These controls shape keyboard and forward hits. Reverse keeps its swell.
- Compare Round / ring 7 / grit 1 with Buzz / ring 2 / grit 6 on the same
  key. Turn ENV attack down to zero to hear the full tool transient.
- REC opens movement. SELECT chooses worker 1–8, including inactive workers.
  Knob 1 sets walking range (0 stays put), knob 2 sets pace, knob 3 sets
  force from a light tap to a heavy swing. Strike timing stays on the beat.
  Manual keys hit immediately. Press REC to close.
- SAVE stores FX per slot and movement and force per worker across slots.
  Back up before updating. 0.10.0 reads older banks. Older releases cannot
  load 0.10.0 saves. This is an experimental build pending physical tests.
