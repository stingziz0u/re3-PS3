<img src="logo.png" alt="re3 logo" width="160">

# re3-PS3

**re3 (GTA III) for the PlayStation 3**, as homebrew built with PSL1GHT.

re3 is the reverse-engineered source code of GTA III. This port runs it
natively on the PS3, with a hardware renderer on the RSX (a PS3 backend for
librw), DualShock 3 controls in the PS2 style, and the game's data read from
your own PC copy.

> **Status: 1.6.3 alpha.** All of the game's missions, the odd jobs and the
> collectibles have been run through the automatic test on real hardware
> without crashes, and the game has been played to 100% on a real PS3. Expect
> bugs anyway and please report them with the log (see
> [Troubleshooting](#troubleshooting)).
> Only tested on real consoles, not on RPCS3.
>
>
> **Known issues:**
> - **Polish, Russian and Japanese** (new in 1.6.2) haven't been tried with a
>   real GTA III translation yet: each one needs the translation's `.gxt` and
>   its font. See [Languages](#languages) to try one.
> - The pause menu stopped taking input once, on the way to loading a game
>   (still drawn, the game running). The log now records every menu page
>   and why a menu takes no input; if it happens to you, please send it.

**No game data is included.** You need a legally purchased copy of GTA III
for PC. The PKG only has the program, its icon and two re3 files (the
PlayStation button icons and the controller picture of the settings page).

## What's new in 1.6.3

- Leaving to the XMB after choosing **Polish, Russian or Japanese** no
  longer ends in an error (the game lost track of the language's font).

## What's new in 1.6.2

- **Polish, Russian and Japanese** in Options → Language when their `.gxt`
  is in `text` (see [Languages](#languages); not tried with a real
  translation yet).
- A text file bigger than the game expects (a `russian.gxt`) no longer
  sends the game back to the XMB.

## What's new in 1.6.1

- **Controller settings > PRESSURE SENSITIVE**: turns the pressure-sensitive
  Cross and Square (accelerate and brake) on or off, as in reLCS-PS3.

## What's new in 1.6

- **The rocket launcher's view over the whole screen**, as in San Andreas
  (the black frame around it is gone; the sniper rifle keeps its scope).
- **The PC intro movies** (`movies/Logo.mpg` and `movies/GTAtitles.mpg`)
  at start up, for testing: only with an empty `USRDIR/videointrotest.txt`.
  X, O or Start skips them.

From Gamer100Dev's [reVC-PS3-Optimised](https://github.com/Gamer100Dev/reVC-PS3-Optimised):

- Shadows filtered right, the headlights on the ground without the
  rectangle around the beam, the ped shadow never wraps to black at the edge
  of its range, the car lights fade smoothly, the long corona streaks
  without their square.
- RSX safety: the waits for the RSX keep waiting instead of reusing memory
  still in use, a full vertex ring starts over instead of dropping draws,
  and damaged textures are refused.

## What's new in 1.5

The performance work of [reLCS-PS3](https://github.com/stingziz0u/reLCS-PS3)
1.1 and 1.2, brought over:

- **The Cell's SPUs at work**: the audio mixer runs on one SPU and the
  particles' sprites (smoke, sparks, explosions, rain, splashes) are built on
  another, so the PPU has that time for the game (in reLCS the mixer alone
  took up to 8 ms of the PPU per frame; 0.3 on the SPU).
- **Smoother streaming**: the game data is read on a thread of its own (the
  game no longer stops to wait for the disk when a new area or car loads),
  true colour textures go straight into the PS3's textures and are finished
  by the texture thread on the PPU's second hardware thread, and the radio,
  music and mission audio changes are opened by the audio stream thread.
- **Faster collision**: a first pass with AltiVec over the triangles'
  bounding boxes skips the exact tests that can't hit.
- The game's busiest code (collision, physics, entities, animation, the
  world, the render list and the RSX pipelines) is built with `-O3`.
- **The log is off by default**: nothing is written to the disk while you
  play. An empty `USRDIR/logson.txt` turns it on (see
  [Troubleshooting](#troubleshooting)).

Fixes:

- **No more square car lights**: the white boxes drawn at every car's
  headlights and tail lights are gone, as in reLCS-PS3 (the coronas and the
  light on the road still are; traffic lights and sirens are unchanged).

## Features

- Native 720p, rendered on the RSX: tiled colour/depth buffers, compressed
  depth and ZCULL, 60+ fps of headroom in the heavy scenes (rain and smoke).
- **30 fps** by default (the rate the game was made for) or **60 fps**:
  *Options > Graphics > Frame rate*. Always in sync with the TV (no tearing).
- PS2-style controls with lock-on aiming, four pad setups, button
  redefinition, inverted look, free camera, right stick sensitivity for third
  person (free camera) and first person (aiming, sniper, look around), 20% to
  200% in steps of 5 and stick dead zones, 5% to 70% (30% the game's
  own; the right one is also where the camera starts turning), in
  *Controller setup > Gamepad settings > Stick settings*; vibration in
  *Gamepad settings*. Pressure-sensitive accelerator and brake, as on the
  PS2 (DualShock 3). PlayStation buttons in the
  on-screen help.
- **Aiming: III / Vice City** (*Controller setup > Gamepad settings*): with
  Vice City, the camera when you lock on with a gun is Vice City's: it looks
  at the target, follows its height and keeps it in the middle of the
  screen, instead of III's over-the-shoulder camera that looks at the player.
  It also picks targets as Vice City does: only what is in front of the
  player, mission characters and whoever is after him first.
- **Map** in the pause menu, Vice City style: the game's radar tiles, every
  safehouse, Ammu-Nation, Pay 'n' Spray and bomb shop, waypoints with X.
- **Collectibles on the map** (*Display > Hidden packages / Rampages / Unique
  jumps on map*, each off by default): hidden packages in lime green,
  rampages in blood red and unique jumps (at the take-off) in orange, on the
  radar (the nearest one at its edge when none is in range) and the pause
  menu map. One you pick up, pass or jump disappears. The jumps come from the
  original `main.scm`: with a modified one they aren't shown.
- **Car spawner** (for testing, off unless there is a file named
  `carspawner.txt` in `USRDIR`, any content): L3 + R3 together on foot. The
  vehicle shows as "ID: name" over the subtitles; Left/Right go one by one,
  L1/R1 by 10 (hold to scroll), X puts you in it, O closes. Boats go on the
  water in front of you (up to 30 m). Trains, helicopters, planes and the RC
  Bandit aren't in the list.
- **MP3 player radio**: put `.mp3` files in `USRDIR/mp3`. *Audio > MP3 volume
  boost* raises it up to twice the music volume, as in Vice City.
- **Skins**: put `.bmp` skins in `USRDIR/skins`, choose them in *Player setup*.
- DXT textures (most of the PC game's) stay compressed in video memory and
  the RSX reads them as they are: 4 times less VRAM than converted, and
  nothing to convert when an area streams in. Mip levels made on the CPU use
  AltiVec.
- *Options > Graphics*:
  - **Mipmaps**: textures that come without smaller versions get them (less
    shimmering in the distance). They are made as textures load: restart
    the game for all of them. Uses more video memory.
  - **Texture filtering**: Default (the game's own), Bilinear, Trilinear,
    Anisotropic 2x to 16x (sharper ground and roads at an angle). With
    Mipmaps off, only the textures that have them in their TXD use them.
  - **Antialiasing**: Off or FXAA (smoother edges, a filter over the
    finished picture: ~2 ms of GPU time and 7 MB of video memory at 720p).
  All three are off/default unless you choose them.
- *Display > Screen size* for overscan, fixed aspect ratios shown with black
  bars, FPS counter (*Graphics > Show FPS*).
- Settings saved in `USRDIR/re3.ini`, saves in `USRDIR/userfiles`.

## Changes from the original

The PS2/PC game was tuned for the PS2's memory: a few things are hard for
that reason alone. re3-PS3 changes these (everything else plays as the
original):

- **Vehicle rampages** (blow up N cars of a kind): while one runs, the
  traffic limits are lifted and the cars of the rampage are asked for, so
  enough of them come.
- **Mission cars**: making room for a new mission entity no longer deletes
  a car a mission script has taken (the script stopped when it looked at
  it again).
- **Horn taps**: a tap of L3 shorter than 250 ms switches the sirens, a
  longer press honks. The original only took presses of 1-3 frames, too
  short at 60 fps.
- **Stuck in the air**: when the player is held in the air between objects
  for a while, he is put on top of what is under him, or back where he
  last stood.

## Installation

1. Install `re3-ps3-1.6.3-alpha.pkg` on a PS3 with homebrew support (CFW or
   HEN), e.g. copy it by FTP and install it with the package manager. It
   appears in the XMB as **re3**.
2. The PKG creates `/dev_hdd0/game/RE3PS3000/USRDIR` with these empty
   folders. From your GTA III PC installation, copy into them (by FTP):

   | Folder  | Contents                                   |
   |---------|--------------------------------------------|
   | `anim`  | the PC game's `anim` folder                |
   | `audio` | the PC game's `audio` folder (big: radio)  |
   | `data`  | the PC game's `data` folder                |
   | `models`| the PC game's `models` folder (keep the two re3 `.txd` already there) |
   | `text`  | the PC game's `text` folder                |
   | `txd`   | the PC game's `txd` folder (loading screens) |
   | `mp3`   | optional: your own music                   |
   | `skins` | optional: player skins (`.bmp`)            |

   Filenames are case-sensitive on the PS3: keep them lowercase, exactly as above.
3. Start **re3** from the XMB.

## Mods

**`USRDIR/mods`**, like a mod loader on the PC: a file put there (in any
subfolder, any letter case) is used instead of the game's file with the same
name, whether that one is loose (`hud.txd`, `handling.cfg`, `main.scm`...)
or inside `gta3.img` (`weapons.txd`, `infernus.dff`...). Nothing has to be
rebuilt: take a mod's files out of its folder or delete them and the
original ones are back. If two files have the same name, the one whose path
comes first in alphabetical order is used. The log lists every file
replaced (`[mods]` lines). Files in `USRDIR` itself (`re3.ini`, settings,
logs), `userfiles` and `mp3` are never replaced. `.img` files inside `mods`
aren't read: take the files out of them with an IMG tool.

Anything made for the PC version of GTA III as data files works:

- TXD textures (in `mods`, loose in `models`/`txd`, or inside `gta3.img`
  with an IMG tool on the PC, then copy `gta3.img` and `gta3.dir`): HD
  loading screens, HUD, fonts, vehicles, peds, buildings. All PC formats are
  read (palettized, 16/32 bit, DXT1/3/5).
- DFF models in GTA III PC format, in `mods` or inside `gta3.img`.
- Data files (`handling.cfg`, `carcols.dat`, `timecyc.dat`, `gta3.dat`...)
  and a modified `main.scm`.

Limits: on the PS3 DXT textures (power of two sizes) stay compressed, as on
the PC, and every other texture takes 4 bytes per pixel (uncompressed) in
the RSX's 216 MB. When video memory runs out (a pack of uncompressed HD
textures, e.g. a 64-tile HD map), the textures that don't fit any more are
compressed into DXT as they load (4 to 8 times smaller, a little less
sharp) instead of turning white; for the best quality, use DXT textures in
the pack. The largest texture size is 4096×4096. Code mods (CLEO, ASI,
plugins that patch the executable) and unconverted assets from other games
or platforms don't work.

### Languages

Polish, Russian and Japanese can be added (since 1.6.2), but they haven't
been tried with a real translation yet (see the known issues). To try one:

1. Copy the translation's text to `text`: `polish.gxt`, `russian.gxt` or
   `japanese.gxt` (`japan.gxt` works too). It must be GTA III's: a Vice
   City or LCS `.gxt` isn't offered (the log says so).
2. Copy the translation's font to `models`, renamed `fonts_p.txd` (Polish),
   `fonts_r.txd` (Russian) or `fonts_j.txd` (Japanese). Translations draw
   their letters in their own font: without it the game's `fonts.txd` is
   used and the text comes out in Latin letters (Russian looks like accented
   Latin). Japanese isn't offered without `fonts_j.txd`.
3. Choose it in **Options → Language**.

If the saved language's file is gone, the game goes back to English. If a
translation looks wrong, please send the log and its files.

## Troubleshooting

- **The log is off by default** (nothing is written to the disk while you
  play). To turn it on, create an empty `USRDIR/logson.txt`; the log is then
  `USRDIR/re3-ps3.log` (the previous one: `re3-ps3.old.log`). Send it with any
  report: it says what the game was doing when it crashed. The tests below
  need it on.
- A black screen at start: create an empty `USRDIR/notiles.txt` (turns off
  the tiled buffers), and report it.
- A texture that looks wrong: create an empty `USRDIR/nodxt.txt` (DXT
  textures converted on the CPU, as before), and report it. If that
  isn't it, an empty `USRDIR/notexthread.txt` converts the textures on the
  game's own thread again (they are converted on a second PPU thread);
  `USRDIR/novmx.txt` makes the mip levels without AltiVec; and
  `USRDIR/dxt32.txt` keeps converted DXT1 textures in 32 bits instead of 16.
- Something not loading, or loading late: an empty `USRDIR/nocdthread.txt`
  reads the game data on the game's own thread again, and
  `USRDIR/notxddirect.txt` converts the TXDs' true colour textures the old
  way. Radio, music or mission audio that misbehaves:
  `USRDIR/nostreamasync.txt` opens the streams on the game's thread again.
  Collisions that look wrong: `USRDIR/novmxcol.txt` turns off the AltiVec
  collision broadphase.
- Sound or particles that look or sound wrong: an empty
  `USRDIR/nospuaudio.txt` mixes the audio on the PPU again,
  `USRDIR/nospuparticles.txt` builds the particles on the PPU again, and
  `USRDIR/spuparticles_ram.txt` keeps them on the SPU but has it write to
  main memory (the PPU copies them for the RSX). Report which one changes
  it, with the log.
- The intro movies: an empty `USRDIR/videointrotest.txt` plays them at
  start up (they need the `movies` folder of the PC game); if they don't
  show, send the log.
- `USRDIR/autotest.txt` runs an automatic test while you watch (load a save
  outdoors first). One line in it chooses the test: nothing (weather, a
  flight over the islands, save/load, side missions, garages), `mode=full`
  (every mission 30 s, odd jobs, rampage, collectibles — it changes the
  game's progress, don't save after it), `mode=gpu` (GPU benchmark),
  `mode=rain`, `mode=leak`. The file is renamed to `autotest.done.txt` when
  the test ends.

## Building

On Linux or WSL (Ubuntu):

1. Install the PS3 toolchain and PSL1GHT (https://github.com/ps3dev/ps3toolchain),
   which ends up in `/usr/local/ps3dev`.
2. Build:

   ```sh
   git clone https://github.com/stingziz0u/re3-PS3.git
   cd re3-PS3
   export PS3DEV=/usr/local/ps3dev PSL1GHT=/usr/local/ps3dev
   export PATH=$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH
   make -C ps3 -j$(nproc)
   make -C ps3 verify
   ```

   The result is `ps3/re3-ps3-1.5-alpha.pkg`.

Other targets: `make -C ps3 DEBUG=1` (debug build with asserts),
`make -C ps3 STAGE=1` (headless test build: loads the game without video,
audio or pad, everything to the log), `make -C ps3 clean`.

The RSX shaders are in the tree already compiled
(`vendor/librw/src/ps3/ps3shaders.h`). To change them you need NVIDIA's `cgc`
and PSL1GHT's `cgcomp` with `cgcomp-relative-constants.patch`; see
`vendor/librw/src/ps3/shaders/build_shaders.sh`.

### Where things are

- `ps3/` — Makefile, PKG icon, patch level.
- `src/skel/ps3/` — platform layer: main loop, file system, pad, log, test.
- `src/audio/sampman_ps3.cpp` — audio (software mixer on libaudio, MP3/WAV streams).
- `vendor/librw/src/ps3/` — librw's RSX backend: VRAM, rasters, pipelines, shaders.
- `src/core/config.h` (`__PS3__` section) — what the PS3 build turns on and off.

## Credits

- The [re3 team](https://github.com/GTAmodding/re3) for re3, and aap for
  [librw](https://github.com/aap/librw).
- The [ps3dev](https://github.com/ps3dev) people for ps3toolchain and PSL1GHT.
- lieff for [minimp3](https://github.com/lieff/minimp3).
- phoboslab for [pl_mpeg](https://github.com/phoboslab/pl_mpeg) (the intro
  movies).
- Gamer100Dev for the fixes of
  [reVC-PS3-Optimised](https://github.com/Gamer100Dev/reVC-PS3-Optimised).

The original re3 README is kept as [README.re3.md](README.re3.md).

## License

See [LICENSE](LICENSE). Grand Theft Auto III is © Rockstar Games /
Take-Two Interactive. This project is not affiliated with or endorsed by
Rockstar Games, Take-Two Interactive or Sony Interactive Entertainment.

## AI disclosure

This project's code was written collaboratively with Claude (Anthropic),
working through this port with me in real time over many sessions. Every
bit of testing and debugging was done by me on real hardware.
