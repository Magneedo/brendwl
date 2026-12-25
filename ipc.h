/*
 * dwl-ipc-unstable-v2: a bar gets the status as events, only what changed and
 * then a frame, and can switch the tags and the layout.
 */
#define IPCTEXT 4000 /* bytes, one message holds 4096 */

typedef struct {
	struct wl_list link;
	struct wl_resource *resource;
	Monitor *m; /* NULL when it is gone */
	/* last sent */
	struct { uint32_t state, clients, focused; } tag[TAGCOUNT];
	int selected, fullscreen, floating;
	const Layout *lt;
	char *title, *appid;
} IpcOutput;

static struct wl_list ipcoutputs;

static void
ipcrelease(struct wl_client *client, struct wl_resource *resource)
{
	wl_resource_destroy(resource);
}

static void
ipcsettags(struct wl_client *client, struct wl_resource *resource,
		uint32_t tags, uint32_t toggle)
{
	Monitor *m = ((IpcOutput *)wl_resource_get_user_data(resource))->m;

	tags &= TAGMASK;
	if (!m || !tags || tags == m->tagset[m->seltags])
		return;
	if (toggle)
		m->seltags ^= 1;
	m->tagset[m->seltags] = tags;
	if (m == selmon)
		focusclient(focustop(m), 1);
	arrange(m);
	printstatus();
}

static void
ipcsetclienttags(struct wl_client *client, struct wl_resource *resource,
		uint32_t and, uint32_t xor)
{
	Monitor *m = ((IpcOutput *)wl_resource_get_user_data(resource))->m;
	Client *c = m ? focustop(m) : NULL;
	uint32_t tags = c ? ((c->tags & and) ^ xor) & TAGMASK : 0;

	if (!tags || tags == c->tags)
		return;
	c->tags = tags;
	if (m == selmon)
		focusclient(focustop(m), 1);
	arrange(m);
	printstatus();
}

static void
ipcsetlayout(struct wl_client *client, struct wl_resource *resource, uint32_t i)
{
	Monitor *m = ((IpcOutput *)wl_resource_get_user_data(resource))->m;

	if (!m || i >= LENGTH(layouts) || m->lt == &layouts[i])
		return;
	m->lt = &layouts[i];
	arrange(m);
	printstatus();
}

static const struct zdwl_ipc_output_v2_interface ipcoutputimpl = {
	.release = ipcrelease,
	.set_tags = ipcsettags,
	.set_client_tags = ipcsetclienttags,
	.set_layout = ipcsetlayout,
};

static void
ipcoutputdestroy(struct wl_resource *resource)
{
	IpcOutput *o = wl_resource_get_user_data(resource);

	wl_list_remove(&o->link);
	free(o->title);
	free(o->appid);
	free(o);
	printstatus(); /* on standard output again */
}

static void
ipcgetoutput(struct wl_client *client, struct wl_resource *resource,
		uint32_t id, struct wl_resource *output)
{
	struct wlr_output *wlr_output = wlr_output_from_resource(output);
	IpcOutput *o = ecalloc(1, sizeof(*o));

	if (!(o->resource = wl_resource_create(client, &zdwl_ipc_output_v2_interface,
			wl_resource_get_version(resource), id))) {
		free(o);
		wl_client_post_no_memory(client);
		return;
	}
	wl_resource_set_implementation(o->resource, &ipcoutputimpl, o, ipcoutputdestroy);
	o->m = wlr_output ? wlr_output->data : NULL;
	/* No status looks like this, so the first one goes out whole */
	memset(o->tag, 0xff, sizeof(o->tag));
	o->selected = o->fullscreen = o->floating = -1;
	wl_list_insert(&ipcoutputs, &o->link);
	printstatus();
}

static const struct zdwl_ipc_manager_v2_interface ipcmanagerimpl = {
	.release = ipcrelease,
	.get_output = ipcgetoutput,
};

static void
ipcbind(struct wl_client *client, void *data, uint32_t version, uint32_t id)
{
	const Layout *l;
	struct wl_resource *resource = wl_resource_create(client,
			&zdwl_ipc_manager_v2_interface, version, id);

	if (!resource) {
		wl_client_post_no_memory(client);
		return;
	}
	wl_resource_set_implementation(resource, &ipcmanagerimpl, NULL, NULL);
	zdwl_ipc_manager_v2_send_tags(resource, TAGCOUNT);
	for (l = layouts; l < END(layouts); l++)
		zdwl_ipc_manager_v2_send_layout(resource, l->symbol);
}

static int
ipctext(IpcOutput *o, char **sent, const char *s,
		void (*send)(struct wl_resource *, const char *))
{
	size_t n = strnlen(s, IPCTEXT);

	while (n && (s[n] & 0xc0) == 0x80)
		n--; /* not in the middle of a character */
	if (*sent && !strncmp(*sent, s, n) && !(*sent)[n])
		return 0;
	free(*sent);
	if (!(*sent = strndup(s, n)))
		die("strndup:");
	send(o->resource, *sent);
	return 1;
}

static int
ipcserves(Monitor *m)
{
	IpcOutput *o;

	wl_list_for_each(o, &ipcoutputs, link) {
		if (o->m == m)
			return 1;
	}
	return 0;
}

static void
ipcstatus(IpcOutput *o)
{
	Client *c, *sel = focustop(o->m);
	uint32_t i, state, n, focused;
	int flag, changed = 0;

	for (i = 0; i < TAGCOUNT; i++) {
		state = o->m->tagset[o->m->seltags] >> i & 1;
		n = 0;
		wl_list_for_each(c, &clients, link) {
			if (c->mon != o->m || c->swallowedby || !(c->tags >> i & 1))
				continue;
			n++;
			if (c->isurgent)
				state |= ZDWL_IPC_OUTPUT_V2_TAG_STATE_URGENT;
		}
		focused = sel && sel->tags >> i & 1;
		if (state == o->tag[i].state && n == o->tag[i].clients && focused == o->tag[i].focused)
			continue;
		o->tag[i].state = state;
		o->tag[i].clients = n;
		o->tag[i].focused = focused;
		zdwl_ipc_output_v2_send_tag(o->resource, i, state, n, focused);
		changed = 1;
	}
	if (o->selected != (flag = o->m == selmon)) {
		zdwl_ipc_output_v2_send_active(o->resource, o->selected = flag);
		changed = 1;
	}
	if (o->lt != o->m->lt) {
		o->lt = o->m->lt;
		zdwl_ipc_output_v2_send_layout(o->resource, o->lt - layouts);
		zdwl_ipc_output_v2_send_layout_symbol(o->resource, o->lt->symbol);
		changed = 1;
	}
	changed |= ipctext(o, &o->title, sel ? client_get_title(sel) : "",
			zdwl_ipc_output_v2_send_title);
	changed |= ipctext(o, &o->appid, sel ? client_get_appid(sel) : "",
			zdwl_ipc_output_v2_send_appid);
	if (wl_resource_get_version(o->resource) >= ZDWL_IPC_OUTPUT_V2_FULLSCREEN_SINCE_VERSION) {
		if (o->fullscreen != (flag = sel && sel->isfullscreen)) {
			zdwl_ipc_output_v2_send_fullscreen(o->resource, o->fullscreen = flag);
			changed = 1;
		}
		if (o->floating != (flag = sel && sel->isfloating)) {
			zdwl_ipc_output_v2_send_floating(o->resource, o->floating = flag);
			changed = 1;
		}
	}
	if (changed)
		zdwl_ipc_output_v2_send_frame(o->resource);
}
