# Builds the test programs into out/. run.sh calls this.
.POSIX:
.SUFFIXES:

PKG_CONFIG = pkg-config
CC = cc
CFLAGS = -O1
WAYLAND_SCANNER = `$(PKG_CONFIG) --variable=wayland_scanner wayland-scanner`
WP = `$(PKG_CONFIG) --variable=pkgdatadir wayland-protocols`
PKGS = wayland-client xkbcommon xcb xcb-icccm xcb-ewmh xcb-xfixes
# the wlroots version dwl itself is built with
WLR = $$(sed -n 's/^WLR_LIBS = .*\(wlroots-[0-9.]*\).*/\1/p' ../config.mk)

CLIENTS = out/session out/ime out/clipboard out/capture out/abuse out/status

all: $(CLIENTS) out/refuse.so

out/protocols.a: protocols/input-method-unstable-v2.xml protocols/virtual-keyboard-unstable-v1.xml \
	protocols/wlr-virtual-pointer-unstable-v1.xml ../protocols/wlr-layer-shell-unstable-v1.xml
	mkdir -p out
	for x in $(WP)/stable/xdg-shell/xdg-shell.xml \
		$(WP)/stable/presentation-time/presentation-time.xml \
		$(WP)/stable/tablet/tablet-v2.xml \
		$(WP)/staging/xdg-activation/xdg-activation-v1.xml \
		$(WP)/staging/ext-session-lock/ext-session-lock-v1.xml \
		$(WP)/staging/ext-idle-notify/ext-idle-notify-v1.xml \
		$(WP)/staging/cursor-shape/cursor-shape-v1.xml \
		$(WP)/staging/tearing-control/tearing-control-v1.xml \
		$(WP)/staging/ext-foreign-toplevel-list/ext-foreign-toplevel-list-v1.xml \
		$(WP)/staging/ext-image-capture-source/ext-image-capture-source-v1.xml \
		$(WP)/staging/ext-image-copy-capture/ext-image-copy-capture-v1.xml \
		$(WP)/unstable/xdg-decoration/xdg-decoration-unstable-v1.xml \
		$(WP)/unstable/pointer-constraints/pointer-constraints-unstable-v1.xml \
		$(WP)/unstable/relative-pointer/relative-pointer-unstable-v1.xml \
		$(WP)/unstable/idle-inhibit/idle-inhibit-unstable-v1.xml \
		$(WP)/unstable/text-input/text-input-unstable-v3.xml \
		../protocols/wlr-layer-shell-unstable-v1.xml protocols/*.xml; do \
		n=out/$$(basename $$x .xml); \
		$(WAYLAND_SCANNER) client-header $$x $$n-client.h && \
		$(WAYLAND_SCANNER) private-code $$x $$n.c && \
		$(CC) $(CFLAGS) -c -o $$n.o $$n.c || exit 1; done
	ar rcs $@ out/*.o

$(CLIENTS): out/protocols.a session.c steps.h x11.h ime.c clipboard.c capture.c abuse.c status.c
	$(CC) $(CFLAGS) -Iout -o $@ $(@F).c out/protocols.a `$(PKG_CONFIG) --cflags --libs $(PKGS)`

out/refuse.so: refuse.c ../config.mk
	mkdir -p out
	$(CC) $(CFLAGS) -shared -fPIC -o $@ refuse.c `$(PKG_CONFIG) --cflags --libs $(WLR) pixman-1`

clean:
	rm -rf out
