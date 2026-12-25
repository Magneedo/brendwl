#include <xcb/xcb.h>
#include <xcb/xcb_icccm.h>
#include <xcb/xcb_ewmh.h>
#define XN 16
static xcb_connection_t *xc_;
static xcb_screen_t *xs;
static xcb_ewmh_connection_t ew;
static int xids;
typedef struct {
	xcb_window_t w;
	int id, or, x, y, wd, ht, foc, map, unm;
} XW;
static XW xw[XN];
static void xopen(void)
{
	int n;
	xc_ = xcb_connect(NULL, &n);
	if (xcb_connection_has_error(xc_)) {
		printf("no X\n");
		exit(6);
	}
	xs = xcb_setup_roots_iterator(xcb_get_setup(xc_)).data;
	xcb_ewmh_init_atoms_replies(&ew, xcb_ewmh_init_atoms(xc_, &ew), NULL);
}
static XW *xpick(void)
{
	int n = 0, k;
	for (int i = 0; i < XN; i++)
		n += !!xw[i].w;
	if (!n)
		return NULL;
	k = rnd(n);
	for (int i = 0; i < XN; i++)
		if (xw[i].w && !k--)
			return &xw[i];
	return NULL;
}
static XW *xtop(int kind, XW *par)
{
	XW *w = NULL;
	char t[40];
	uint32_t v[3];
	for (int i = 0; i < XN && !w; i++)
		if (!xw[i].w)
			w = &xw[i];
	if (!w)
		return NULL;
	memset(w, 0, sizeof *w);
	w->id = xids++;
	w->or = kind == 1;
	w->w = xcb_generate_id(xc_);
	w->x = rnd(900);
	w->y = rnd(500);
	w->wd = 200 + rnd(300);
	w->ht = 150 + rnd(250);
	if (w->or) {
		w->wd = 140;
		w->ht = 180;
	}
	v[0] = 0xff000000 | color(w->id + 40);
	v[1] = w->or ;
	v[2] = XCB_EVENT_MASK_STRUCTURE_NOTIFY | XCB_EVENT_MASK_FOCUS_CHANGE |
	       XCB_EVENT_MASK_BUTTON_PRESS | XCB_EVENT_MASK_KEY_PRESS;
	xcb_create_window(xc_, XCB_COPY_FROM_PARENT, w->w, xs->root, w->x, w->y, w->wd, w->ht, 0,
			  XCB_WINDOW_CLASS_INPUT_OUTPUT, xs->root_visual,
			  XCB_CW_BACK_PIXEL | XCB_CW_OVERRIDE_REDIRECT | XCB_CW_EVENT_MASK, v);
	snprintf(t, sizeof t, "xwin %d", w->id);
	xcb_ewmh_set_wm_name(&ew, w->w, strlen(t), t);
	xcb_icccm_set_wm_name(xc_, w->w, XCB_ATOM_STRING, 8, strlen(t), t);
	xcb_icccm_set_wm_class(xc_, w->w, 10, "xpar\0XPar");
	xcb_ewmh_set_wm_pid(&ew, w->w, getpid());
	{
		xcb_size_hints_t h = {0};
		if (kind == 2) {
			xcb_icccm_size_hints_set_min_size(&h, w->wd, w->ht);
			xcb_icccm_size_hints_set_max_size(&h, w->wd, w->ht);
			xcb_icccm_set_wm_normal_hints(xc_, w->w, &h);
		}
	}
	if (kind == 3) {
		xcb_atom_t a = ew._NET_WM_WINDOW_TYPE_DIALOG;
		xcb_ewmh_set_wm_window_type(&ew, w->w, 1, &a);
	}
	if (kind == 1) {
		xcb_atom_t a = ew._NET_WM_WINDOW_TYPE_POPUP_MENU;
		xcb_ewmh_set_wm_window_type(&ew, w->w, 1, &a);
	}
	if (par && kind != 1)
		xcb_icccm_set_wm_transient_for(xc_, w->w, par->w);
	{
		xcb_icccm_wm_hints_t h = {0};
		xcb_icccm_wm_hints_set_input(&h, 1);
		if (kind == 4)
			xcb_icccm_wm_hints_set_urgency(&h);
		xcb_icccm_set_wm_hints(xc_, w->w, &h);
	}
	xcb_map_window(xc_, w->w);
	xcb_flush(xc_);
	return w;
}
static void xend(XW *w)
{
	xcb_destroy_window(xc_, w->w);
	xcb_flush(xc_);
	w->w = 0;
}
static void xconf(XW *w, int x, int y, int wd, int ht)
{
	uint32_t v[4] = {x, y, wd, ht};
	xcb_configure_window(xc_, w->w, 15, v);
	xcb_flush(xc_);
}
static void xev(void)
{
	xcb_generic_event_t *e;
	xcb_flush(xc_);
	while ((e = xcb_poll_for_event(xc_))) {
		XW *w = NULL;
		xcb_window_t id = 0;
		int t = e->response_type & 127;
		if (t == XCB_CONFIGURE_NOTIFY)
			id = ((xcb_configure_notify_event_t *)e)->window;
		else if (t == XCB_FOCUS_IN || t == XCB_FOCUS_OUT)
			id = ((xcb_focus_in_event_t *)e)->event;
		else if (t == XCB_MAP_NOTIFY || t == XCB_UNMAP_NOTIFY)
			id = ((xcb_map_notify_event_t *)e)->window;
		for (int i = 0; i < XN; i++)
			if (xw[i].w && xw[i].w == id)
				w = &xw[i];
		if (w && t == XCB_CONFIGURE_NOTIFY) {
			xcb_configure_notify_event_t *c = (void *)e;
			w->x = c->x;
			w->y = c->y;
			w->wd = c->width;
			w->ht = c->height;
		}
		if (w && t == XCB_FOCUS_IN)
			w->foc = 1;
		if (w && t == XCB_FOCUS_OUT)
			w->foc = 0;
		if (w && t == XCB_MAP_NOTIFY)
			w->map++;
		if (w && t == XCB_UNMAP_NOTIFY)
			w->unm++;
		free(e);
	}
}
static void xprint(void)
{
	xcb_window_t act = 0;
	if (!xc_)
		return;
	xev();
	xcb_ewmh_get_active_window_reply(&ew, xcb_ewmh_get_active_window(&ew, 0), &act, NULL);
	int ai = -1;
	for (int i = 0; i < XN; i++)
		if (xw[i].w && xw[i].w == act)
			ai = xw[i].id;
	printf("x active %d%s\n", ai, act && ai < 0 ? " unknown" : "");
	for (int i = 0; i < XN; i++) {
		XW *w = &xw[i];
		if (!w->w)
			continue;
		xcb_get_geometry_reply_t *g =
			xcb_get_geometry_reply(xc_, xcb_get_geometry(xc_, w->w), NULL);
		xcb_ewmh_get_atoms_reply_t st = {0};
		int fs = xcb_ewmh_get_wm_state_reply(&ew, xcb_ewmh_get_wm_state(&ew, w->w), &st,
						     NULL)
				 ? (int)st.atoms_len
				 : 0;
		char s[200] = "";
		for (int k = 0; k < fs; k++) {
			xcb_get_atom_name_reply_t *n = xcb_get_atom_name_reply(
				xc_, xcb_get_atom_name(xc_, st.atoms[k]), NULL);
			if (n) {
				snprintf(s + strlen(s), sizeof s - strlen(s), " %.*s",
					 xcb_get_atom_name_name_length(n),
					 xcb_get_atom_name_name(n));
				free(n);
			}
		}
		printf("x%d or%d geo %d,%d %dx%d told %d,%d %dx%d foc%d map%d/%d%s\n", w->id, w->or,
		       g ? g->x : -1, g ? g->y : -1, g ? g->width : -1, g ? g->height : -1, w->x,
		       w->y, w->wd, w->ht, w->foc, w->map, w->unm, s);
		free(g);
	}
}
static void xstate(XW *w, int on)
{
	xcb_ewmh_request_change_wm_state(&ew, 0, w->w, on, ew._NET_WM_STATE_FULLSCREEN, 0, 1);
	xcb_flush(xc_);
}
static void step(void);
static void xstep(void)
{
	char d[96] = "";
	XW *w;
	int k = hard && !rnd(14) ? 96 : rnd(100), i;
	if (k < 45) {
		step();
		return;
	}
	if (k < 62) {
		i = rnd(5);
		XW *p = rnd(3) ? NULL : xpick();
		snprintf(d, sizeof d, "xopen kind %d parent %d", i, p ? p->id : -1);
		xtop(i, p);
	} else if (k < 70) {
		if ((w = xpick())) {
			snprintf(d, sizeof d, "xclose x%d", w->id);
			xend(w);
		}
	} else if (k < 78) {
		if ((w = xpick())) {
			int x = rnd(2000) - 200, y = rnd(900) - 100, a = 100 + rnd(700),
			    b = 100 + rnd(500);
			snprintf(d, sizeof d, "xconfigure x%d %d,%d %dx%d", w->id, x, y, a, b);
			xconf(w, x, y, a, b);
		}
	} else if (k < 84) {
		if ((w = xpick())) {
			i = rnd(2);
			snprintf(d, sizeof d, "xfullscreen x%d %d", w->id, i);
			xstate(w, i);
		}
	} else if (k < 88) {
		if ((w = xpick())) {
			snprintf(d, sizeof d, "xactivate x%d", w->id);
			xcb_ewmh_request_change_active_window(&ew, 0, w->w, 2, 0, 0);
			xcb_flush(xc_);
		}
	} else if (k < 92) {
		if ((w = xpick())) {
			xcb_icccm_wm_hints_t h = {0};
			i = rnd(2);
			snprintf(d, sizeof d, "xurgent x%d %d", w->id, i);
			xcb_icccm_wm_hints_set_input(&h, 1);
			if (i)
				xcb_icccm_wm_hints_set_urgency(&h);
			xcb_icccm_set_wm_hints(xc_, w->w, &h);
			xcb_flush(xc_);
		}
	} else if (k < 95) {
		if ((w = xpick())) {
			snprintf(d, sizeof d, "xtitle x%d", w->id);
			xcb_ewmh_set_wm_name(&ew, w->w, 7, "renamed");
			xcb_flush(xc_);
		}
	} else if (hard && k < 97) {
		if ((w = xpick())) {
			uint32_t v = !w->or ;
			w->or = v;
			snprintf(d, sizeof d, "xor x%d %d", w->id, w->or);
			xcb_change_window_attributes(xc_, w->w, XCB_CW_OVERRIDE_REDIRECT, &v);
			xconf(w, rnd(500), rnd(500), 200, 200);
		}
	} else {
		if ((w = xpick())) {
			snprintf(d, sizeof d, "xremap x%d", w->id);
			xcb_unmap_window(xc_, w->w);
			xcb_flush(xc_);
			pump(60);
			xcb_map_window(xc_, w->w);
			xcb_flush(xc_);
		}
	}
	pump(60);
	check(d[0] ? d : "x nothing");
}
