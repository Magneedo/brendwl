/* session SEED STEPS|script|xSTEPS: drive a private dwl with a repeatable random session and print,
 * after every step, everything a user or client can see: pixels, status block, sizes, focus,
 * pointer. */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/input-event-codes.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <sys/wait.h>
#include <unistd.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>
#include "xdg-shell-client.h"
#include "presentation-time-client.h"
#include "xdg-activation-v1-client.h"
#include "ext-session-lock-v1-client.h"
#include "xdg-decoration-unstable-v1-client.h"
#include "wlr-layer-shell-unstable-v1-client.h"
#include "wlr-virtual-pointer-unstable-v1-client.h"
#include "virtual-keyboard-unstable-v1-client.h"
#include "pointer-constraints-unstable-v1-client.h"
#include "relative-pointer-unstable-v1-client.h"
#include "idle-inhibit-unstable-v1-client.h"
#include "ext-idle-notify-v1-client.h"
#include "cursor-shape-v1-client.h"
#include "tearing-control-v1-client.h"
#define N 24
static struct wl_display *dpy;
static struct wl_compositor *comp;
static struct wl_subcompositor *subc;
static struct wl_shm *shm;
static struct xdg_wm_base *wm;
static struct wl_seat *seat;
static struct wp_presentation *pres;
static struct xdg_activation_v1 *act;
static struct ext_session_lock_manager_v1 *lockm;
static struct zxdg_decoration_manager_v1 *decom;
static struct zwlr_layer_shell_v1 *ls;
static struct zwlr_virtual_pointer_manager_v1 *vpm;
static struct zwp_virtual_keyboard_manager_v1 *vkm;
static struct zwlr_virtual_pointer_v1 *vp;
static struct zwp_virtual_keyboard_v1 *vk;
static struct wl_data_device_manager *ddm;
static struct wl_data_device *dd;
static struct zwp_pointer_constraints_v1 *pcs;
static struct zwp_relative_pointer_manager_v1 *rpm;
static struct zwp_idle_inhibit_manager_v1 *iim;
static struct ext_idle_notifier_v1 *idn;
static struct wp_cursor_shape_manager_v1 *csm;
static struct wp_tearing_control_manager_v1 *tcm;
static struct wl_pointer *ptr;
static struct wl_output *outs[4];
static int nouts;
static uint32_t LOGO, SHIFT, CTRL, ALT;
static uint32_t rs;
static uint32_t rnd(uint32_t n)
{
	rs = rs * 1103515245u + 12345u;
	return ((rs >> 16) & 0x7fff) % n;
}
static int LW = 2560, LH = 720; /* layout extent the pointer is told */
typedef struct {
	struct wl_surface *s, *sub;
	struct wl_subsurface *ss;
	struct xdg_surface *x, *px;
	struct xdg_toplevel *t;
	struct xdg_popup *p;
	struct wl_surface *ps;
	struct zwlr_layer_surface_v1 *l;
	struct zxdg_toplevel_decoration_v1 *d;
	struct wl_buffer *b, *pb, *sb;
	int kind, w, h, cw, ch, bw, bh, conf, m, stub, closed, id, bnd[2], pg[4], dm;
	char st[64];
} Win;
static Win wins[N];
static int ids;
static Win *kf, *pf;
static double px, py;
static const char *kfk = "-", *pfk = "-";
static void ms_(int m)
{
	usleep(m * 1000);
}
static struct wl_buffer *buf(int w, int h, uint32_t col, uint32_t **map)
{
	int sz = w * h * 4, fd = memfd_create("b", MFD_CLOEXEC);
	uint32_t *p;
	struct wl_shm_pool *pool;
	struct wl_buffer *b;
	if (ftruncate(fd, sz) < 0)
		exit(9);
	p = mmap(NULL, sz, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++)
			p[y * w + x] =
				0xff000000u |
				(((x >> 4) ^ (y >> 4)) & 1 ? col : col ^ 0x3f3f3f) ^
					(x == 0 || y == 0 || x == w - 1 || y == h - 1 ? 0xffffff
										      : 0);
	pool = wl_shm_create_pool(shm, fd, sz);
	b = wl_shm_pool_create_buffer(pool, 0, w, h, w * 4, WL_SHM_FORMAT_XRGB8888);
	wl_shm_pool_destroy(pool);
	close(fd);
	if (map)
		*map = p;
	else
		munmap(p, sz);
	return b;
}
static uint32_t color(int id)
{
	return (0x1d5f97u * (uint32_t)(id + 3)) & 0xffffff;
}
static void paint(Win *w)
{
	int bw = w->w + 2 * w->m, bh = w->h + 2 * w->m;
	struct wl_buffer *o = w->b;
	if (o && w->bw == bw && w->bh == bh) {
		wl_surface_commit(w->s);
		return;
	}
	w->b = buf(bw, bh, color(w->id), NULL);
	w->bw = bw;
	w->bh = bh;
	wl_surface_attach(w->s, w->b, 0, 0);
	wl_surface_damage_buffer(w->s, 0, 0, bw, bh);
	if (w->x && w->m)
		xdg_surface_set_window_geometry(w->x, w->m, w->m, w->w, w->h);
	wl_surface_commit(w->s);
	if (o)
		wl_buffer_destroy(o);
}
static void xsc(void *d, struct xdg_surface *x, uint32_t s)
{
	Win *w = d;
	xdg_surface_ack_configure(x, s);
	w->conf++;
	if (x == w->px) {
		if (!w->pb) {
			w->pb = buf(120, 90, color(w->id) ^ 0xffff, NULL);
			wl_surface_attach(w->ps, w->pb, 0, 0);
		}
		wl_surface_commit(w->ps);
		return;
	}
	if (!w->stub && w->cw > 0 && w->ch > 0) {
		w->w = w->cw;
		w->h = w->ch;
	}
	paint(w);
}
static const struct xdg_surface_listener xsl = {xsc};
static void tc(void *d, struct xdg_toplevel *t, int32_t a, int32_t b, struct wl_array *st)
{
	Win *w = d;
	uint32_t *s;
	w->cw = a;
	w->ch = b;
	w->st[0] = 0;
	wl_array_for_each(s, st) sprintf(w->st + strlen(w->st), "%u,", *s);
}
static void tcl(void *d, struct xdg_toplevel *t)
{
	((Win *)d)->closed = 1;
}
static void tb(void *d, struct xdg_toplevel *t, int32_t a, int32_t b)
{
	Win *w = d;
	w->bnd[0] = a;
	w->bnd[1] = b;
}
static void tca(void *d, struct xdg_toplevel *t, struct wl_array *a) {}
static const struct xdg_toplevel_listener tl = {tc, tcl, tb, tca};
static void pc(void *d, struct xdg_popup *p, int32_t x, int32_t y, int32_t w, int32_t h)
{
	Win *v = d;
	v->pg[0] = x;
	v->pg[1] = y;
	v->pg[2] = w;
	v->pg[3] = h;
}
static void pd(void *d, struct xdg_popup *p)
{
	((Win *)d)->closed = 2;
}
static void prp(void *d, struct xdg_popup *p, uint32_t t) {}
static const struct xdg_popup_listener pul = {pc, pd, prp};
static void dc(void *d, struct zxdg_toplevel_decoration_v1 *x, uint32_t m)
{
	((Win *)d)->dm = m;
}
static const struct zxdg_toplevel_decoration_v1_listener dl = {dc};
static void lc(void *d, struct zwlr_layer_surface_v1 *l, uint32_t s, uint32_t a, uint32_t b)
{
	Win *w = d;
	zwlr_layer_surface_v1_ack_configure(l, s);
	w->conf++;
	w->cw = a;
	w->ch = b;
	if (a)
		w->w = a;
	if (b)
		w->h = b;
	paint(w);
}
static void lcl(void *d, struct zwlr_layer_surface_v1 *l)
{
	((Win *)d)->closed = 1;
}
static const struct zwlr_layer_surface_v1_listener ll = {lc, lcl};
static void dopopup(Win *w, int x, int y)
{
	struct xdg_positioner *p = xdg_wm_base_create_positioner(wm);
	xdg_positioner_set_size(p, 120, 90);
	xdg_positioner_set_anchor_rect(p, x, y, 10, 10);
	xdg_positioner_set_anchor(p, XDG_POSITIONER_ANCHOR_BOTTOM_RIGHT);
	xdg_positioner_set_gravity(p, XDG_POSITIONER_GRAVITY_BOTTOM_RIGHT);
	xdg_positioner_set_constraint_adjustment(p, 63);
	w->ps = wl_compositor_create_surface(comp);
	w->px = xdg_wm_base_get_xdg_surface(wm, w->ps);
	xdg_surface_add_listener(w->px, &xsl, w);
	w->p = xdg_surface_get_popup(w->px, w->x, p);
	xdg_popup_add_listener(w->p, &pul, w);
	if (w->l)
		zwlr_layer_surface_v1_get_popup(w->l, w->p);
	wl_surface_commit(w->ps);
	xdg_positioner_destroy(p);
}
static void nopopup(Win *w)
{
	if (!w->p)
		return;
	xdg_popup_destroy(w->p);
	xdg_surface_destroy(w->px);
	wl_surface_destroy(w->ps);
	if (w->pb)
		wl_buffer_destroy(w->pb);
	w->p = NULL;
	w->px = NULL;
	w->ps = NULL;
	w->pb = NULL;
	memset(w->pg, 0, sizeof w->pg);
}
static void end(Win *w)
{
	nopopup(w);
	if (w->sub) {
		wl_subsurface_destroy(w->ss);
		wl_surface_destroy(w->sub);
		wl_buffer_destroy(w->sb);
	}
	if (w->d)
		zxdg_toplevel_decoration_v1_destroy(w->d);
	if (w->t)
		xdg_toplevel_destroy(w->t);
	if (w->x)
		xdg_surface_destroy(w->x);
	if (w->l)
		zwlr_layer_surface_v1_destroy(w->l);
	wl_surface_destroy(w->s);
	if (w->b)
		wl_buffer_destroy(w->b);
	if (kf == w)
		kf = NULL;
	if (pf == w)
		pf = NULL;
	memset(w, 0, sizeof *w);
}
static Win *slot(void)
{
	for (int i = 0; i < N; i++)
		if (!wins[i].s)
			return &wins[i];
	return NULL;
}
static Win *pick(int kind)
{
	int n = 0, k;
	for (int i = 0; i < N; i++)
		n += wins[i].s && wins[i].kind == kind;
	if (!n)
		return NULL;
	k = rnd(n);
	for (int i = 0; i < N; i++)
		if (wins[i].s && wins[i].kind == kind && !k--)
			return &wins[i];
	return NULL;
}
static Win *top(const char *app, Win *parent, int fl)
{
	Win *w = slot();
	char t[64];
	if (!w)
		return NULL;
	w->id = ids++;
	w->kind = 1;
	w->w = 300 + (w->id * 37) % 200;
	w->h = 200 + (w->id * 53) % 150;
	w->m = fl & 1 ? 12 : 0;
	w->stub = !!(fl & 2);
	w->s = wl_compositor_create_surface(comp);
	w->x = xdg_wm_base_get_xdg_surface(wm, w->s);
	xdg_surface_add_listener(w->x, &xsl, w);
	w->t = xdg_surface_get_toplevel(w->x);
	xdg_toplevel_add_listener(w->t, &tl, w);
	snprintf(t, sizeof t, "win %d%s", w->id, w->id % 5 == 4 ? "\nsecond line" : "");
	xdg_toplevel_set_title(w->t, t);
	xdg_toplevel_set_app_id(w->t, app);
	if (parent)
		xdg_toplevel_set_parent(w->t, parent->t);
	if (fl & 4) {
		xdg_toplevel_set_min_size(w->t, w->w, w->h);
		xdg_toplevel_set_max_size(w->t, w->w, w->h);
	}
	if (fl & 8) {
		w->d = zxdg_decoration_manager_v1_get_toplevel_decoration(decom, w->t);
		zxdg_toplevel_decoration_v1_add_listener(w->d, &dl, w);
		zxdg_toplevel_decoration_v1_set_mode(w->d, 1);
	}
	if (fl & 16) {
		w->sub = wl_compositor_create_surface(comp);
		w->ss = wl_subcompositor_get_subsurface(subc, w->sub, w->s);
		wl_subsurface_set_position(w->ss, w->w - 40, w->h - 40);
		wl_subsurface_set_desync(w->ss);
		w->sb = buf(100, 80, 0x20ff20, NULL);
		wl_surface_attach(w->sub, w->sb, 0, 0);
		wl_surface_commit(w->sub);
	}
	wl_surface_commit(w->s);
	return w;
}
static Win *lay(int layer, int anchor, int excl, int kb, int out)
{
	Win *w = slot();
	if (!w)
		return NULL;
	w->id = ids++;
	w->kind = 2;
	w->w = 200;
	w->h = 40;
	w->s = wl_compositor_create_surface(comp);
	w->l = zwlr_layer_shell_v1_get_layer_surface(ls, w->s, out < nouts ? outs[out] : NULL,
						     layer, "par");
	zwlr_layer_surface_v1_add_listener(w->l, &ll, w);
	zwlr_layer_surface_v1_set_size(w->l, (anchor & 12) == 12 ? 0 : 200,
				       (anchor & 3) == 3 ? 0 : 40);
	zwlr_layer_surface_v1_set_anchor(w->l, anchor);
	zwlr_layer_surface_v1_set_exclusive_zone(w->l, excl);
	zwlr_layer_surface_v1_set_keyboard_interactivity(w->l, kb);
	wl_surface_commit(w->s);
	return w;
}
static Win *of(struct wl_surface *s, const char **k)
{
	for (int i = 0; i < N; i++) {
		if (!wins[i].s)
			continue;
		if (wins[i].s == s) {
			*k = "main";
			return &wins[i];
		}
		if (wins[i].ps == s) {
			*k = "popup";
			return &wins[i];
		}
		if (wins[i].sub == s) {
			*k = "sub";
			return &wins[i];
		}
	}
	*k = s ? "other" : "-";
	return NULL;
}
static uint32_t pser, bser;
static void pe(void *d, struct wl_pointer *p, uint32_t s, struct wl_surface *f, wl_fixed_t x,
	       wl_fixed_t y)
{
	pf = of(f, &pfk);
	px = wl_fixed_to_double(x);
	py = wl_fixed_to_double(y);
	pser = s;
}
static void pl(void *d, struct wl_pointer *p, uint32_t s, struct wl_surface *f)
{
	pf = NULL;
	pfk = "-";
	px = py = 0;
}
static void pm(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y)
{
	px = wl_fixed_to_double(x);
	py = wl_fixed_to_double(y);
}
static int btns;
static void pb(void *d, struct wl_pointer *p, uint32_t s, uint32_t t, uint32_t b, uint32_t st)
{
	btns++;
	bser = s;
}
static double axis;
static void pa(void *d, struct wl_pointer *p, uint32_t t, uint32_t a, wl_fixed_t v)
{
	axis += wl_fixed_to_double(v);
}
static void pfr(void *d, struct wl_pointer *p) {}
static void pas(void *d, struct wl_pointer *p, uint32_t s) {}
static void past(void *d, struct wl_pointer *p, uint32_t t, uint32_t a) {}
static void pad(void *d, struct wl_pointer *p, uint32_t a, int32_t v) {}
static const struct wl_pointer_listener ptl = {.enter = pe,
					       .leave = pl,
					       .motion = pm,
					       .button = pb,
					       .axis = pa,
					       .frame = pfr,
					       .axis_source = pas,
					       .axis_stop = past,
					       .axis_discrete = pad};
static int keysn;
static uint32_t mods;
static void ke(void *d, struct wl_keyboard *k, uint32_t s, struct wl_surface *f, struct wl_array *a)
{
	kf = of(f, &kfk);
}
static void kl(void *d, struct wl_keyboard *k, uint32_t s, struct wl_surface *f)
{
	kf = NULL;
	kfk = "-";
}
static void kk(void *d, struct wl_keyboard *k, uint32_t s, uint32_t t, uint32_t c, uint32_t st)
{
	keysn++;
}
static void kmo(void *d, struct wl_keyboard *k, uint32_t s, uint32_t a, uint32_t b, uint32_t c,
		uint32_t g)
{
	mods = a;
}
static void kmap(void *d, struct wl_keyboard *k, uint32_t f, int32_t fd, uint32_t sz)
{
	close(fd);
}
static void krep(void *d, struct wl_keyboard *k, int32_t r, int32_t dl) {}
static const struct wl_keyboard_listener kbl = {kmap, ke, kl, kk, kmo, krep};
static void ping(void *d, struct xdg_wm_base *b, uint32_t s)
{
	xdg_wm_base_pong(b, s);
}
static const struct xdg_wm_base_listener wml = {ping};
static void glob(void *d, struct wl_registry *r, uint32_t n, const char *i, uint32_t v)
{
#define B(name, var, ver)                 \
	else if (!strcmp(i, #name)) var = \
		wl_registry_bind(r, n, &name##_interface, v < ver ? v : ver)
	if (0) {
	}
	B(wl_compositor, comp, 4);
	B(wl_subcompositor, subc, 1);
	B(wl_shm, shm, 1);
	B(wl_seat, seat, 5);
	B(xdg_wm_base, wm, 6);
	B(wp_presentation, pres, 1);
	B(xdg_activation_v1, act, 1);
	B(ext_session_lock_manager_v1, lockm, 1);
	B(zxdg_decoration_manager_v1, decom, 1);
	B(zwlr_layer_shell_v1, ls, 4);
	B(zwlr_virtual_pointer_manager_v1, vpm, 1);
	B(zwp_virtual_keyboard_manager_v1, vkm, 1);
	B(wl_data_device_manager, ddm, 3);
	B(zwp_pointer_constraints_v1, pcs, 1);
	B(zwp_relative_pointer_manager_v1, rpm, 1);
	B(zwp_idle_inhibit_manager_v1, iim, 1);
	B(ext_idle_notifier_v1, idn, 1);
	B(wp_cursor_shape_manager_v1, csm, 1);
	B(wp_tearing_control_manager_v1, tcm, 1);
	else if (!strcmp(i, "wl_output") && nouts < 4) outs[nouts++] =
		wl_registry_bind(r, n, &wl_output_interface, 1);
}
static void globrm(void *d, struct wl_registry *r, uint32_t n) {}
static const struct wl_registry_listener rl = {glob, globrm};
static uint32_t now(void)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (t.tv_sec * 1000 + t.tv_nsec / 1000000) | 1;
}
static void pump(int msec)
{
	struct pollfd p = {wl_display_get_fd(dpy), POLLIN, 0};
	uint32_t e = now() + msec;
	do {
		wl_display_roundtrip(dpy);
		while (wl_display_prepare_read(dpy) != 0)
			wl_display_dispatch_pending(dpy);
		wl_display_flush(dpy);
		if (poll(&p, 1, 8) > 0)
			wl_display_read_events(dpy);
		else
			wl_display_cancel_read(dpy);
		wl_display_dispatch_pending(dpy);
	} while (now() < e);
	if (wl_display_get_error(dpy)) {
		printf("PROTOCOL ERROR %d\n", wl_display_get_error(dpy));
		exit(5);
	}
}
static void md(uint32_t m)
{
	zwp_virtual_keyboard_v1_modifiers(vk, m, 0, 0, 0);
}
static void key(uint32_t m, uint32_t k)
{
	md(m);
	zwp_virtual_keyboard_v1_key(vk, now(), k, 1);
	zwp_virtual_keyboard_v1_key(vk, now(), k, 0);
	md(0);
}
static double cx, cy;
static void mv(double x, double y)
{
	cx = x;
	cy = y;
	zwlr_virtual_pointer_v1_motion_absolute(vp, now(), x, y, LW, LH);
	zwlr_virtual_pointer_v1_frame(vp);
}
static void bt(uint32_t b, int on)
{
	zwlr_virtual_pointer_v1_button(vp, now(), b, on);
	zwlr_virtual_pointer_v1_frame(vp);
}
static void sh(const char *c0)
{
	static char c[1024];
	const char *op = getenv("OUTP");
	char *w = c;
	for (const char *r = c0; *r && w < c + 1000;)
		if (op && !strncmp(r, "HEADLESS-", 9)) {
			w = stpcpy(w, op);
			r += 9;
		} else
			*w++ = *r++;
	*w = 0;
	fflush(stdout);
	wl_display_flush(dpy);
	pid_t p = fork();
	if (!p) {
		execl("/bin/sh", "sh", "-c", c, NULL);
		_exit(9);
	}
	while (waitpid(p, NULL, WNOHANG) == 0)
		pump(8);
}
static void status(void)
{
	static char b[1 << 22];
	int fd = open(getenv("STATUS"), O_RDONLY);
	ssize_t n = pread(fd, b, sizeof b - 1, 0);
	char *e, *p;
	close(fd);
	if (n <= 0)
		return;
	b[n] = 0;
	if (b[n - 1] != '\n')
		printf("status: INCOMPLETE\n");
	b[n - 1] = 0;
	e = memrchr(b, '\n', n);
	for (p = e; p && p > b; p = memrchr(b, '\n', p - b))
		if (p != e && !strncmp(p + 1, "visible", 7)) {
			p = strchr(p + 1, '\n');
			break;
		}
	printf("%s\n", p && p > b ? p + 1 : b);
}
static void xprint(void);
static int stepn, asleep, alloff, hard;
static const char *shotdir;
static void check(const char *what)
{
	char c[512];
	for (int i = 0; i < N; i++)
		if (wins[i].s && wins[i].b)
			wl_surface_commit(wins[i].s);
	pump(70);
	for (int i = 0; i < N; i++)
		if (wins[i].closed == 1)
			end(&wins[i]);
		else if (wins[i].closed == 2) {
			nopopup(&wins[i]);
			wins[i].closed = 0;
		}
	pump(40);
	printf("== %d %s\n", stepn, what);
	for (int i = 0; i < N; i++) {
		Win *w = &wins[i];
		if (w->s)
			printf("w%d k%d %dx%d [%s] b%dx%d d%d pop %d,%d %dx%d\n", w->id, w->kind,
			       w->cw, w->ch, w->st, w->bnd[0], w->bnd[1], w->dm, w->pg[0], w->pg[1],
			       w->pg[2], w->pg[3]);
	}
	printf("kbd %s %d ptr %s %d %.1f,%.1f btn %d axis %.1f keys %d mods %x\n", kfk,
	       kf ? kf->id : -1, pfk, pf ? pf->id : -1, px, py, btns, axis, keysn, mods);
	xprint();
	status();
	if (getenv("KMS"))
		sh("sh $TESTS/vm-crc.sh");
	if (alloff) {
		stepn++;
		return;
	}
	snprintf(c, sizeof c,
		 "timeout 5 grim %s %s -t png -l 1 %s/%04d.png 2>&1 && md5sum <%s/%04d.png || echo "
		 "'SCREENSHOT FAILED'",
		 stepn & 1 ? "-c" : "", asleep ? "-o HEADLESS-1" : "", shotdir, stepn, shotdir,
		 stepn);
	sh(c);
	stepn++;
}
static void drag(uint32_t b, int steps, int release)
{
	md(LOGO);
	bt(b, 1);
	md(0);
	pump(5);
	for (int i = 0; i < steps; i++) {
		mv(cx + (double)rnd(120) - 60, cy + (double)rnd(90) - 45);
		wl_display_flush(dpy);
		ms_(rnd(12));
	}
	if (release) {
		bt(b, 0);
	}
}
#include "x11.h"
#include "steps.h"
static void setup(void)
{
	struct xkb_context *xc;
	struct xkb_keymap *km;
	char *str;
	int fd;
	size_t n;
	struct wl_registry *r;
	if (!(dpy = wl_display_connect(NULL)))
		exit(2);
	r = wl_display_get_registry(dpy);
	wl_registry_add_listener(r, &rl, NULL);
	wl_display_roundtrip(dpy);
	xdg_wm_base_add_listener(wm, &wml, NULL);
	vp = zwlr_virtual_pointer_manager_v1_create_virtual_pointer(vpm, seat);
	vk = zwp_virtual_keyboard_manager_v1_create_virtual_keyboard(vkm, seat);
	xc = xkb_context_new(0);
	km = xkb_keymap_new_from_names(xc, NULL, 0);
	str = xkb_keymap_get_as_string(km, XKB_KEYMAP_FORMAT_TEXT_V1);
	n = strlen(str) + 1;
	fd = memfd_create("km", 0);
	if (write(fd, str, n) != (ssize_t)n)
		exit(3);
	zwp_virtual_keyboard_v1_keymap(vk, WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1, fd, n);
	LOGO = 1u << xkb_keymap_mod_get_index(km, XKB_MOD_NAME_LOGO);
	SHIFT = 1u << xkb_keymap_mod_get_index(km, XKB_MOD_NAME_SHIFT);
	CTRL = 1u << xkb_keymap_mod_get_index(km, XKB_MOD_NAME_CTRL);
	ALT = 1u << xkb_keymap_mod_get_index(km, XKB_MOD_NAME_ALT);
	wl_display_roundtrip(dpy);
	wl_pointer_add_listener(ptr = wl_seat_get_pointer(seat), &ptl, NULL);
	wl_keyboard_add_listener(wl_seat_get_keyboard(seat), &kbl, NULL);
	if (ddm)
		dd = wl_data_device_manager_get_data_device(ddm, seat);
	wl_display_roundtrip(dpy);
}
int main(int argc, char **argv)
{
	rs = atoi(argv[1]) * 7919u + 17;
	hard = !!getenv("HARD");
	shotdir = getenv("SHOTS");
	setup();
	mv(100, 100);
	check("start");
	if (!strcmp(argv[2], "script"))
		script();
	else if (argv[2][0] == 'x') {
		xopen();
		for (int i = atoi(argv[2] + 1); i > 0; i--)
			xstep();
	} else
		for (int i = atoi(argv[2]); i > 0; i--)
			step();
	printf("done\n");
	fflush(stdout);
	return 0;
}
