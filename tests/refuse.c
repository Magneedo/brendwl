/* refuse.so: a third of all frames is refused, as a busy display would */
#define _GNU_SOURCE
#define WLR_USE_UNSTABLE
#include <dlfcn.h>
#include <stdio.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_scene.h>
static int n, fails;
bool wlr_output_commit_state(struct wlr_output *o, const struct wlr_output_state *s)
{
	static bool (*r)(struct wlr_output *, const struct wlr_output_state *);
	if (!r)
		r = dlsym(RTLD_NEXT, "wlr_output_commit_state");
	if ((s->committed & WLR_OUTPUT_STATE_BUFFER) &&
	    !(s->committed & WLR_OUTPUT_STATE_ENABLED) && ++n > 5 && n % 3 == 0) {
		fails++;
		return false;
	}
	return r(o, s);
}
bool wlr_scene_output_commit(struct wlr_scene_output *so,
			     const struct wlr_scene_output_state_options *op)
{
	struct wlr_output_state s;
	bool ok = false;
	if (!wlr_scene_output_needs_frame(so))
		return true;
	wlr_output_state_init(&s);
	if (wlr_scene_output_build_state(so, &s, op))
		ok = wlr_output_commit_state(so->output, &s);
	wlr_output_state_finish(&s);
	return ok;
}
__attribute__((destructor)) static void end(void)
{
	if (n)
		fprintf(stderr, "refused %d\n", fails);
}
