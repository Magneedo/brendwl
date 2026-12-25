/* status: updates bigger than one whole pipe write, for status.py */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wayland-client.h>
#include "xdg-shell-client.h"
static struct wl_compositor *comp;
static struct wl_shm *shm;
static struct xdg_wm_base *wm;
static struct wl_surface *s;
static void g(void *d, struct wl_registry *r, uint32_t n, const char *i, uint32_t v)
{
	if (!strcmp(i, "wl_compositor"))
		comp = wl_registry_bind(r, n, &wl_compositor_interface, 4);
	if (!strcmp(i, "wl_shm"))
		shm = wl_registry_bind(r, n, &wl_shm_interface, 1);
	if (!strcmp(i, "xdg_wm_base"))
		wm = wl_registry_bind(r, n, &xdg_wm_base_interface, 1);
}
static void gr(void *d, struct wl_registry *r, uint32_t n) {}
static const struct wl_registry_listener rl = {g, gr};
static void ping(void *d, struct xdg_wm_base *w, uint32_t n)
{
	xdg_wm_base_pong(w, n);
}
static const struct xdg_wm_base_listener wl = {ping};
static void conf(void *d, struct xdg_surface *x, uint32_t n)
{
	xdg_surface_ack_configure(x, n);
}
static const struct xdg_surface_listener xl = {conf};
static void tc(void *d, struct xdg_toplevel *t, int32_t w, int32_t h, struct wl_array *a) {}
static void tx(void *d, struct xdg_toplevel *t) {}
static const struct xdg_toplevel_listener tl = {tc, tx};
int main(void)
{
	struct wl_display *d = wl_display_connect(NULL);
	struct wl_registry *r = wl_display_get_registry(d);
	char t[3600];
	int i, fd;
	FILE *f = tmpfile();
	wl_registry_add_listener(r, &rl, NULL);
	wl_display_roundtrip(d);
	xdg_wm_base_add_listener(wm, &wl, NULL);
	s = wl_compositor_create_surface(comp);
	struct xdg_surface *x = xdg_wm_base_get_xdg_surface(wm, s);
	struct xdg_toplevel *top = xdg_surface_get_toplevel(x);
	xdg_surface_add_listener(x, &xl, NULL);
	xdg_toplevel_add_listener(top, &tl, NULL);
	wl_surface_commit(s);
	wl_display_roundtrip(d);
	wl_display_roundtrip(d);
	fd = fileno(f);
	if (ftruncate(fd, 64 * 64 * 4))
		return 1;
	wl_surface_attach(s,
			  wl_shm_pool_create_buffer(wl_shm_create_pool(shm, fd, 64 * 64 * 4), 0, 64,
						    64, 256, 0),
			  0, 0);
	wl_surface_damage(s, 0, 0, 64, 64);
	wl_surface_commit(s);
	wl_display_roundtrip(d);
	memset(t, 'a', sizeof t);
	t[3500] = 0;
	xdg_toplevel_set_app_id(top, t);
	for (i = 0; i < 40; i++) {
		sprintf(t, "T%03d", i);
		t[4] = 'x';
		t[1000 + i * 37] = 0;
		xdg_toplevel_set_title(top, t);
		wl_display_roundtrip(d);
		usleep(20000);
		memset(t, 'x', 3500);
	}
	xdg_toplevel_set_title(top, "FINAL");
	wl_display_roundtrip(d);
	usleep(300000);
	puts("sent");
	fflush(stdout);
	sleep(2);
	return 0;
}
