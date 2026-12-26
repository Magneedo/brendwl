/* abuse CASE: a client that dies, or uses objects in an order that few apps do; then a normal
 * client checks that the compositor still works. Without CASE: print how many there are. */
#define main session_main
#include "session.c"
#undef main
#include "ext-foreign-toplevel-list-v1-client.h"
#include "ext-image-capture-source-v1-client.h"
#include "ext-image-copy-capture-v1-client.h"
#include "input-method-unstable-v2-client.h"
#include "text-input-unstable-v3-client.h"
#include <signal.h>
static struct zwp_input_method_manager_v2 *imm;
static struct zwp_text_input_manager_v3 *tim;
static struct ext_foreign_toplevel_list_v1 *fl;
static struct ext_foreign_toplevel_image_capture_source_manager_v1 *tsm;
static struct ext_image_copy_capture_manager_v1 *cm;
static void g2(void *d, struct wl_registry *r, uint32_t n, const char *i, uint32_t v)
{
#define BB(name, var) else if (!strcmp(i, #name)) var = wl_registry_bind(r, n, &name##_interface, 1)
	if (0) {
	}
	BB(zwp_input_method_manager_v2, imm);
	BB(zwp_text_input_manager_v3, tim);
	BB(ext_foreign_toplevel_list_v1, fl);
	BB(ext_foreign_toplevel_image_capture_source_manager_v1, tsm);
	BB(ext_image_copy_capture_manager_v1, cm);
}
static const struct wl_registry_listener rl2 = {g2, globrm};
static void open_(void)
{
	setup();
	wl_registry_add_listener(wl_display_get_registry(dpy), &rl2, NULL);
	wl_display_roundtrip(dpy);
}
static void mkpop(Win *w, struct xdg_surface *parent, struct wl_surface **s, struct xdg_surface **x,
		  struct xdg_popup **p, int x0, int y0)
{
	struct xdg_positioner *q = xdg_wm_base_create_positioner(wm);
	xdg_positioner_set_size(q, 80, 60);
	xdg_positioner_set_anchor_rect(q, x0, y0, 1, 1);
	*s = wl_compositor_create_surface(comp);
	*x = xdg_wm_base_get_xdg_surface(wm, *s);
	*p = xdg_surface_get_popup(*x, parent, q);
	xdg_positioner_destroy(q);
}
static int pconf, failed;
static void xc2(void *d, struct xdg_surface *x, uint32_t s)
{
	pconf++;
	xdg_surface_ack_configure(x, s);
}
static const struct xdg_surface_listener xl2 = {xc2};
static void die_(void)
{
	wl_display_flush(dpy);
	raise(SIGKILL);
}
static void grabdrag(void)
{
	md(LOGO);
	bt(BTN_LEFT, 1);
	md(0);
	mv(cx + 40, cy + 40);
	wl_display_roundtrip(dpy);
}
static struct ext_foreign_toplevel_handle_v1 *lasth;
static void lt2(void *d, struct ext_foreign_toplevel_list_v1 *l,
		struct ext_foreign_toplevel_handle_v1 *h)
{
	lasth = h;
}
static void lf2(void *d, struct ext_foreign_toplevel_list_v1 *l) {}
static const struct ext_foreign_toplevel_list_v1_listener fll2 = {lt2, lf2};
#define CASES 46
static const char *name[CASES] = {"popup destroyed before any commit",
				  "popup on a window never shown",
				  "popup on a hidden window",
				  "popup of a popup never committed",
				  "popup hidden and shown again",
				  "window destroyed before its popup",
				  "layer destroyed before its popup",
				  "popup with grab, killed",
				  "killed with everything open",
				  "window destroyed before its decoration",
				  "locker killed",
				  "layer destroyed before any commit",
				  "exclusive keyboard layer killed",
				  "inhibitor on a surface without role",
				  "pointer locks on odd surfaces",
				  "cursor surface destroyed",
				  "killed in the middle of drag and drop",
				  "drag icon destroyed in the middle",
				  "activation of odd surfaces",
				  "keyboard and pointer gone with keys held",
				  "Xwayland killed with windows open",
				  "swallowed and killed",
				  "odd sizes",
				  "very long title and app id",
				  "100 windows, killed",
				  "fullscreen before shown",
				  "parent destroyed",
				  "text input killed",
				  "input method killed while grabbing",
				  "captured window killed",
				  "capturing client killed",
				  "screens off while locked",
				  "window dragged while screens go off",
				  "popup while all screens are off",
				  "killed while dragged",
				  "layer popup while screens go off",
				  "maximize, minimize, resize before shown",
				  "subsurface destroyed first",
				  "drag source destroyed",
				  "window hidden while dragged",
				  "killed while fullscreen on another tag",
				  "popup surface used again",
				  "lock without surfaces, killed twice",
				  "terminal killed while it is swallowed",
				  "keys that no keyboard has, held",
				  "shortcut held while locking"};
static void run_(int n)
{
	Win *a = NULL, *b = NULL, *l = NULL;
	struct wl_surface *s, *s2;
	struct xdg_surface *x, *x2;
	struct xdg_popup *p, *p2;
	struct ext_session_lock_v1 *lk;
	open_();
	key(LOGO, KEY_COMMA);
	mv(300, 300);
	if (n != 1 && n != 10 && n != 31 && n != 42 && n != 35) {
		a = top("plain", NULL, 0);
		pump(80);
	}
	switch (n) {
	case 0:
		mkpop(a, a->x, &s, &x, &p, 5, 5);
		wl_display_roundtrip(dpy);
		xdg_popup_destroy(p);
		xdg_surface_destroy(x);
		wl_surface_destroy(s);
		break;
	case 1:
		a = slot();
		a->kind = 1;
		a->s = wl_compositor_create_surface(comp);
		a->x = xdg_wm_base_get_xdg_surface(wm, a->s);
		a->t = xdg_surface_get_toplevel(a->x);
		mkpop(a, a->x, &s, &x, &p, 5, 5);
		xdg_surface_add_listener(x, &xl2, NULL);
		wl_surface_commit(s);
		wl_display_roundtrip(dpy);
		xdg_popup_destroy(p);
		xdg_surface_destroy(x);
		wl_surface_destroy(s);
		break;
	case 2:
		wl_surface_attach(a->s, NULL, 0, 0);
		wl_surface_commit(a->s);
		wl_display_roundtrip(dpy);
		mkpop(a, a->x, &s, &x, &p, 5, 5);
		xdg_surface_add_listener(x, &xl2, NULL);
		wl_surface_commit(s);
		wl_display_roundtrip(dpy);
		xdg_popup_destroy(p);
		xdg_surface_destroy(x);
		wl_surface_destroy(s);
		break;
	case 3:
		mkpop(a, a->x, &s, &x, &p, 5, 5);
		mkpop(a, x, &s2, &x2, &p2, 9, 9);
		xdg_surface_add_listener(x2, &xl2, NULL);
		wl_surface_commit(s2);
		wl_display_roundtrip(dpy);
		xdg_popup_destroy(p2);
		xdg_surface_destroy(x2);
		wl_surface_destroy(s2);
		xdg_popup_destroy(p);
		xdg_surface_destroy(x);
		wl_surface_destroy(s);
		break;
	case 4:
		mkpop(a, a->x, &s, &x, &p, 50, 50);
		xdg_surface_add_listener(x, &xl2, NULL);
		wl_surface_commit(s);
		pump(30);
		for (int i = 0; i < 3; i++) {
			struct wl_buffer *q = buf(80, 60, 0xff00 + i * 90, NULL);
			wl_surface_attach(s, q, 0, 0);
			wl_surface_commit(s);
			pump(30);
			wl_surface_attach(s, NULL, 0, 0);
			wl_surface_commit(s);
			pump(30);
			int c0 = pconf;
			wl_surface_commit(s);
			pump(40);
			printf("   shown again: %s\n", pconf > c0 ? "configured" : "no configure");
		}
		break;
	case 5:
		dopopup(a, 50, 50);
		pump(60);
		xdg_toplevel_destroy(a->t);
		wl_display_flush(dpy);
		ms_(60);
		break;
	case 6:
		l = lay(2, 13, 30, 0, 0);
		pump(60);
		dopopup(l, 20, 5);
		pump(60);
		zwlr_layer_surface_v1_destroy(l->l);
		wl_surface_destroy(l->s);
		pump(60);
		break;
	case 7:
		bt(BTN_LEFT, 1);
		bt(BTN_LEFT, 0);
		pump(30);
		mkpop(a, a->x, &s, &x, &p, 50, 50);
		xdg_popup_grab(p, seat, bser);
		xdg_surface_add_listener(x, &xl2, NULL);
		wl_surface_commit(s);
		pump(30);
		wl_surface_attach(s, buf(80, 60, 0xff00, NULL), 0, 0);
		wl_surface_commit(s);
		pump(40);
		die_();
	case 8:
		for (int i = 0; i < 6; i++) {
			b = top(i & 1 ? "footclient" : "brenbots", a, 25 + (i & 2));
			pump(30);
			dopopup(b, 20, 20);
		}
		lay(3, 0, 0, 1, 1);
		zwp_idle_inhibit_manager_v1_create_inhibitor(iim, a->s);
		zwp_pointer_constraints_v1_lock_pointer(pcs, a->s, ptr, NULL, 2);
		zwp_relative_pointer_manager_v1_get_relative_pointer(rpm, ptr);
		wp_tearing_control_manager_v1_get_tearing_control(tcm, a->s);
		wp_presentation_feedback(pres, a->s);
		wl_surface_frame(a->s);
		xdg_activation_v1_get_activation_token(act);
		pump(60);
		die_();
	case 9:
		b = top("plain2", NULL, 8);
		pump(60);
		xdg_toplevel_destroy(b->t);
		wl_display_flush(dpy);
		ms_(50);
		break;
	case 10:
		lk = ext_session_lock_manager_v1_lock(lockm);
		ext_session_lock_v1_add_listener(lk, &sl, NULL);
		for (long i = 0; i < nouts; i++) {
			lks[i] = wl_compositor_create_surface(comp);
			lkl[i] = ext_session_lock_v1_get_lock_surface(lk, lks[i], outs[i]);
			ext_session_lock_surface_v1_add_listener(lkl[i], &lsl, (void *)i);
		}
		pump(80);
		die_();
	case 11:
		s = wl_compositor_create_surface(comp);
		{
			struct zwlr_layer_surface_v1 *z =
				zwlr_layer_shell_v1_get_layer_surface(ls, s, NULL, 2, "x");
			wl_display_roundtrip(dpy);
			zwlr_layer_surface_v1_destroy(z);
			wl_surface_destroy(s);
		}
		break;
	case 12:
		lay(3, 0, 0, 1, 0);
		pump(60);
		lay(2, 0, 0, 1, 1);
		pump(60);
		die_();
	case 13:
		s = wl_compositor_create_surface(comp);
		{
			struct zwp_idle_inhibitor_v1 *i1 =
				zwp_idle_inhibit_manager_v1_create_inhibitor(iim, s);
			wl_display_roundtrip(dpy);
			wl_surface_commit(s);
			wl_surface_destroy(s);
			wl_display_roundtrip(dpy);
			zwp_idle_inhibitor_v1_destroy(i1);
		}
		break;
	case 14:
		s = wl_compositor_create_surface(comp);
		{
			struct zwp_locked_pointer_v1 *q =
				zwp_pointer_constraints_v1_lock_pointer(pcs, s, ptr, NULL, 2);
			rel(5, 5);
			wl_display_roundtrip(dpy);
			wl_surface_destroy(s);
			wl_display_roundtrip(dpy);
			zwp_locked_pointer_v1_destroy(q);
			b = top("plain2", NULL, 16);
			pump(60);
			q = zwp_pointer_constraints_v1_lock_pointer(pcs, b->sub, ptr, NULL, 1);
			zwp_locked_pointer_v1_add_listener(q, &lpl, NULL);
			mv(b->w, 300);
			rel(3, 3);
			rel(3, 3);
			pump(30);
			end(b);
			pump(30);
			rel(3, 3);
			pump(20);
		}
		break;
	case 15:
		s = wl_compositor_create_surface(comp);
		wl_pointer_set_cursor(ptr, pser, s, 3, 3);
		wl_surface_attach(s, buf(20, 20, 0xff, NULL), 0, 0);
		wl_surface_commit(s);
		pump(40);
		wl_surface_destroy(s);
		mv(310, 310);
		pump(40);
		die_();
	case 16:
	case 17:
	case 38: {
		struct wl_data_source *ds = wl_data_device_manager_create_data_source(ddm);
		wl_data_source_offer(ds, "text/plain");
		bt(BTN_LEFT, 1);
		pump(40);
		s = wl_compositor_create_surface(comp);
		wl_data_device_start_drag(dd, ds, a->s, s, bser);
		wl_surface_attach(s, buf(20, 20, 0xff, NULL), 0, 0);
		wl_surface_commit(s);
		mv(400, 400);
		pump(40);
		if (n == 16)
			die_();
		if (n == 17)
			wl_surface_destroy(s);
		else
			wl_data_source_destroy(ds);
		mv(500, 350);
		pump(40);
		bt(BTN_LEFT, 0);
		pump(40);
		mv(300, 300);
		break;
	}
	case 18: {
		static char tok[128];
		struct xdg_activation_token_v1 *t = xdg_activation_v1_get_activation_token(act);
		static const struct {
			void *f;
		} tl_ = {tokdone};
		wl_proxy_add_listener((struct wl_proxy *)t, (void (**)(void))&tl_, tok);
		xdg_activation_token_v1_commit(t);
		wl_display_roundtrip(dpy);
		s = wl_compositor_create_surface(comp);
		xdg_activation_v1_activate(act, tok, s);
		b = top("plain2", NULL, 16);
		pump(50);
		xdg_activation_v1_activate(act, tok, b->sub);
		wl_surface_destroy(s);
		l = lay(1, 13, 30, 0, 0);
		pump(40);
		xdg_activation_v1_activate(act, tok, l->s);
		pump(30);
		break;
	}
	case 19:
		md(LOGO);
		zwp_virtual_keyboard_v1_key(vk, now(), KEY_J, 1);
		bt(BTN_LEFT, 1);
		mv(340, 340);
		wl_display_roundtrip(dpy);
		zwp_virtual_keyboard_v1_destroy(vk);
		zwlr_virtual_pointer_v1_destroy(vp);
		wl_display_roundtrip(dpy);
		die_();
	case 20:
		xopen();
		for (int i = 0; i < 4; i++)
			xtop(i, NULL);
		pump(150);
		fflush(stdout);
		{
			char c[200];
			snprintf(c, sizeof c, "pkill -9 -P %s Xwayland", getenv("DWLPID"));
			if (system(c)) {
			}
		}
		ms_(300);
		pump(100);
		break;
	case 21:
		b = top("footclient", NULL, 0);
		pump(50);
		l = top("plain2", NULL, 0);
		pump(50);
		key(LOGO, KEY_A);
		pump(50);
		key(LOGO, KEY_2);
		key(LOGO | SHIFT, KEY_A);
		key(LOGO, KEY_1);
		pump(30);
		die_();
	case 22:
		xdg_toplevel_set_min_size(a->t, 9000, 9000);
		wl_surface_commit(a->s);
		pump(40);
		b = top("brenbots", NULL, 0);
		pump(50);
		xdg_toplevel_set_min_size(b->t, 5000, 1);
		xdg_surface_set_window_geometry(b->x, -50, -50, 20, 20);
		wl_surface_commit(b->s);
		pump(40);
		xdg_surface_set_window_geometry(b->x, 0, 0, 90000, 90000);
		wl_surface_commit(b->s);
		pump(40);
		xdg_toplevel_set_min_size(b->t, 0, 0);
		xdg_surface_set_window_geometry(b->x, 100, 100, 1, 1);
		wl_surface_commit(b->s);
		pump(40);
		mv(640, 360);
		md(LOGO);
		bt(BTN_RIGHT, 1);
		md(0);
		mv(1, 1);
		pump(30);
		bt(BTN_RIGHT, 0);
		pump(30);
		break;
	case 23: {
		char t[4000];
		memset(t, 'x', sizeof t);
		for (int i = 0; i < 3999; i += 7)
			t[i] = i & 1 ? '\n' : '\r';
		t[3999] = 0;
		xdg_toplevel_set_title(a->t, t);
		xdg_toplevel_set_app_id(a->t, t);
		pump(50);
		b = top("plain2", NULL, 0);
		pump(50);
		xdg_toplevel_set_title(b->t, t);
		xdg_toplevel_set_app_id(b->t, t);
		pump(50);
		xdg_toplevel_set_title(b->t, "");
		xdg_toplevel_set_app_id(b->t, "");
		pump(30);
		break;
	}
	case 24:
		for (int i = 0; i < 100; i++) {
			s = wl_compositor_create_surface(comp);
			x = xdg_wm_base_get_xdg_surface(wm, s);
			xdg_surface_add_listener(x, &xl2, NULL);
			xdg_surface_get_toplevel(x);
			wl_surface_commit(s);
			if (i % 10 == 9)
				wl_display_roundtrip(dpy);
			wl_surface_attach(s, buf(50, 50, i * 999, NULL), 0, 0);
			wl_surface_commit(s);
			if (i % 25 == 24)
				pump(30);
		}
		pump(100);
		die_();
	case 25:
		a = slot();
		a->id = ids++;
		a->kind = 1;
		a->w = a->h = 200;
		a->s = wl_compositor_create_surface(comp);
		a->x = xdg_wm_base_get_xdg_surface(wm, a->s);
		xdg_surface_add_listener(a->x, &xsl, a);
		a->t = xdg_surface_get_toplevel(a->x);
		xdg_toplevel_add_listener(a->t, &tl, a);
		xdg_toplevel_set_fullscreen(a->t, outs[1]);
		xdg_toplevel_unset_fullscreen(a->t);
		xdg_toplevel_set_fullscreen(a->t, NULL);
		wl_surface_commit(a->s);
		pump(60);
		xdg_toplevel_unset_fullscreen(a->t);
		pump(40);
		break;
	case 26:
		b = top("brenbots", a, 0);
		pump(50);
		l = top("brenbots", b, 0);
		pump(50);
		end(b);
		pump(40);
		xdg_toplevel_set_fullscreen(a->t, NULL);
		pump(30);
		end(a);
		pump(40);
		xdg_toplevel_set_fullscreen(l->t, NULL);
		pump(40);
		break;
	case 27: {
		struct zwp_text_input_v3 *t = zwp_text_input_manager_v3_get_text_input(tim, seat);
		struct zwp_input_method_v2 *im =
			zwp_input_method_manager_v2_get_input_method(imm, seat);
		wl_display_roundtrip(dpy);
		zwp_text_input_v3_enable(t);
		zwp_text_input_v3_set_cursor_rectangle(t, 5, 5, 2, 9);
		zwp_text_input_v3_commit(t);
		s = wl_compositor_create_surface(comp);
		zwp_input_method_v2_get_input_popup_surface(im, s);
		wl_surface_attach(s, buf(30, 30, 0xff, NULL), 0, 0);
		wl_surface_commit(s);
		pump(50);
		zwp_input_method_v2_set_preedit_string(im, "x", 0, 1);
		zwp_input_method_v2_commit(im, 0);
		end(a);
		pump(40);
		wl_surface_commit(s);
		pump(20);
		die_();
	}
	case 28: {
		struct zwp_input_method_v2 *im =
			zwp_input_method_manager_v2_get_input_method(imm, seat);
		struct zwp_input_method_keyboard_grab_v2 *g = zwp_input_method_v2_grab_keyboard(im),
							 *g1;
		pump(30);
		zwp_input_method_keyboard_grab_v2_release(g);
		g1 = zwp_input_method_v2_grab_keyboard(im);
		pump(20);
		key(0, KEY_A);
		pump(20);
		zwp_input_method_v2_destroy(im);
		pump(30);
		im = zwp_input_method_manager_v2_get_input_method(imm, seat);
		zwp_input_method_v2_grab_keyboard(im);
		pump(20);
		die_();
	}
	case 29:
	case 30: {
		pid_t q = fork();
		if (!q) {
			nouts = 0;
			open_();
			ext_foreign_toplevel_list_v1_add_listener(fl, &fll2, NULL);
			pump(40);
			struct ext_image_capture_source_v1 *src =
				ext_foreign_toplevel_image_capture_source_manager_v1_create_source(
					tsm, lasth);
			struct ext_image_copy_capture_session_v1 *ss =
				ext_image_copy_capture_manager_v1_create_session(cm, src, 0);
			pump(40);
			struct ext_image_copy_capture_frame_v1 *f =
				ext_image_copy_capture_session_v1_create_frame(ss);
			ext_image_copy_capture_frame_v1_attach_buffer(f, buf(1274, 714, 0, NULL));
			ext_image_copy_capture_frame_v1_capture(f);
			if (n == 30) {
				wl_display_flush(dpy);
				raise(SIGKILL);
			}
			pump(500);
			_exit(0);
		}
		for (int i = 0; i < 12; i++) {
			pump(20);
			wl_surface_attach(a->s, a->b, 0, 0);
			wl_surface_damage_buffer(a->s, 0, 0, 50, 50);
			wl_surface_commit(a->s);
		}
		if (n == 29)
			die_();
		waitpid(q, NULL, 0);
		break;
	}
	case 31:
		lk = ext_session_lock_manager_v1_lock(lockm);
		ext_session_lock_v1_add_listener(lk, &sl, NULL);
		for (long i = 0; i < nouts; i++) {
			lks[i] = wl_compositor_create_surface(comp);
			lkl[i] = ext_session_lock_v1_get_lock_surface(lk, lks[i], outs[i]);
			ext_session_lock_surface_v1_add_listener(lkl[i], &lsl, (void *)i);
		}
		pump(80);
		sh("wlr-randr --output HEADLESS-1 --off --output HEADLESS-2 --off");
		key(LOGO, KEY_J);
		mv(100, 100);
		pump(60);
		sh("wlr-randr --output HEADLESS-1 --on --output HEADLESS-2 --on");
		pump(80);
		ext_session_lock_v1_unlock_and_destroy(lk);
		pump(60);
		break;
	case 32:
		mv(600, 300);
		grabdrag();
		sh("wlr-randr --output HEADLESS-1 --off --output HEADLESS-2 --off");
		mv(500, 200);
		pump(30);
		bt(BTN_LEFT, 0);
		pump(30);
		sh("wlr-randr --output HEADLESS-1 --on --output HEADLESS-2 --on");
		pump(60);
		break;
	case 33:
		sh("wlr-randr --output HEADLESS-1 --off --output HEADLESS-2 --off");
		pump(40);
		dopopup(a, 20, 20);
		pump(60);
		nopopup(a);
		pump(30);
		sh("wlr-randr --output HEADLESS-1 --on --output HEADLESS-2 --on");
		pump(60);
		break;
	case 34:
		mv(600, 300);
		grabdrag();
		die_();
	case 35:
		l = lay(2, 13, 30, 0, 0);
		pump(60);
		mkpop(l, NULL, &s, &x, &p, 5, 5);
		zwlr_layer_surface_v1_get_popup(l->l, p);
		wl_display_roundtrip(dpy);
		sh("wlr-randr --output HEADLESS-1 --off --output HEADLESS-2 --off");
		xdg_surface_add_listener(x, &xl2, NULL);
		wl_surface_commit(s);
		wl_display_flush(dpy);
		ms_(60);
		if (!wl_display_get_error(dpy)) {
			xdg_popup_destroy(p);
			xdg_surface_destroy(x);
			wl_surface_destroy(s);
			wl_display_flush(dpy);
		}
		sh("wlr-randr --output HEADLESS-1 --on --output HEADLESS-2 --on");
		ms_(80);
		break;
	case 36:
		s = wl_compositor_create_surface(comp);
		x = xdg_wm_base_get_xdg_surface(wm, s);
		xdg_surface_add_listener(x, &xl2, NULL);
		{
			struct xdg_toplevel *t = xdg_surface_get_toplevel(x);
			xdg_toplevel_set_maximized(t);
			xdg_toplevel_set_minimized(t);
			xdg_toplevel_move(t, seat, 0);
			xdg_toplevel_resize(t, seat, 0, 1);
			wl_surface_commit(s);
			pump(40);
			xdg_toplevel_destroy(t);
			xdg_surface_destroy(x);
			wl_surface_destroy(s);
		}
		break;
	case 37:
		b = top("plain2", NULL, 16);
		pump(50);
		wl_surface_destroy(b->sub);
		wl_subsurface_destroy(b->ss);
		b->sub = NULL;
		wl_surface_commit(b->s);
		pump(40);
		break;
	case 39:
		mv(600, 300);
		grabdrag();
		wl_surface_attach(a->s, NULL, 0, 0);
		wl_surface_commit(a->s);
		a->b = NULL;
		a->bw = 0;
		pump(40);
		mv(500, 200);
		pump(30);
		bt(BTN_LEFT, 0);
		wl_surface_commit(a->s);
		pump(60);
		break;
	case 40:
		xdg_toplevel_set_fullscreen(a->t, NULL);
		pump(40);
		key(LOGO, KEY_2);
		b = top("plain2", NULL, 0);
		pump(50);
		dopopup(b, 9, 9);
		xdg_toplevel_set_fullscreen(b->t, NULL);
		pump(40);
		key(LOGO | SHIFT, KEY_DOT);
		pump(40);
		die_();
	case 41:
		s = wl_compositor_create_surface(comp);
		for (int i = 0; i < 3; i++) {
			struct xdg_positioner *q = xdg_wm_base_create_positioner(wm);
			xdg_positioner_set_size(q, 80, 60);
			xdg_positioner_set_anchor_rect(q, 5, 5, 1, 1);
			x = xdg_wm_base_get_xdg_surface(wm, s);
			p = xdg_surface_get_popup(x, a->x, q);
			xdg_positioner_destroy(q);
			xdg_surface_add_listener(x, &xl2, NULL);
			int c0 = pconf;
			wl_surface_commit(s);
			pump(30);
			wl_surface_attach(s, buf(80, 60, 0xff00, NULL), 0, 0);
			wl_surface_commit(s);
			pump(30);
			xdg_popup_destroy(p);
			xdg_surface_destroy(x);
			wl_surface_attach(s, NULL, 0, 0);
			wl_surface_commit(s);
			pump(20);
			printf("   use %d: %s\n", i, pconf > c0 ? "configured" : "no configure");
		}
		wl_surface_destroy(s);
		break;
	case 42:
		lk = ext_session_lock_manager_v1_lock(lockm);
		ext_session_lock_v1_add_listener(lk, &sl, NULL);
		pump(40);
		die_();
	case 43: {
		pid_t q;
		b = top("footclient", NULL, 0);
		pump(60);
		q = fork();
		if (!q) {
			memset(wins, 0, sizeof wins);
			nouts = 0;
			open_();
			top("plain2", NULL, 0);
			pump(700);
			_exit(0);
		}
		pump(300);
		die_();
	}
	case 44:
		zwp_virtual_keyboard_v1_key(vk, now(), KEY_MAX + 1, 1);
		zwp_virtual_keyboard_v1_key(vk, now(), 100000000, 1);
		wl_display_roundtrip(dpy);
		b = top("plain2", NULL, 0); /* its focus comes with the held keys */
		pump(80);
		zwp_virtual_keyboard_v1_key(vk, now(), 100000000, 0);
		zwp_virtual_keyboard_v1_key(vk, now(), KEY_MAX + 1, 0);
		break;
	case 45: {
		int w;
		top("plain2", NULL, 0);
		pump(80);
		md(LOGO);
		zwp_virtual_keyboard_v1_key(vk, now(), KEY_L, 1); /* one step */
		lk = ext_session_lock_manager_v1_lock(lockm);
		ext_session_lock_v1_add_listener(lk, &sl, NULL);
		pump(80);
		w = a->cw;
		pump(600); /* past the repeat delay */
		zwp_virtual_keyboard_v1_key(vk, now(), KEY_L, 0);
		md(0);
		ext_session_lock_v1_unlock_and_destroy(lk);
		pump(80);
		printf("   locked %d, width %d, then %d\n", locked_, w, a->cw);
		failed = !locked_ || a->cw != w;
		break;
	}
	}
	pump(40);
	for (int i = 0; i < N; i++)
		if (wins[i].s && n != 5 && n != 9 && n != 6 && n != 1 && n != 2)
			end(&wins[i]);
	wl_display_flush(dpy);
	ms_(30);
}
int main(int argc, char **argv)
{
	int n = argc > 1 ? atoi(argv[1]) : 0, st = 0, ok = 0;
	Win *a;
	char pp[16];
	pid_t c;
	uint32_t e;
	if (argc < 2)
		return printf("%d\n", CASES) < 0;
	{
		char f[64], b[200] = "";
		snprintf(f, 64, "/proc/%d/stat", getppid());
		FILE *q = fopen(f, "r");
		if (q) {
			fgets(b, 200, q);
			fclose(q);
		}
		snprintf(pp, 16, "%d", atoi(strrchr(b, ')') + 3));
	}
	setenv("DWLPID", pp, 1);
	if (n >= CASES)
		return 3;
	shotdir = getenv("SHOTS");
	printf("%2d %s\n", n, name[n]);
	fflush(stdout);
	if (!(c = fork())) {
		alarm(12);
		run_(n);
		fflush(stdout);
		_exit(failed);
	}
	waitpid(c, &st, 0);
	usleep(50000);
	alarm(12);
	nouts = 0;
	open_();
	if (n == 10 || n == 42) {
		struct ext_session_lock_v1 *lk = ext_session_lock_manager_v1_lock(lockm);
		ext_session_lock_v1_add_listener(lk, &sl, NULL);
		pump(60);
		printf("   relock: locked %d finished %d\n", locked_, finished_);
		if (locked_)
			ext_session_lock_v1_unlock_and_destroy(lk);
		pump(50);
	}
	key(LOGO, KEY_COMMA);
	key(LOGO, KEY_1);
	mv(200, 200);
	a = top("plain", NULL, 0);
	e = now() + 1500;
	while (!a->b && now() < e)
		pump(10);
	pump(60);
	/* Up to 43 a client may die, often on purpose. After that it must succeed. */
	ok = a->b && kf == a && (n < 44 || !st);
	if (n == 20) {
		xopen();
		XW *w = xtop(0, NULL);
		pump(400);
		xev();
		printf("   X window after restart: map %d\n", w->map);
	}
	key(LOGO, KEY_F);
	pump(60);
	sh("grim -t ppm - | wc -c");
	printf("%s\n", ok ? "alive" : "alive, but the case failed or the new window has no focus");
	fflush(stdout);
	return 0;
}
