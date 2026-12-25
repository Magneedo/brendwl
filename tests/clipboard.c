/* clipt: clipboard and primary selection between X11, Wayland and data-control clients, and drag
 * and drop to X11. */
#define main session_main
#include "session.c"
#undef main
#include <xcb/xfixes.h>
static xcb_connection_t *k;
static xcb_window_t kw;
static xcb_atom_t CB, PR = XCB_ATOM_PRIMARY, U8, TG, PROP;
static int fixn;
static int lastown;
static char own[2][64];
static xcb_atom_t at(const char *n)
{
	xcb_intern_atom_reply_t *r =
		xcb_intern_atom_reply(k, xcb_intern_atom(k, 0, strlen(n), n), NULL);
	xcb_atom_t a = r->atom;
	free(r);
	return a;
}
static char got[256];
static int answered;
static void kev(void)
{
	xcb_generic_event_t *e;
	xcb_flush(k);
	while ((e = xcb_poll_for_event(k))) {
		int t = e->response_type & 127;
		if (t == XCB_SELECTION_REQUEST) {
			xcb_selection_request_event_t *q = (void *)e;
			xcb_selection_notify_event_t n = {.response_type = XCB_SELECTION_NOTIFY,
							  .time = q->time,
							  .requestor = q->requestor,
							  .selection = q->selection,
							  .target = q->target,
							  .property = q->property};
			const char *s = own[q->selection == PR];
			if (q->target == TG) {
				xcb_atom_t a[2] = {TG, U8};
				xcb_change_property(k, XCB_PROP_MODE_REPLACE, q->requestor,
						    q->property, XCB_ATOM_ATOM, 32, 2, a);
			} else if (q->target == U8)
				xcb_change_property(k, XCB_PROP_MODE_REPLACE, q->requestor,
						    q->property, U8, 8, strlen(s), s);
			else
				n.property = 0;
			xcb_send_event(k, 0, q->requestor, 0, (char *)&n);
			xcb_flush(k);
		} else if (t == XCB_SELECTION_NOTIFY) {
			xcb_selection_notify_event_t *n = (void *)e;
			answered = 1;
			if (!n->property)
				snprintf(got, sizeof got, "refused");
			else {
				xcb_get_property_reply_t *r = xcb_get_property_reply(
					k, xcb_get_property(k, 1, kw, PROP, XCB_ATOM_ANY, 0, 60),
					NULL);
				snprintf(got, sizeof got, "'%.*s'",
					 r ? xcb_get_property_value_length(r) : 0,
					 r ? (char *)xcb_get_property_value(r) : "");
				free(r);
			}
		} else if (t == XCB_SELECTION_CLEAR)
			lastown = 0;
		else if (t > 80)
			fixn++;
		free(e);
	}
}
static void both(int ms)
{
	uint32_t e = now() + ms;
	do {
		pump(4);
		kev();
	} while (now() < e);
}
static void xread(xcb_atom_t s, const char *n)
{
	uint32_t e = now() + 1500;
	got[0] = answered = 0;
	xcb_convert_selection(k, kw, s, U8, PROP, XCB_CURRENT_TIME);
	while (!answered && now() < e)
		both(10);
	printf("  X reads %s: %s\n", n, answered ? got : "no answer");
}
static void xown(xcb_atom_t s, const char *v)
{
	snprintf(own[s == PR], 64, "%s", v);
	xcb_set_selection_owner(k, kw, s, XCB_CURRENT_TIME);
	both(150);
}
static void shb(const char *c0)
{
	static char c[1024];
	snprintf(c, sizeof c, "%s", c0);
	fflush(stdout);
	wl_display_flush(dpy);
	pid_t p = fork();
	if (!p) {
		execl("/bin/sh", "sh", "-c", c, NULL);
		_exit(9);
	}
	while (waitpid(p, NULL, WNOHANG) == 0)
		both(6);
}
static void all(const char *w)
{
	both(120);
	printf("-- %s: focus %s, xfixes %d\n", w, kf ? "wayland" : "not wayland", fixn);
	fixn = 0;
	fflush(stdout);
	shb("printf '  data-control clipboard: '; timeout 1 wl-paste -n 2>&1 | head -c 60; echo; "
	    "printf '  types: '; timeout 1 wl-paste -l 2>&1 | sort | tr '\\n' ' '; echo; printf '  "
	    "data-control primary: '; timeout 1 wl-paste -p -n 2>&1 | head -c 60; echo");
	xread(CB, "clipboard");
	xread(PR, "primary");
}
/* selection of the Wayland window itself (needs focus) */
static char mine[64];
static void dsend(void *d, struct wl_data_source *s, const char *m, int32_t fd)
{
	if (write(fd, mine, strlen(mine)) < 0) {
	}
	close(fd);
}
static void dt(void *d, struct wl_data_source *s, const char *m) {}
static void dcn(void *d, struct wl_data_source *s)
{
	printf("  own source cancelled\n");
	wl_data_source_destroy(s);
}
static void dn(void *d, struct wl_data_source *s) {}
static const struct wl_data_source_listener dsl = {dt, dsend, dcn, dn, dn, (void *)dn};
static uint32_t kser;
static void ke2(void *d, struct wl_keyboard *kb, uint32_t s, struct wl_surface *f,
		struct wl_array *a)
{
	kser = s;
}
static void kk2(void *d, struct wl_keyboard *kb, uint32_t s, uint32_t t, uint32_t c, uint32_t st)
{
	kser = s;
}
static void kn(void *d, struct wl_keyboard *kb, uint32_t s, struct wl_surface *f) {}
static const struct wl_keyboard_listener kbl2 = {kmap, ke2, kn, kk2, kmo, krep};
static struct wl_data_offer *cur;
static void doo(void *d, struct wl_data_device *x, struct wl_data_offer *o) {}
static void dsel(void *d, struct wl_data_device *x, struct wl_data_offer *o)
{
	if (cur)
		wl_data_offer_destroy(cur);
	cur = o;
	printf("  wayland window told: selection %s\n", o ? "set" : "empty");
}
static void ddn(void) {}
static const struct wl_data_device_listener ddl = {doo,         (void *)ddn, (void *)ddn,
						   (void *)ddn, (void *)ddn, dsel};
static void wset(const char *v)
{
	snprintf(mine, sizeof mine, "%s", v);
	struct wl_data_source *s = wl_data_device_manager_create_data_source(ddm);
	wl_data_source_offer(s, "text/plain;charset=utf-8");
	wl_data_source_offer(s, "text/plain");
	wl_data_source_add_listener(s, &dsl, NULL);
	wl_data_device_set_selection(dd, s, kser);
	both(60);
}
int main(int argc, char **argv)
{
	Win *a;
	XW *x, *x2;
	uint32_t v = XCB_XFIXES_SELECTION_EVENT_MASK_SET_SELECTION_OWNER;
	shotdir = getenv("SHOTS");
	setup();
	wl_keyboard_add_listener(wl_seat_get_keyboard(seat), &kbl2, NULL);
	wl_data_device_add_listener(dd, &ddl, NULL);
	key(LOGO, KEY_COMMA);
	mv(300, 300);
	xopen();
	k = xcb_connect(NULL, NULL);
	kw = xcb_generate_id(k);
	xcb_create_window(k, 0, kw, xs->root, 0, 0, 1, 1, 0, XCB_WINDOW_CLASS_INPUT_ONLY, 0, 0,
			  NULL);
	CB = at("CLIPBOARD");
	U8 = at("UTF8_STRING");
	TG = at("TARGETS");
	PROP = at("CLIPT");
	free(xcb_xfixes_query_version_reply(k, xcb_xfixes_query_version(k, 5, 0), NULL));
	xcb_xfixes_select_selection_input(k, kw, CB, v);
	xcb_flush(k);
	all("nothing copied");
	shb("wl-copy early");
	all("copied before any window");
	x = xtop(0, NULL);
	both(300);
	all("X window opens");
	xown(CB, "from x");
	all("X copies");
	xown(PR, "x primary");
	all("X selects");
	a = top("plain", NULL, 0);
	both(200);
	all("wayland window opens");
	shb("wl-copy way1");
	all("copied while wayland focused");
	shb("wl-copy way2");
	all("copied again while wayland focused");
	key(LOGO, KEY_J);
	both(100);
	all("X focused");
	key(LOGO, KEY_J);
	both(100);
	all("wayland focused");
	key(LOGO, KEY_J);
	both(100);
	all("X focused again");
	shb("wl-copy way3");
	all("copied while X focused");
	shb("wl-copy -p wayp");
	all("primary set while X focused");
	key(LOGO, KEY_J);
	both(100);
	wset("window own");
	all("window sets its own");
	wset("window own 2");
	all("window sets again");
	key(LOGO, KEY_J);
	both(100);
	all("X focused, window's selection");
	xown(CB, "x again");
	all("X copies over it");
	key(LOGO, KEY_J);
	both(100);
	all("back on wayland");
	shb("wl-copy -c");
	all("cleared");
	key(LOGO, KEY_J);
	both(100);
	all("X focused after clear");
	x2 = xtop(1, NULL);
	both(200);
	shb("wl-copy menu");
	all("copied with an X menu open");
	xend(x2);
	both(150);
	all("menu closed");
	key(LOGO, KEY_J);
	both(100);
	shb("wl-copy late");
	x2 = xtop(0, NULL);
	both(250);
	all("new X window gets focus");
	xend(x2);
	both(150);
	xend(x);
	both(150);
	all("X windows closed");
	end(a);
	both(100);
	shb("wl-copy none");
	all("no windows");
	x = xtop(0, NULL);
	both(300);
	all("X window after copy with no windows");
	xcb_disconnect(k);
	both(100);
	k = xcb_connect(NULL, NULL);
	kw = xcb_generate_id(k);
	xcb_create_window(k, 0, kw, xs->root, 0, 0, 1, 1, 0, XCB_WINDOW_CLASS_INPUT_ONLY, 0, 0,
			  NULL);
	xcb_flush(k);
	all("other X client reads");
	check("end");
	printf("done\n");
	fflush(stdout);
	return 0;
}
