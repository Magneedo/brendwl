# brendwl

bren's build of [dwl](https://codeberg.org/dwl/dwl), the dwm-like Wayland
compositor. It is dwl 0.9 (wlroots 0.20) with a few patches and a personal
`config.h`.

## What it changes

- **Window swallowing.** A program started from a terminal takes the
  terminal's place until it exits. On by default; `Mod+a` swallows or restores
  the focused window by hand and `Mod+Shift+a` turns automatic swallowing on or
  off. Rules mark terminals (`isterm`) and windows that never swallow
  (`noswallow`).
- **Centered floating size in rules.** A rule can give a floating window a
  width and height in percent of the monitor, and dwl centers it.
- **Status line for the bar.** Swallowed windows don't mark a tag as occupied,
  and each status update also lists the app IDs visible on the selected
  monitor. dwl writes one update when a change is finished, and none when it
  would repeat the last one.
- **IPC.** A bar can take the status over the `dwl-ipc-unstable-v2` protocol, as
  events for what changed, and switch tags with it.
- **Less work.** When only the cursor moved, the screen shows the last image
  again instead of drawing a new one. A dragged window moves or resizes once
  per frame, and windows are told a new size or state once.
- **Virtual input.** The seat keeps its keyboard when a virtual keyboard goes
  away, and the pointer target is looked up again after the cursor moves, so
  remote and scripted input keeps working.
- **VRR and tearing control.** Monitor rules can enable adaptive sync on panels
  that support it (on for `eDP-1`), and fullscreen clients requesting
  `wp_tearing_control_v1` async flips tear when the display backend allows it.
- **Ten tags**, a 3 px border and stock dwl colors (`#222222`, `#444444`,
  `#005577`).
- XWayland is on.

## Build and install

You need wlroots 0.20 with its GLES2 renderer, EGL and GLESv2 (libglvnd),
wayland, wayland-protocols, libinput, xkbcommon, pkg-config, and libxcb with
xcb-icccm for XWayland.

```sh
make
doas make install
```

`config.h` is bren's own: the key bindings start programs from
[dotfiles](https://github.com/Magneedo/dotfiles) and two of them use paths
under `/home/bren`. For your own setup, start from `config.def.h`: delete
`config.h`, run `make`, and edit the copy it creates. `config.mk` makes a small
stripped build with `-march=native`, so build on the machine that runs it. It
keeps the hardening flags Arch's packages get (fortified libc calls, stack
clash and control-flow protection, full RELRO).

## Use

```sh
dwl -s your-startup-script
```

dwl runs the script and writes its status to the script's standard input,
which is where a bar such as [brendwlb](https://github.com/Magneedo/brendwlb)
reads it, unless it uses the IPC protocol (`dwlb -ipc`). `man ./dwl.1`
describes the options; its key table is upstream's, and the keys this build
uses are in `config.h` (`config.def.h` for the defaults).

## Test

`tests/run.sh` compares a new build with the installed one and tries to crash
it, without touching your desktop. [tests/README.md](tests/README.md) explains
it and lists what to check when moving to a new wlroots.

## Related

- [brendwlb](https://github.com/Magneedo/brendwlb): the bar.
- [dotfiles](https://github.com/Magneedo/dotfiles): the session scripts and
  the programs the keys start.
- [brenOS](https://github.com/Magneedo/brenOS): installs all of it on a fresh
  Artix system.

## License

GPL-3.0, like dwl: see [LICENSE](LICENSE). Parts come from dwm
([LICENSE.dwm](LICENSE.dwm)), TinyWL ([LICENSE.tinywl](LICENSE.tinywl)) and
sway ([LICENSE.sway](LICENSE.sway)).
