/* imt: input method relay test. Text fields live on par.c's connection, the input method on its
 * own. */
#define main session_main
#include "session.c"
#undef main
#include "input-method-unstable-v2-client.h"
#include "text-input-unstable-v3-client.h"
static struct zwp_text_input_manager_v3 *tim;
typedef struct {
	struct wl_display *d;
	struct wl_compositor *comp;
	struct wl_shm *shm;
	struct wl_seat *seat;
	struct zwp_input_method_manager_v2 *m;
	struct zwp_virtual_keyboard_manager_v1 *vkm;
	struct zwp_virtual_keyboard_v1 *vk;
	struct zwp_input_method_v2 *im;
	struct zwp_input_method_keyboard_grab_v2 *g;
	struct zwp_input_popup_surface_v2 *p;
	struct wl_surface *ps;
	struct wl_buffer *pb;
	uint32_t serial;
	char n;
} Im;
/* ---- text field side ---- */
static void tie(void *d, struct zwp_text_input_v3 *t, struct wl_surface *s)
{
	const char *k;
	Win *w = of(s, &k);
	printf("  ti%s enter %s %d\n", (char *)d, k, w ? w->id : -1);
}
static void til(void *d, struct zwp_text_input_v3 *t, struct wl_surface *s)
{
	const char *k;
	Win *w = of(s, &k);
	printf("  ti%s leave %s %d\n", (char *)d, k, w ? w->id : -1);
}
static void tip(void *d, struct zwp_text_input_v3 *t, const char *s, int32_t a, int32_t b)
{
	printf("  ti%s preedit '%s' %d %d\n", (char *)d, s ? s : "(null)", a, b);
}
static void tics(void *d, struct zwp_text_input_v3 *t, const char *s)
{
	printf("  ti%s commit '%s'\n", (char *)d, s ? s : "(null)");
}
static void tid(void *d, struct zwp_text_input_v3 *t, uint32_t a, uint32_t b)
{
	printf("  ti%s delete %u %u\n", (char *)d, a, b);
}
static void tido(void *d, struct zwp_text_input_v3 *t, uint32_t s)
{
	printf("  ti%s done %u\n", (char *)d, s);
}
static const struct zwp_text_input_v3_listener til_ = {tie, til, tip, tics, tid, tido};
/* ---- input method side ---- */
#define P(...)                                   \
	do {                                     \
		printf("  im%c ", ((Im *)d)->n); \
		printf(__VA_ARGS__);             \
	} while (0)
static void ia(void *d, struct zwp_input_method_v2 *i)
{
	P("activate\n");
}
static void ide(void *d, struct zwp_input_method_v2 *i)
{
	P("deactivate\n");
}
static void ist(void *d, struct zwp_input_method_v2 *i, const char *t, uint32_t c, uint32_t a)
{
	P("surrounding '%s' %u %u\n", t, c, a);
}
static void icc(void *d, struct zwp_input_method_v2 *i, uint32_t c)
{
	P("cause %u\n", c);
}
static void ict(void *d, struct zwp_input_method_v2 *i, uint32_t h, uint32_t p)
{
	P("content %u %u\n", h, p);
}
static void ido(void *d, struct zwp_input_method_v2 *i)
{
	((Im *)d)->serial++;
	P("done\n");
}
static void iu(void *d, struct zwp_input_method_v2 *i)
{
	P("unavailable\n");
}
static const struct zwp_input_method_v2_listener il = {ia, ide, ist, icc, ict, ido, iu};
static void gk(void *d, struct zwp_input_method_keyboard_grab_v2 *g, uint32_t f, int32_t fd,
	       uint32_t sz)
{
	P("grab keymap %u %u\n", f, sz);
	close(fd);
}
static void gke(void *d, struct zwp_input_method_keyboard_grab_v2 *g, uint32_t s, uint32_t t,
		uint32_t k, uint32_t st)
{
	P("grab key %u %u\n", k, st);
}
static void gm(void *d, struct zwp_input_method_keyboard_grab_v2 *g, uint32_t s, uint32_t a,
	       uint32_t b, uint32_t c, uint32_t gr)
{
	P("grab mods %x %x %x %u\n", a, b, c, gr);
}
static void gr_(void *d, struct zwp_input_method_keyboard_grab_v2 *g, int32_t r, int32_t dl)
{
	P("grab repeat %d %d\n", r, dl);
}
static const struct zwp_input_method_keyboard_grab_v2_listener gl = {gk, gke, gm, gr_};
static void pr(void *d, struct zwp_input_popup_surface_v2 *p, int32_t x, int32_t y, int32_t w,
	       int32_t h)
{
	P("popup rect %d,%d %dx%d\n", x, y, w, h);
}
static const struct zwp_input_popup_surface_v2_listener prl = {pr};
static void ig(void *d, struct wl_registry *r, uint32_t n, const char *i, uint32_t v)
{
	Im *m = d;
	if (!strcmp(i, "wl_compositor"))
		m->comp = wl_registry_bind(r, n, &wl_compositor_interface, 4);
	else if (!strcmp(i, "wl_shm"))
		m->shm = wl_registry_bind(r, n, &wl_shm_interface, 1);
	else if (!strcmp(i, "wl_seat"))
		m->seat = wl_registry_bind(r, n, &wl_seat_interface, 5);
	else if (!strcmp(i, "zwp_input_method_manager_v2"))
		m->m = wl_registry_bind(r, n, &zwp_input_method_manager_v2_interface, 1);
	else if (!strcmp(i, "zwp_virtual_keyboard_manager_v1"))
		m->vkm = wl_registry_bind(r, n, &zwp_virtual_keyboard_manager_v1_interface, 1);
}
static const struct wl_registry_listener irl = {ig, globrm};
static Im *all[4];
static int nall;
static void imstart(Im *m, char n)
{
	memset(m, 0, sizeof *m);
	m->n = n;
	m->d = wl_display_connect(NULL);
	wl_registry_add_listener(wl_display_get_registry(m->d), &irl, m);
	wl_display_roundtrip(m->d);
	m->im = zwp_input_method_manager_v2_get_input_method(m->m, m->seat);
	zwp_input_method_v2_add_listener(m->im, &il, m);
	wl_display_roundtrip(m->d);
	all[nall++] = m;
}
static void settle(void)
{
	for (int k = 0; k < 4; k++) {
		pump(12);
		for (int i = 0; i < nall; i++)
			if (all[i]->d) {
				wl_display_roundtrip(all[i]->d);
				if (wl_display_get_error(all[i]->d)) {
					printf("IM PROTOCOL ERROR\n");
					exit(5);
				}
			}
	}
}
static void say(const char *s)
{
	settle();
	check(s);
	settle();
}
static void popbuf(Im *m, int w, int h)
{
	struct wl_shm *o = shm;
	if (!m->ps) {
		m->ps = wl_compositor_create_surface(m->comp);
		m->p = zwp_input_method_v2_get_input_popup_surface(m->im, m->ps);
		zwp_input_popup_surface_v2_add_listener(m->p, &prl, m);
	}
	shm = m->shm;
	m->pb = buf(w, h, 0xe0e040, NULL);
	shm = o;
	wl_surface_attach(m->ps, m->pb, 0, 0);
	wl_surface_damage_buffer(m->ps, 0, 0, w, h);
	wl_surface_commit(m->ps);
	wl_display_roundtrip(m->d);
}
static void popend(Im *m)
{
	zwp_input_popup_surface_v2_destroy(m->p);
	wl_surface_destroy(m->ps);
	wl_buffer_destroy(m->pb);
	m->p = NULL;
	m->ps = NULL;
	wl_display_roundtrip(m->d);
}
static void on(struct zwp_text_input_v3 *t, int x, int y, const char *txt)
{
	zwp_text_input_v3_enable(t);
	zwp_text_input_v3_set_surrounding_text(t, txt, 2, 1);
	zwp_text_input_v3_set_content_type(t, 1, 4);
	zwp_text_input_v3_set_text_change_cause(t, 1);
	zwp_text_input_v3_set_cursor_rectangle(t, x, y, 2, 18);
	zwp_text_input_v3_commit(t);
}
static void rect(struct zwp_text_input_v3 *t, int x, int y)
{
	zwp_text_input_v3_set_cursor_rectangle(t, x, y, 2, 18);
	zwp_text_input_v3_commit(t);
}
static void tig(void *d, struct wl_registry *r, uint32_t n, const char *i, uint32_t v)
{
	if (!strcmp(i, "zwp_text_input_manager_v3"))
		tim = wl_registry_bind(r, n, &zwp_text_input_manager_v3_interface, 1);
}
static const struct wl_registry_listener tirl = {tig, globrm};
int main(int argc, char **argv)
{
	Win *a, *b, *l;
	struct zwp_text_input_v3 *t1, *t2;
	Im A, B;
	shotdir = getenv("SHOTS");
	setup();
	wl_registry_add_listener(wl_display_get_registry(dpy), &tirl, NULL);
	wl_display_roundtrip(dpy);
	key(LOGO, KEY_COMMA);
	mv(300, 300);
	a = top("plain", NULL, 0);
	say("window a");
	b = top("plain2", NULL, 1);
	say("window b (shadow margins)");
	t1 = zwp_text_input_manager_v3_get_text_input(tim, seat);
	zwp_text_input_v3_add_listener(t1, &til_, "1");
	say("text input 1, no input method");
	on(t1, 5, 5, "early");
	say("enabled without input method");
	imstart(&A, 'A');
	say("input method appears");
	on(t1, 40, 60, "hello");
	say("enabled");
	imstart(&B, 'B');
	say("second input method");
	zwp_input_method_v2_destroy(B.im);
	wl_display_disconnect(B.d);
	B.d = NULL;
	say("second gone");
	zwp_input_method_v2_set_preedit_string(A.im, "nih", 0, 3);
	zwp_input_method_v2_commit(A.im, A.serial);
	say("preedit");
	zwp_input_method_v2_delete_surrounding_text(A.im, 1, 2);
	zwp_input_method_v2_commit_string(A.im, "ni");
	zwp_input_method_v2_commit(A.im, A.serial);
	say("commit string");
	zwp_input_method_v2_commit(A.im, A.serial);
	say("empty commit");
	popbuf(&A, 160, 60);
	say("popup");
	rect(t1, 200, 300);
	say("popup follows");
	rect(t1, 1200, 680);
	say("popup at the corner");
	rect(t1, -300, -200);
	say("popup at a negative place");
	popbuf(&A, 300, 500);
	say("popup grows");
	rect(t1, 100, 500);
	say("tall popup");
	A.g = zwp_input_method_v2_grab_keyboard(A.im);
	zwp_input_method_keyboard_grab_v2_add_listener(A.g, &gl, &A);
	say("keyboard grabbed");
	key(0, KEY_A);
	say("virtual key while grabbed");
	zwp_input_method_keyboard_grab_v2_release(A.g);
	say("grab released");
	{
		struct xkb_context *xc = xkb_context_new(0);
		struct xkb_keymap *km = xkb_keymap_new_from_names(xc, NULL, 0);
		char *str = xkb_keymap_get_as_string(km, XKB_KEYMAP_FORMAT_TEXT_V1);
		size_t n = strlen(str) + 1;
		int fd = memfd_create("k", 0);
		if (write(fd, str, n) < 0)
			exit(3);
		A.vk = zwp_virtual_keyboard_manager_v1_create_virtual_keyboard(A.vkm, A.seat);
		zwp_virtual_keyboard_v1_keymap(A.vk, 1, fd, n);
		A.g = zwp_input_method_v2_grab_keyboard(A.im);
		zwp_input_method_keyboard_grab_v2_add_listener(A.g, &gl, &A);
		wl_display_roundtrip(A.d);
		zwp_virtual_keyboard_v1_key(A.vk, now(), KEY_B, 1);
		zwp_virtual_keyboard_v1_key(A.vk, now(), KEY_B, 0);
		wl_display_roundtrip(A.d);
		say("input method types through its own keyboard");
		zwp_input_method_keyboard_grab_v2_release(A.g);
		zwp_virtual_keyboard_v1_destroy(A.vk);
		say("its keyboard is gone");
	}
	key(LOGO, KEY_J);
	say("focus the other window");
	on(t1, 30, 30, "again");
	say("enabled there");
	t2 = zwp_text_input_manager_v3_get_text_input(tim, seat);
	zwp_text_input_v3_add_listener(t2, &til_, "2");
	on(t2, 60, 60, "second");
	say("two text inputs");
	zwp_text_input_v3_disable(t1);
	zwp_text_input_v3_commit(t1);
	say("first off");
	zwp_text_input_v3_disable(t2);
	zwp_text_input_v3_commit(t2);
	say("both off");
	on(t2, 90, 90, "on");
	say("second on");
	key(LOGO, KEY_2);
	say("empty tag");
	key(LOGO, KEY_1);
	say("back");
	on(t2, 90, 90, "on");
	say("on again");
	key(LOGO, KEY_F);
	say("fullscreen");
	rect(t2, 700, 400);
	say("popup over fullscreen");
	key(LOGO, KEY_F);
	say("not fullscreen");
	key(LOGO | SHIFT, KEY_DOT);
	say("window sent to the other screen");
	on(t2, 10, 10, "o");
	say("typing on the other screen");
	key(LOGO, KEY_COMMA);
	say("focus first screen");
	l = lay(2, 13, 30, 1, 0);
	say("launcher layer");
	on(t1, 80, 10, "run");
	say("typing in the launcher");
	popend(&A);
	say("popup gone");
	popbuf(&A, 90, 40);
	say("new popup");
	end(l);
	say("launcher closed");
	zwp_text_input_v3_destroy(t2);
	say("second text input gone");
	on(t1, 20, 20, "x");
	say("first on");
	sh("wlr-randr --output HEADLESS-1 --scale 1.5");
	say("scaled");
	rect(t1, 25, 25);
	say("popup on scaled");
	{
		Win *z = kf;
		if (z)
			end(z);
	}
	say("focused window closed");
	on(t1, 20, 20, "x");
	say("first on 2");
	zwp_input_method_v2_destroy(A.im);
	say("input method destroyed");
	wl_display_disconnect(A.d);
	A.d = NULL;
	say("input method client gone");
	imstart(&A, 'A');
	on(t1, 33, 33, "x");
	popbuf(&A, 100, 50);
	say("input method back");
	wl_display_disconnect(A.d);
	A.d = NULL;
	say("input method killed with popup up");
	if (a->s)
		end(a);
	if (b->s)
		end(b);
	say("all closed");
	printf("done\n");
	fflush(stdout);
	return 0;
}
