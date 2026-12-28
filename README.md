<p align="center"><img src="docs/banner.jpg" alt="Live Wallpaper: animated wallpapers for Linux" width="100%"></p>

# Live Wallpaper

A small Wallpaper Engine style manager for animated wallpapers on Linux (Wayland).
It shows your Steam Workshop wallpapers in a thumbnail gallery and applies them with one click.

Built and tested on Pop!_OS 24.04 with the COSMIC desktop.

## Features

- Thumbnail gallery of every wallpaper in your Workshop folder, with search and a type filter
- Video wallpapers, played with [mpvpaper](https://github.com/GhostNaN/mpvpaper)
- Scene and web wallpapers, run with [linux-wallpaperengine](https://github.com/Almamu/linux-wallpaperengine)
- Each wallpaper's own settings (sliders, toggles, colours, choices), remembered per wallpaper
- A per-wallpaper switch to draw scene characters as still images, as a fallback
- For every wallpaper: alignment, scale, offset, rotation and flips, applied live
  (scene and web wallpapers need the patched engine)
- For videos also: brightness, contrast, saturation, hue, gamma and speed, applied live
- A Workshop tab that works like Wallpaper Engine's: browse and search every Workshop wallpaper in a
  thumbnail grid, sort by trending, most subscribed, top rated or newest, and filter with every
  Workshop tag (type, age rating, category, genre, resolution, features, asset and script tags);
  your filter choices are remembered
- Subscribe and unsubscribe with one click, from the Workshop tab or by right-clicking an installed
  wallpaper. Unsubscribing deletes the wallpaper's files from your computer straight away
- Download progress for every wallpaper you subscribe to: a bar and percentage on its tile, size,
  speed and time left in the side panel, and a Downloads menu in the top bar with one combined bar
  for the whole batch plus a row for each wallpaper
- Select mode: tick several installed wallpapers and unsubscribe from all of them at once
- A Discover tab with rows of fresh picks (trending, most subscribed, top rated, newest, and more),
  using the same filters and the same subscribe panel as the Workshop tab
- Workshop filters shown as cards of clickable pills, with one-click reset to the defaults
- A background playlist: pick wallpapers, choose how often they change (1 minute to 1 day) and
  whether to shuffle; the background watcher rotates them even when the window is closed
- Previews play in the side panel (videos and animated previews), and black first frames are
  skipped when making thumbnails
- Every tile shows the wallpaper's size; sort your library by name, size, date added or popularity
  (sign in to Steam once inside the app; Steam downloads the wallpapers, so keep it running)
- New Workshop downloads appear automatically
- A button to copy a wallpaper's name and Workshop ID
- Optional start at login
- A background watcher puts the wallpaper back after the screen locks, sleeps or a display is
  switched, and restarts it if the wallpaper program dies
- Falls back to an active display when the saved one is not connected
- A Settings menu in the top bar (COSMIC):
  - Pause when a fullscreen window is in focus: the wallpaper stops drawing while a fullscreen
    window has the focus, and carries on when it loses it
  - Pause when any window is fullscreen: also when that window is in the background or another
    window has the focus (minimized windows do not count)
  - Pause when another window is in focus: the wallpaper only moves while no window is selected
    (this app's own window does not count)
  - Graphics card: on machines with an Nvidia card and integrated graphics, draw the wallpaper on
    either one
  - Performance: the running wallpaper's frames per second, which graphics card draws it and,
    on Intel graphics, how busy the wallpaper keeps that card (updated every second while the
    menu is open; scene and web wallpapers need the patched engine)
  - Maximum frames per second for scene and web wallpapers (30 unless you change it)

## Requirements

- Python 3 with GTK 4 bindings (`python3-gi`, `gir1.2-gtk-4.0`)
- `gir1.2-webkit-6.0` for subscribing inside the app (optional; without it the Subscribe button opens Steam)
- `ffmpeg` (video thumbnails)
- `mpvpaper` at `~/.local/bin/mpvpaper` (video wallpapers)
- `linux-wallpaperengine` built in `~/.local/src/lwpe/build/output` (scene and web wallpapers, optional)
- A copy of Wallpaper Engine on Steam, for the Workshop content
- `cosmic-randr` to list monitors
- `gcc`, `wayland-scanner` and `libwayland-dev` to build the fullscreen helper (optional; without
  them the wallpaper is not paused for fullscreen windows)

## Install

```sh
./install.sh
```

This copies the app to `~/.local/bin/wallpaper-gui`, installs its icon, adds a
"Live Wallpaper" entry to your app menu, and builds `fullscreen-watch/` into
`~/.local/bin/wallpaper-fullscreen-watch` when the build tools are there.

`wallpaper-fullscreen-watch` reads the window list from the compositor
(`ext_foreign_toplevel_list_v1` and `zcosmic_toplevel_info_v1`) and prints a line such as
`0 1 1 steam` on every change: whether a fullscreen window has the focus, whether any window
is fullscreen, whether any window has the focus, and the focused window's app id. The background watcher then pauses mpv, or sends
`@pause 1` to the patched engine's control pipe. `wallpaper-fullscreen-watch --list` shows what
it sees.

## Engine patch

Web wallpapers and some scenes need fixes that are not in linux-wallpaperengine yet.
`patches/linux-wallpaperengine-fixes.patch` applies to commit `a0ddce5`:

```sh
cd ~/.local/src/lwpe
git apply /path/to/live-wallpaper/patches/linux-wallpaperengine-fixes.patch
git -C src/External/glslang-WallpaperEngine apply /path/to/live-wallpaper/patches/glslang-fixes.patch
cd build && make -j"$(nproc)" linux-wallpaperengine
```

The second patch is for the shader compiler the engine bundles (its `glslang` submodule).

What it changes:

- Web wallpapers start: browser helper processes get an intact copy of the arguments
- Web wallpapers receive their settings through `window.wallpaperPropertyListener`
  (JSON passed in the `LWPE_WEB_PROPERTIES` environment variable)
- Static web pages are repainted after a resize
- A malformed setting no longer stops a wallpaper from loading
- JSON files with trailing commas are accepted
- File lookups inside packages ignore upper and lower case
- `--screenshot-delay` is no longer capped at 5 frames
- Puppet characters (animated cut-out models) now draw and move:
  - their triangles are no longer discarded by materials with back-face culling
  - the skeleton and keyframes are read from the model and applied every frame, following the
    scene's animation layers (looping, mirrored and single animations, additive layers)
  - a mesh that reaches past its layer is moved inside it so it is not cut off
  - animations are located by their header, which copes with the optional curve data that
    follows the keyframes in some models
  - more vertex layouts are read (52, 80 and 84 bytes), so older and newer models animate too
  - objects pinned to a puppet's attachment points (eyes, accessories, particles) sit on the right
    bone and follow it
- Children follow their parents for text and particles too, and are hidden with a hidden parent
- Text is placed and sized like in Wallpaper Engine, with several lines and non-Latin characters
- Properties animated on the editor's timeline (fades, moving objects) play
- Opacity, brightness and colour changes made by scripts and timelines show up while running
- Particle systems start "pre-run" when the wallpaper asks for it, and emitters can follow audio
- Workshop shaders written against HLSL's looser rules compile: mixed vector sizes, numeric
  conversions in function calls, constants computed from uniforms, multi-line macros, redefined
  helper functions, writes to shader inputs
- Settings change on the running wallpaper: the engine reads `name=value` lines from the pipe
  named in `LWPE_CONTROL` (`@web {json}` for web wallpapers, `@reload` to load the scene again).
  Switching an effect on or off reloads the scene in place
- Particle shaders compile again with Wallpaper Engine's December 2026 assets (shader includes
  keep the `#if` they were written inside)
- An opacity effect keeps its own animated value (blinking eyes), and a layer hidden when the
  wallpaper loads can be shown later
- Scripts can call vector methods (`copy`, `add`, ...) on a layer's origin, scale and angles.
  Layers that scripts create while running are not drawn, but no longer stop the script
- `LWPE_HIDDEN=1` keeps the engine's window off the screen (for screenshots)
- `LWPE_NO_PUPPET=1` draws puppet characters as plain images instead (the app's still-image switch)
- `LWPE_DUMP_SHADERS=<folder>` writes every shader that fails to compile into that folder

The app also sets `LD_LIBRARY_PATH` and `LD_PRELOAD` for web wallpapers so the engine's
bundled browser library loads correctly.

## Known limits

- Scene rendering depends on linux-wallpaperengine, and not every scene is right yet. Known gaps:
  3D scenes (they stay black), some script-driven scenes, a few custom shaders, and effects that should be limited
  to part of an image.
- Audio-reactive particles were added but have not been checked against real playback yet.
- Web wallpapers that use video formats the engine's browser cannot play show no video.
- The colour controls and playback speed only work for video wallpapers.
- A video turned by anything other than a quarter turn goes through a software filter, which
  costs processor time on large videos.
- Switching one of a scene's effects on or off reloads that scene (other settings apply at once).
- Layers that a scene's scripts create while running (some audio visualizers) are not drawn.
- Monitor detection only works on COSMIC.
- Pause on fullscreen needs COSMIC's window-list protocol and the background watcher. "Any window
  is fullscreen" also counts a fullscreen window on another workspace.
- On the integrated GPU, heavy scenes may stutter; the frames are still shown through the card the
  screens are plugged into.

## Artwork

The icon and banner artwork were generated locally with ComfyUI.
