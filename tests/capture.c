/* capt: window and screen capture sessions, held over resizes, hiding, unmapping, closing; X11
 * windows too. */
#define main session_main
#include "session.c"
#undef main
#include "ext-foreign-toplevel-list-v1-client.h"
#include "ext-image-capture-source-v1-client.h"
#include "ext-image-copy-capture-v1-client.h"
static struct ext_foreign_toplevel_list_v1 *fl;
static struct ext_foreign_toplevel_image_capture_source_manager_v1 *tsm;
static struct ext_output_image_capture_source_manager_v1 *osm;
static struct ext_image_copy_capture_manager_v1 *cm;
typedef struct {
	struct ext_foreign_toplevel_handle_v1 *h;
	char title[64], app[64];
	int closed, n;
} Top;
static Top tops[64];
static int ntops;
static void hc(void *d, struct ext_foreign_toplevel_handle_v1 *h)
{
	Top *t = d;
	t->closed = 1;
	printf("  list: closed %d\n", t->n);
}
static void hd(void *d, struct ext_foreign_toplevel_handle_v1 *h)
{
	Top *t = d;
	printf("  list: %d '%s' '%s'\n", t->n, t->title, t->app);
}
static void ht(void *d, struct ext_foreign_toplevel_handle_v1 *h, const char *s)
{
	snprintf(((Top *)d)->title, 64, "%s", s);
}
static void ha(void *d, struct ext_foreign_toplevel_handle_v1 *h, const char *s)
{
	snprintf(((Top *)d)->app, 64, "%s", s);
}
static void hi(void *d, struct ext_foreign_toplevel_handle_v1 *h, const char *s) {}
static const struct ext_foreign_toplevel_handle_v1_listener hl = {hc, hd, ht, ha, hi};
static void lt(void *d, struct ext_foreign_toplevel_list_v1 *l,
	       struct ext_foreign_toplevel_handle_v1 *h)
{
	Top *t = &tops[ntops];
	t->h = h;
	t->n = ntops++;
	ext_foreign_toplevel_handle_v1_add_listener(h, &hl, t);
}
static void lf(void *d, struct ext_foreign_toplevel_list_v1 *l) {}
static const struct ext_foreign_toplevel_list_v1_listener fll = {lt, lf};
typedef struct {
	const char *name;
	struct ext_image_copy_capture_session_v1 *s;
	struct ext_image_copy_capture_frame_v1 *f;
	struct ext_image_capture_source_v1 *src;
	int w, h, bw, bh, stop, ready, fail, reason, dmg, tr;
	struct wl_buffer *b;
	uint32_t *p;
} Cap;
static void sbs(void *d, struct ext_image_copy_capture_session_v1 *s, uint32_t w, uint32_t h)
{
	Cap *c = d;
	c->w = w;
	c->h = h;
}
static void ssf(void *d, struct ext_image_copy_capture_session_v1 *s, uint32_t f) {}
static void sdd(void *d, struct ext_image_copy_capture_session_v1 *s, struct wl_array *a) {}
static void sdf(void *d, struct ext_image_copy_capture_session_v1 *s, uint32_t f,
		struct wl_array *a)
{
}
static void sdo(void *d, struct ext_image_copy_capture_session_v1 *s)
{
	Cap *c = d;
	printf("  %s: size %dx%d\n", c->name, c->w, c->h);
}
static void sst(void *d, struct ext_image_copy_capture_session_v1 *s)
{
	Cap *c = d;
	c->stop = 1;
	printf("  %s: stopped\n", c->name);
}
static const struct ext_image_copy_capture_session_v1_listener sel = {sbs, ssf, sdd, sdf, sdo, sst};
static void ft(void *d, struct ext_image_copy_capture_frame_v1 *f, uint32_t t)
{
	((Cap *)d)->tr = t;
}
static void fd_(void *d, struct ext_image_copy_capture_frame_v1 *f, int32_t x, int32_t y, int32_t w,
		int32_t h)
{
	((Cap *)d)->dmg++;
}
static void fp(void *d, struct ext_image_copy_capture_frame_v1 *f, uint32_t a, uint32_t b,
	       uint32_t c)
{
}
static void fr(void *d, struct ext_image_copy_capture_frame_v1 *f)
{
	((Cap *)d)->ready = 1;
}
static void ff(void *d, struct ext_image_copy_capture_frame_v1 *f, uint32_t r)
{
	Cap *c = d;
	c->fail = 1;
	c->reason = r;
}
static const struct ext_image_copy_capture_frame_v1_listener fel = {ft, fd_, fp, fr, ff};
static void cstart(Cap *c, const char *n, struct ext_image_capture_source_v1 *src, int opt)
{
	memset(c, 0, sizeof *c);
	c->name = n;
	c->src = src;
	c->s = ext_image_copy_capture_manager_v1_create_session(cm, src, opt);
	ext_image_copy_capture_session_v1_add_listener(c->s, &sel, c);
	pump(40);
}
static void ask(Cap *c, int full)
{
	if (c->f) {
		printf("  %s: still waiting\n", c->name);
		return;
	}
	if (c->stop || !c->w) {
		printf("  %s: no size or stopped\n", c->name);
		return;
	}
	if (c->bw != c->w || c->bh != c->h) {
		if (c->b)
			wl_buffer_destroy(c->b);
		c->b = buf(c->w, c->h, 0, &c->p);
		c->bw = c->w;
		c->bh = c->h;
		full = 1;
	}
	c->ready = c->fail = c->dmg = 0;
	c->f = ext_image_copy_capture_session_v1_create_frame(c->s);
	ext_image_copy_capture_frame_v1_add_listener(c->f, &fel, c);
	ext_image_copy_capture_frame_v1_attach_buffer(c->f, c->b);
	if (full)
		ext_image_copy_capture_frame_v1_damage_buffer(c->f, 0, 0, c->bw, c->bh);
	ext_image_copy_capture_frame_v1_capture(c->f);
}
static void take(Cap *c)
{
	uint32_t e = now() + 250;
	uint64_t h = 1469598103934665603u;
	while (c->f && !c->ready && !c->fail && now() < e)
		pump(1);
	if (!c->f)
		return;
	if (!c->ready && !c->fail) {
		printf("  %s: no frame\n", c->name);
		return;
	}
	if (c->ready)
		for (int i = 0; i < c->bw * c->bh; i++)
			h = (h ^ (c->p[i] & 0xffffff)) * 1099511628211u;
	if (c->fail)
		printf("  %s: failed %d\n", c->name, c->reason);
	else
		printf("  %s: frame %dx%d %016lx damage %d\n", c->name, c->bw, c->bh, h, !!c->dmg);
	ext_image_copy_capture_frame_v1_destroy(c->f);
	c->f = NULL;
}
static void cend(Cap *c)
{
	if (c->f)
		ext_image_copy_capture_frame_v1_destroy(c->f);
	if (c->s)
		ext_image_copy_capture_session_v1_destroy(c->s);
	if (c->src)
		ext_image_capture_source_v1_destroy(c->src);
	if (c->b)
		wl_buffer_destroy(c->b);
	memset(c, 0, sizeof *c);
}
static void fr1(Cap *c, int full)
{
	ask(c, full);
	take(c);
}
static void say(const char *s)
{
	check(s);
}
static void tg(void *d, struct wl_registry *r, uint32_t n, const char *i, uint32_t v)
{
	if (!strcmp(i, "ext_foreign_toplevel_list_v1"))
		fl = wl_registry_bind(r, n, &ext_foreign_toplevel_list_v1_interface, 1);
	else if (!strcmp(i, "ext_foreign_toplevel_image_capture_source_manager_v1"))
		tsm = wl_registry_bind(
			r, n, &ext_foreign_toplevel_image_capture_source_manager_v1_interface, 1);
	else if (!strcmp(i, "ext_output_image_capture_source_manager_v1"))
		osm = wl_registry_bind(r, n, &ext_output_image_capture_source_manager_v1_interface,
				       1);
	else if (!strcmp(i, "ext_image_copy_capture_manager_v1"))
		cm = wl_registry_bind(r, n, &ext_image_copy_capture_manager_v1_interface, 1);
}
static const struct wl_registry_listener trl = {tg, globrm};
static void repaint_(Win *w, uint32_t col)
{
	struct wl_buffer *o = w->b;
	w->b = buf(w->bw, w->bh, col, NULL);
	wl_surface_attach(w->s, w->b, 0, 0);
	wl_surface_damage_buffer(w->s, 0, 0, w->bw, w->bh);
	wl_surface_commit(w->s);
	wl_buffer_destroy(o);
	pump(20);
}
#define SRC(i) ext_foreign_toplevel_image_capture_source_manager_v1_create_source(tsm, tops[i].h)
int main(int argc, char **argv)
{
	Win *a, *b;
	XW *x;
	Cap A, A2, B, X, O, Z;
	uint32_t v;
	shotdir = getenv("SHOTS");
	setup();
	wl_registry_add_listener(wl_display_get_registry(dpy), &trl, NULL);
	wl_display_roundtrip(dpy);
	ext_foreign_toplevel_list_v1_add_listener(fl, &fll, NULL);
	key(LOGO, KEY_COMMA);
	mv(300, 300);
	xopen();
	a = top("plain", NULL, 0);
	pump(60);
	b = top("plain2", NULL, 17);
	pump(60);
	x = xtop(0, NULL);
	pump(100);
	mv(1000, 100);
	check("three windows");
	cstart(&A, "a", SRC(0), 0);
	fr1(&A, 1);
	fr1(&A, 0);
	repaint_(a, 0x884422);
	take(&A);
	cstart(&B, "b", SRC(1), 0);
	fr1(&B, 1);
	cstart(&X, "x", SRC(2), 0);
	fr1(&X, 1);
	cstart(&A2, "a2", SRC(0), 1);
	fr1(&A2, 1);
	say("captured each");
	v = 0xff2288cc;
	xcb_change_window_attributes(xc_, x->w, XCB_CW_BACK_PIXEL, &v);
	xcb_clear_area(xc_, 1, x->w, 0, 0, 0, 0);
	xcb_flush(xc_);
	pump(60);
	fr1(&X, 1);
	key(LOGO, KEY_2);
	say("all hidden");
	repaint_(a, 0x118833);
	repaint_(b, 0x331188);
	fr1(&A, 1);
	fr1(&B, 1);
	fr1(&X, 1);
	key(LOGO, KEY_1);
	say("shown again");
	fr1(&A, 1);
	fr1(&B, 1);
	dopopup(b, 50, 50);
	pump(80);
	say("popup in captured window");
	fr1(&B, 1);
	nopopup(b);
	pump(60);
	fr1(&B, 1);
	say("popup gone");
	key(LOGO, KEY_L);
	pump(60);
	say("resized");
	fr1(&A, 1);
	fr1(&B, 1);
	fr1(&X, 1);
	key(LOGO, KEY_F);
	pump(60);
	say("fullscreen");
	fr1(&A, 1);
	fr1(&B, 1);
	fr1(&X, 1);
	key(LOGO, KEY_F);
	pump(60);
	say("not fullscreen");
	fr1(&X, 1);
	xdg_toplevel_set_title(a->t, "captured title");
	pump(40);
	say("title");
	cend(&A);
	key(LOGO, KEY_2);
	say("hidden, a has one session left");
	cend(&A2);
	key(LOGO, KEY_1);
	key(LOGO, KEY_2);
	say("hidden, a not captured");
	fr1(&B, 1);
	cstart(&A, "a", SRC(0), 0);
	say("hidden, a captured again");
	fr1(&A, 1);
	key(LOGO, KEY_1);
	pump(40);
	say("shown");
	/* screen capture sessions, with cursor */
	cstart(&O, "screen", ext_output_image_capture_source_manager_v1_create_source(osm, outs[0]),
	       0);
	fr1(&O, 1);
	fr1(&O, 1);
	repaint_(a, 0x994400);
	fr1(&O, 1);
	ask(&O, 0);
	mv(1010, 110);
	pump(30);
	take(&O);
	say("screen captured");
	fr1(&O, 1);
	cstart(&Z, "screen+cursor",
	       ext_output_image_capture_source_manager_v1_create_source(osm, outs[0]), 1);
	fr1(&Z, 1);
	ask(&Z, 0);
	mv(700, 300);
	pump(30);
	take(&Z);
	say("screen captured with cursor");
	sh("wlr-randr --output HEADLESS-1 --custom-mode 1000x700");
	pump(50);
	fr1(&Z, 1);
	fr1(&O, 1);
	say("mode changed");
	sh("wlr-randr --output HEADLESS-1 --custom-mode 1280x720");
	pump(50);
	cend(&Z);
	/* unmap, remap, close while captured */
	wl_surface_attach(a->s, NULL, 0, 0);
	wl_surface_commit(a->s);
	a->b = NULL;
	a->bw = 0;
	pump(60);
	fr1(&A, 1);
	say("a unmapped while captured");
	wl_surface_commit(a->s);
	pump(60);
	say("a mapped again");
	fr1(&A, 1);
	{
		Cap N_;
		cstart(&N_, "a new", SRC(ntops - 1), 0);
		fr1(&N_, 1);
		cend(&N_);
	}
	{
		Cap G;
		cstart(&G, "dead handle", SRC(0), 0);
		fr1(&G, 1);
		cend(&G);
	}
	ask(&B, 0);
	end(b);
	pump(60);
	take(&B);
	say("b closed while captured");
	xcb_unmap_window(xc_, x->w);
	xcb_flush(xc_);
	pump(80);
	fr1(&X, 1);
	say("x unmapped while captured");
	xcb_map_window(xc_, x->w);
	xcb_flush(xc_);
	pump(80);
	say("x mapped again");
	{
		Cap N_;
		cstart(&N_, "x new", SRC(ntops - 1), 0);
		fr1(&N_, 1);
		xend(x);
		pump(80);
		fr1(&N_, 1);
		say("x closed while captured");
		cend(&N_);
	}
	ask(&O, 0);
	sh("wlr-randr --output HEADLESS-1 --off");
	pump(80);
	take(&O);
	say("captured screen off");
	sh("wlr-randr --output HEADLESS-1 --on");
	pump(80);
	fr1(&O, 1);
	say("captured screen on");
	cend(&A);
	cend(&B);
	cend(&X);
	cend(&O);
	say("sessions ended");
	printf("done\n");
	fflush(stdout);
	return 0;
}
