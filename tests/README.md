# Tests

These compare the dwl built in this folder with the installed one: both get the
same keys, clicks, windows and screen changes, and must show the same pixels,
status, sizes and focus after every step.

```sh
tests/run.sh          # two minutes
tests/run.sh kms      # the same on two virtual displays, in a VM
```

Every session is private, without a real screen or input, so it is safe to run
from the desktop. `run.sh` prints `PASS` or `FAIL` for each check and keeps logs
and screenshots in `tests/out/`. The first lines of `run.sh` explain the parts
and options.

A change that is meant to look or behave differently fails `parity` at the
steps it touches: read those, the rest must pass. The keys are the ones in
`config.h`.

You need Python with Pillow, grim, wlr-randr, wlopm, wl-clipboard, Xwayland and
the xcb-ewmh and xcb-xfixes libraries. `kms` also needs `/dev/kvm`, QEMU,
virtiofsd, cpio, a static busybox, seatd, and a kernel with vkms.

## Moving to a new wlroots

Do it while the old wlroots is still installed, so that the installed dwl runs
for the comparison. These places rely on how wlroots 0.20 works inside, beyond
what its headers promise. Read them against the new source, even if it
compiles:

- `rendermon()` in `dwl.c` shows `m->front` again when only the cursor moved.
  It clears `needs_frame` itself to learn whether the scene needs drawing, and
  marks an empty damage. After a commit it keeps the buffer, unless
  `buffer_dst_box` says that it is a client's own, cropped or scaled. Look at
  `wlr_scene_output_needs_frame()`, `wlr_output_update_needs_frame()` and the
  end of a commit.
- `scene_node_changed()` in `client.h`: `resize()` and
  `client_set_border_color()` write scene node fields directly, then move the
  node once so that the scene updates. Look at `wlr_scene_node_set_position()`
  and the rect setters.
- `glsetup()` in `dwl.c` leaves the renderer's EGL context bound and releases
  the shader compiler. Look for shaders that are built later than at start.
- `client.h` skips a size or state that a window was already told, by reading
  `toplevel->scheduled`.

After installing, check on the real screen: video, a fullscreen game, moving the
cursor over still windows, unplugging a monitor, and locking.
