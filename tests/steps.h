static const uint32_t tagk[10] = {KEY_1, KEY_2, KEY_3, KEY_4, KEY_5,
				  KEY_6, KEY_7, KEY_8, KEY_9, KEY_0};
static void activate(Win *w)
{
	static char tok[128];
	struct xdg_activation_token_v1 *t = xdg_activation_v1_get_activation_token(act);
	static const struct xdg_activation_token_v1_listener {
		void (*done)(void *, struct xdg_activation_token_v1 *, const char *);
	} dummy;
	(void)dummy;
	extern void tokdone(void *, struct xdg_activation_token_v1 *, const char *);
	static const struct {
		void *f;
	} l = {tokdone};
	tok[0] = 0;
	wl_proxy_add_listener((struct wl_proxy *)t, (void (**)(void))&l, tok);
	xdg_activation_token_v1_commit(t);
	wl_display_roundtrip(dpy);
	xdg_activation_v1_activate(act, tok, w->s);
	xdg_activation_token_v1_destroy(t);
}
void tokdone(void *d, struct xdg_activation_token_v1 *t, const char *s)
{
	snprintf(d, 128, "%s", s);
}
static void step(void)
{
	char d[96] = "";
	Win *w;
	int k = (hard || getenv("KMS")) && !rnd(12) ? 99 : rnd(100), i;
	static const char *apps[] = {"plain",    "plain2", "footclient",
				     "brenbots", "brentv", "Vncviewer"};
#define D(...) snprintf(d, sizeof d, __VA_ARGS__)
	if (alloff && !rnd(4)) {
		D("screens back on");
		sh("wlr-randr --output HEADLESS-1 --on --output HEADLESS-2 --on");
		alloff = 0;
		check(d);
		return;
	}
	if (k < 14) {
		i = rnd(6);
		int fl = rnd(32);
		Win *p = rnd(4) ? NULL : pick(1);
		D("open %s fl%d parent %d", apps[i], fl, p ? p->id : -1);
		top(apps[i], p, fl & (rnd(3) ? 25 : 31));
	} else if (k < 21) {
		if ((w = pick(1))) {
			D("close w%d", w->id);
			end(w);
		}
	} else if (k < 25) {
		D("focus");
		key(LOGO, rnd(2) ? KEY_J : KEY_K);
	} else if (k < 28) {
		D("nmaster");
		key(LOGO, rnd(2) ? KEY_I : KEY_D);
	} else if (k < 32) {
		D("mfact");
		key(LOGO, rnd(2) ? KEY_H : KEY_L);
	} else if (k < 35) {
		D("zoom");
		key(LOGO | SHIFT, KEY_ENTER);
	} else if (k < 39) {
		D("fullscreen key");
		key(LOGO, KEY_F);
	} else if (k < 41) {
		if ((w = pick(1))) {
			i = rnd(2);
			D("fullscreen request w%d %d", w->id, i);
			if (i)
				xdg_toplevel_set_fullscreen(w->t, NULL);
			else
				xdg_toplevel_unset_fullscreen(w->t);
		}
	} else if (k < 43) {
		D("focusmon");
		key(LOGO, rnd(2) ? KEY_COMMA : KEY_DOT);
	} else if (k < 46) {
		D("tagmon");
		key(LOGO | SHIFT, rnd(2) ? KEY_COMMA : KEY_DOT);
	} else if (k < 53) {
		i = rnd(3);
		D("view %d", i);
		key(LOGO, tagk[i]);
	} else if (k < 55) {
		i = rnd(3);
		D("toggleview %d", i);
		key(LOGO | CTRL, tagk[i]);
	} else if (k < 58) {
		i = rnd(3);
		D("tag %d", i);
		key(LOGO | SHIFT, tagk[i]);
	} else if (k < 60) {
		i = rnd(3);
		D("toggletag %d", i);
		key(LOGO | SHIFT | CTRL, tagk[i]);
	} else if (k < 62) {
		D("swallow key");
		key(LOGO | (rnd(3) ? 0 : SHIFT), KEY_A);
	} else if (k < 68) {
		mv(rnd(LW), rnd(LH));
		D("pointer %.0f %.0f", cx, cy);
	} else if (k < 72) {
		mv(rnd(LW), rnd(LH));
		md(LOGO);
		bt(BTN_MIDDLE, 1);
		bt(BTN_MIDDLE, 0);
		md(0);
		D("float toggle at %.0f %.0f", cx, cy);
	} else if (k < 78) {
		mv(rnd(LW), rnd(LH));
		D("drag move from %.0f %.0f", cx, cy);
		drag(BTN_LEFT, 1 + rnd(12), 1);
	} else if (k < 83) {
		mv(rnd(LW), rnd(LH));
		D("drag resize from %.0f %.0f", cx, cy);
		drag(BTN_RIGHT, 1 + rnd(12), 1);
	} else if (k < 86) {
		D("click+scroll");
		bt(BTN_LEFT, 1);
		bt(BTN_LEFT, 0);
		zwlr_virtual_pointer_v1_axis(vp, now(), 0, wl_fixed_from_int(15));
		zwlr_virtual_pointer_v1_frame(vp);
	} else if (k < 88) {
		if ((w = pick(1))) {
			D("title w%d", w->id);
			char t[40];
			snprintf(t, sizeof t, "renamed %d", rnd(1000));
			if (rnd(2)) {
				xdg_toplevel_set_app_id(w->t, "renamed");
				wl_display_roundtrip(dpy);
				wl_display_roundtrip(dpy);
			}
			xdg_toplevel_set_title(w->t, t);
		}
	} else if (k < 91) {
		if ((w = pick(1 + (rnd(4) == 0)))) {
			if (w->p) {
				D("popup end w%d", w->id);
				nopopup(w);
			} else if (w->kind == 1 && w->b) {
				D("popup w%d", w->id);
				dopopup(w, rnd(w->w), rnd(w->h));
			}
		}
	} else if (k < 94) {
		static const int an[] = {13, 14, 7, 11, 5, 0, 15};
		int a = an[rnd(7)], ex = rnd(3) ? (a == 0 || a == 15 ? 0 : 40) : 0;
		if (pick(2) && rnd(2)) {
			w = pick(2);
			D("layer end w%d", w->id);
			end(w);
		} else {
			int L = rnd(4), kb = rnd(5) == 0, o = rnd(3);
			D("layer %d anchor %d excl %d kb %d out %d", L, a, ex, kb, o);
			lay(L, a, ex, kb, o);
		}
	} else if (k < 96) {
		if ((w = pick(1))) {
			D("activate w%d", w->id);
			activate(w);
		}
	} else if (k < 97) {
		if ((w = pick(1))) {
			D("size hints w%d", w->id);
			xdg_toplevel_set_min_size(w->t, 250 + rnd(200), 200 + rnd(200));
			xdg_toplevel_set_max_size(w->t, rnd(2) ? 0 : 700, rnd(2) ? 0 : 600);
			wl_surface_commit(w->s);
		}
	} else if (k < 98) {
		if ((w = pick(1))) {
			D("maximize w%d", w->id);
			xdg_toplevel_set_maximized(w->t);
		}
	} else {
		static const char *o[] = {"wlr-randr --output HEADLESS-2 --custom-mode 1000x600",
					  "wlr-randr --output HEADLESS-2 --custom-mode 1280x720",
					  "wlr-randr --output HEADLESS-1 --scale 1.5",
					  "wlr-randr --output HEADLESS-1 --scale 1",
					  "wlr-randr --output HEADLESS-2 --off",
					  "wlr-randr --output HEADLESS-2 --on",
					  "wlr-randr --output HEADLESS-2 --pos 0,720",
					  "wlr-randr --output HEADLESS-2 --transform 90",
					  "wlr-randr --output HEADLESS-2 --transform normal",
					  "wlopm --off HEADLESS-2",
					  "wlopm --on HEADLESS-2"};
		if (getenv("KMS") && !rnd(3)) {
			i = rnd(2);
			D("connector %s", i ? "in" : "out");
			sh(i ? "echo 1 >$V/connectors/k1/status; sleep 0.3"
			     : "echo 2 >$V/connectors/k1/status; sleep 0.3");
			check(d);
			return;
		}
		i = rnd(11);
		D("%s", o[i]);
		sh(o[i]);
		asleep = i == 9;
		if (hard && !rnd(3)) {
			D("all screens off");
			sh("wlr-randr --output HEADLESS-1 --off --output HEADLESS-2 --off");
			alloff = 1;
			asleep = 0;
		}
	}
	check(d[0] ? d : "nothing");
}

/* ---- directed checks ---- */
static int presented, discarded;
static void psy(void *d, struct wp_presentation_feedback *f, struct wl_output *o) {}
static void ppr(void *d, struct wp_presentation_feedback *f, uint32_t a, uint32_t b, uint32_t c,
		uint32_t e, uint32_t g, uint32_t h, uint32_t i)
{
	presented++;
	wp_presentation_feedback_destroy(f);
}
static void pdi(void *d, struct wp_presentation_feedback *f)
{
	discarded++;
	wp_presentation_feedback_destroy(f);
}
static const struct wp_presentation_feedback_listener pfl = {psy, ppr, pdi};
static int cbs;
static void cbd(void *d, struct wl_callback *c, uint32_t t)
{
	cbs++;
	wl_callback_destroy(c);
}
static const struct wl_callback_listener cbl = {cbd};
static void presfeed(Win *w, int n, int damage)
{
	presented = discarded = cbs = 0;
	for (int i = 0; i < n; i++) {
		int want = cbs + 1;
		uint32_t e = now() + 1000;
		wp_presentation_feedback_add_listener(wp_presentation_feedback(pres, w->s), &pfl,
						      NULL);
		wl_callback_add_listener(wl_surface_frame(w->s), &cbl, NULL);
		if (damage) {
			wl_surface_attach(w->s, w->b, 0, 0);
			wl_surface_damage_buffer(w->s, 0, 0, 5, 5);
		}
		wl_surface_commit(w->s);
		while (cbs < want && now() < e)
			pump(1);
	}
	pump(100);
	printf("feedback for %d commits (damage %d): callbacks %d presented %d discarded %d\n", n,
	       damage, cbs, presented, discarded);
}
static int idled, resumed;
static void idi(void *d, struct ext_idle_notification_v1 *n)
{
	idled++;
}
static void idr(void *d, struct ext_idle_notification_v1 *n)
{
	resumed++;
}
static const struct ext_idle_notification_v1_listener idl = {idi, idr};
static int locked_, finished_;
static void sll(void *d, struct ext_session_lock_v1 *l)
{
	locked_++;
}
static void slf(void *d, struct ext_session_lock_v1 *l)
{
	finished_++;
}
static const struct ext_session_lock_v1_listener sl = {sll, slf};
static struct wl_surface *lks[4];
static struct ext_session_lock_surface_v1 *lkl[4];
static struct wl_buffer *lkb[4];
static void lsc(void *d, struct ext_session_lock_surface_v1 *l, uint32_t s, uint32_t w, uint32_t h)
{
	long i = (long)d;
	ext_session_lock_surface_v1_ack_configure(l, s);
	printf("lock surface %ld %ux%u\n", i, w, h);
	lkb[i] = buf(w, h, 0x402060 + 0x30 * i, NULL);
	wl_surface_attach(lks[i], lkb[i], 0, 0);
	wl_surface_damage_buffer(lks[i], 0, 0, w, h);
	wl_surface_commit(lks[i]);
}
static const struct ext_session_lock_surface_v1_listener lsl = {lsc};
static int lkc, ulk;
static void lk1(void *d, struct zwp_locked_pointer_v1 *l)
{
	lkc++;
}
static void lk0(void *d, struct zwp_locked_pointer_v1 *l)
{
	ulk++;
}
static const struct zwp_locked_pointer_v1_listener lpl = {lk1, lk0};
static int cfc, ucf;
static void cf1(void *d, struct zwp_confined_pointer_v1 *l)
{
	cfc++;
}
static void cf0(void *d, struct zwp_confined_pointer_v1 *l)
{
	ucf++;
}
static const struct zwp_confined_pointer_v1_listener cpl = {cf1, cf0};
static int rels;
static double relx, rely;
static void rm_(void *d, struct zwp_relative_pointer_v1 *r, uint32_t a, uint32_t b, wl_fixed_t x,
		wl_fixed_t y, wl_fixed_t ux, wl_fixed_t uy)
{
	rels++;
	relx += wl_fixed_to_double(x);
	rely += wl_fixed_to_double(y);
}
static const struct zwp_relative_pointer_v1_listener rpl = {rm_};
static void rel(double x, double y)
{
	zwlr_virtual_pointer_v1_motion(vp, now(), wl_fixed_from_double(x), wl_fixed_from_double(y));
	zwlr_virtual_pointer_v1_frame(vp);
}
static void script(void)
{
	Win *a, *b, *c, *l;
	struct zwp_idle_inhibitor_v1 *ih;
	struct ext_idle_notification_v1 *in;
	struct ext_session_lock_v1 *lk;
	struct wl_data_source *ds;
	struct wl_surface *ic;
	struct wl_buffer *icb;
	struct zwp_locked_pointer_v1 *lp, *lp2;
	struct zwp_confined_pointer_v1 *cp;
	struct zwp_relative_pointer_v1 *rp;
	struct wp_cursor_shape_device_v1 *cs;
	struct wp_tearing_control_v1 *te;
	struct wl_region *rg;
	key(LOGO, KEY_COMMA);
	check("focus left");
	mv(300, 300);
	a = top("plain", NULL, 0);
	check("window a");
	b = top("plain2", NULL, 1);
	check("window b");
	c = top("brenbots", NULL, 16);
	check("floating c");
	/* drags held mid-way */
	mv(640, 360);
	md(LOGO);
	bt(BTN_LEFT, 1);
	md(0);
	for (int i = 0; i < 20; i++)
		mv(640 - i * 9, 360 - i * 5);
	check("mid move");
	mv(cx - 100, cy - 100);
	mv(20, 20);
	check("mid move snapped");
	mv(2000, 400);
	check("mid move on the other screen");
	bt(BTN_LEFT, 0);
	check("dropped there");
	mv(1950, 400);
	md(LOGO);
	bt(BTN_RIGHT, 1);
	md(0);
	check("resize grabbed");
	for (int i = 0; i < 20; i++)
		mv(1900 + i * 9, 400 + i * 5);
	check("mid resize");
	mv(1300, 10);
	check("resize to nothing");
	mv(2100, 600);
	bt(BTN_RIGHT, 0);
	mv(2200, 650);
	check("resized");
	md(LOGO);
	mv(2000, 300);
	bt(BTN_LEFT, 1);
	mv(1800, 200);
	bt(BTN_LEFT, 0);
	md(0);
	check("fast move in one burst");
	end(c);
	check("floating closed");
	/* closing the window being dragged */
	c = top("brenbots", NULL, 0);
	check("floating c2");
	mv(640, 360);
	md(LOGO);
	bt(BTN_LEFT, 1);
	md(0);
	mv(600, 300);
	end(c);
	mv(500, 300);
	check("dragged window closed");
	bt(BTN_LEFT, 0);
	mv(300, 300);
	check("released after");
	/* drag and drop with an icon */
	bt(BTN_LEFT, 1);
	pump(30);
	ds = wl_data_device_manager_create_data_source(ddm);
	wl_data_source_offer(ds, "text/plain");
	wl_data_source_set_actions(ds, 1);
	ic = wl_compositor_create_surface(comp);
	wl_data_device_start_drag(dd, ds, a->s, ic, bser);
	icb = buf(48, 48, 0xff00ff, NULL);
	wl_surface_attach(ic, icb, 0, 0);
	wl_surface_commit(ic);
	check("dnd started");
	mv(500, 400);
	check("dnd icon follows");
	mv(900, 500);
	check("dnd icon over b");
	bt(BTN_LEFT, 0);
	pump(50);
	wl_surface_destroy(ic);
	mv(950, 550);
	check("dnd dropped");
	/* layers */
	l = lay(2, 13, 30, 0, 0);
	check("top bar");
	c = lay(3, 0, 0, 1, 0);
	check("exclusive keyboard overlay");
	key(0, KEY_X);
	key(LOGO, KEY_J);
	check("keys to overlay");
	zwlr_layer_surface_v1_set_layer(c->l, 2);
	wl_surface_commit(c->s);
	check("overlay to top layer");
	zwlr_layer_surface_v1_set_exclusive_zone(l->l, 60);
	zwlr_layer_surface_v1_set_size(l->l, 0, 60);
	wl_surface_commit(l->s);
	check("bar grows");
	end(c);
	check("overlay gone");
	mv(640, 20);
	check("pointer on bar");
	end(l);
	check("bar gone");
	/* presentation feedback, damaged and not */
	presfeed(a, 6, 1);
	presfeed(a, 6, 0);
	presfeed(b, 6, 0);
	check("after feedback");
	/* idle */
	in = ext_idle_notifier_v1_get_idle_notification(idn, 150, seat);
	ext_idle_notification_v1_add_listener(in, &idl, NULL);
	pump(300);
	printf("idle %d resumed %d\n", idled, resumed);
	mv(310, 310);
	pump(50);
	printf("idle %d resumed %d\n", idled, resumed);
	ih = zwp_idle_inhibit_manager_v1_create_inhibitor(iim, a->s);
	pump(400);
	printf("inhibited: idle %d resumed %d\n", idled, resumed);
	key(LOGO, KEY_2);
	pump(400);
	printf("hidden inhibitor: idle %d resumed %d\n", idled, resumed);
	key(LOGO, KEY_1);
	pump(50);
	zwp_idle_inhibitor_v1_destroy(ih);
	pump(400);
	printf("destroyed: idle %d resumed %d\n", idled, resumed);
	ext_idle_notification_v1_destroy(in);
	/* pointer constraints */
	rp = zwp_relative_pointer_manager_v1_get_relative_pointer(rpm, ptr);
	zwp_relative_pointer_v1_add_listener(rp, &rpl, NULL);
	mv(300, 300);
	check("before lock");
	lp = zwp_pointer_constraints_v1_lock_pointer(pcs, a->s, ptr, NULL, 2);
	zwp_locked_pointer_v1_add_listener(lp, &lpl, NULL);
	pump(20);
	rel(10, 5);
	rel(10, 5);
	pump(30);
	printf("lock %d unlock %d rel %d %.1f %.1f\n", lkc, ulk, rels, relx, rely);
	check("locked");
	zwp_locked_pointer_v1_set_cursor_position_hint(lp, wl_fixed_from_int(50),
						       wl_fixed_from_int(60));
	wl_surface_commit(a->s);
	pump(30);
	zwp_locked_pointer_v1_destroy(lp);
	pump(30);
	check("unlocked at hint");
	rel(3, 3);
	pump(20);
	printf("rel %d %.1f %.1f\n", rels, relx, rely);
	check("moves again");
	mv(300, 300);
	rg = wl_compositor_create_region(comp);
	wl_region_add(rg, 100, 100, 200, 200);
	cp = zwp_pointer_constraints_v1_confine_pointer(pcs, a->s, ptr, rg, 2);
	zwp_confined_pointer_v1_add_listener(cp, &cpl, NULL);
	wl_surface_commit(a->s);
	pump(30);
	rel(-20, 0);
	rel(-500, 0);
	rel(0, 300);
	pump(30);
	printf("confined %d %d\n", cfc, ucf);
	check("confined");
	zwp_confined_pointer_v1_destroy(cp);
	pump(30);
	mv(320, 320);
	check("free");
	/* cursor shapes */
	cs = wp_cursor_shape_manager_v1_get_pointer(csm, ptr);
	if (!(stepn & 1))
		check("sync");
	wp_cursor_shape_device_v1_set_shape(cs, pser, WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_TEXT);
	check("text cursor");
	check("sync");
	wp_cursor_shape_device_v1_set_shape(cs, pser, WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_GRABBING);
	check("grabbing cursor");
	check("sync");
	wl_pointer_set_cursor(ptr, pser, NULL, 0, 0);
	check("hidden cursor");
	/* fullscreen with a tearing hint */
	te = wp_tearing_control_manager_v1_get_tearing_control(tcm, a->s);
	wp_tearing_control_v1_set_presentation_hint(te, 1);
	wl_surface_commit(a->s);
	xdg_toplevel_set_fullscreen(a->t, NULL);
	check("fullscreen, tearing");
	presfeed(a, 6, 1);
	presfeed(a, 4, 0);
	wp_tearing_control_v1_destroy(te);
	xdg_toplevel_unset_fullscreen(a->t);
	check("not fullscreen");
	/* session lock */
	lk = ext_session_lock_manager_v1_lock(lockm);
	ext_session_lock_v1_add_listener(lk, &sl, NULL);
	pump(60);
	printf("locked %d finished %d\n", locked_, finished_);
	check("locked, no surfaces");
	for (long i = 0; i < nouts; i++) {
		lks[i] = wl_compositor_create_surface(comp);
		lkl[i] = ext_session_lock_v1_get_lock_surface(lk, lks[i], outs[i]);
		ext_session_lock_surface_v1_add_listener(lkl[i], &lsl, (void *)i);
	}
	check("lock surfaces");
	key(LOGO, KEY_2);
	key(LOGO, KEY_J);
	key(0, KEY_A);
	mv(900, 200);
	bt(BTN_LEFT, 1);
	bt(BTN_LEFT, 0);
	check("keys while locked");
	c = top("plain", NULL, 0);
	check("window opened while locked");
	sh("wlr-randr --output HEADLESS-2 --custom-mode 1000x600");
	check("mode change while locked");
	{
		struct ext_session_lock_v1 *l2 = ext_session_lock_manager_v1_lock(lockm);
		ext_session_lock_v1_add_listener(l2, &sl, NULL);
		pump(50);
		printf("second lock: locked %d finished %d\n", locked_, finished_);
		ext_session_lock_v1_destroy(l2);
	}
	for (int i = 0; i < nouts; i++) {
		ext_session_lock_surface_v1_destroy(lkl[i]);
		wl_surface_destroy(lks[i]);
	}
	check("surfaces gone, still locked");
	ext_session_lock_v1_unlock_and_destroy(lk);
	check("unlocked");
	mv(310, 300);
	check("pointer back");
	/* repeat, urgency, titles */
	activate(b);
	check("urgent");
	xdg_toplevel_set_title(b->t, "a\rb\nc");
	check("newline title");
	key(LOGO, KEY_J);
	check("urgent focused");
	/* hide and show by a null buffer */
	wl_surface_attach(c->s, NULL, 0, 0);
	wl_surface_commit(c->s);
	c->b = NULL;
	c->bw = 0;
	pump(50);
	check("unmapped");
	wl_surface_commit(c->s);
	pump(50);
	check("mapped again");
	/* minimize, move and resize asked by the client */
	xdg_toplevel_set_minimized(c->t);
	xdg_toplevel_move(c->t, seat, bser);
	xdg_toplevel_resize(c->t, seat, bser, 8);
	check("client asks to minimize, move, resize");
}
