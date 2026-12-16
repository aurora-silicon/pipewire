/* PipeWire */
/* SPDX-FileCopyrightText: Copyright © 2026 Aurora Silicon */
/* SPDX-License-Identifier: MIT */

/* A NULL buffer passed to spa_filter_graph_process() must not leave the plugin
 * connected to the previous cycle's buffer: module-filter-chain passes NULL
 * when a stream has no buffer, and the old one may have been freed. */

#include "pwtest.h"

#include <pipewire/pipewire.h>
#include <spa/filter-graph/filter-graph.h>
#include <spa/param/audio/raw.h>
#include <spa/utils/dict.h>

#define N_SAMPLES 256

static void fill(float *buf, float v)
{
	for (int i = 0; i < N_SAMPLES; i++)
		buf[i] = v;
}

static void check_all(const float *buf, float v)
{
	for (int i = 0; i < N_SAMPLES; i++)
		pwtest_double_eq(buf[i], v);
}

static void process(struct spa_filter_graph *graph, const float *in, float *out)
{
	const void *ins[1] = { in };
	void *outs[1] = { out };
	pwtest_int_eq(spa_filter_graph_process(graph, ins, outs, N_SAMPLES), 0);
}

static void check_null_buffers(const char *graph_json)
{
	struct pw_main_loop *ml;
	struct pw_context *context;
	struct pw_properties *props;
	struct spa_handle *handle;
	struct spa_filter_graph *graph = NULL;
	static float a[N_SAMPLES], b[N_SAMPLES], out1[N_SAMPLES], out2[N_SAMPLES];

	pw_init(0, NULL);
	ml = pw_main_loop_new(NULL);
	pwtest_ptr_notnull(ml);
	context = pw_context_new(pw_main_loop_get_loop(ml),
			pw_properties_new(PW_KEY_CONFIG_NAME, "null", NULL), 0);
	pwtest_ptr_notnull(context);

	props = pw_properties_new(
			SPA_KEY_LIBRARY_NAME, "filter-graph/libspa-filter-graph",
			"clock.quantum-limit", "256",
			"filter-graph.n_inputs", "1",
			"filter-graph.n_outputs", "1",
			"filter.graph", graph_json,
			NULL);
	handle = pw_context_load_spa_handle(context, "filter.graph", &props->dict);
	pw_properties_free(props);
	pwtest_ptr_notnull(handle);
	pwtest_neg_errno_ok(spa_handle_get_interface(handle,
				SPA_TYPE_INTERFACE_FilterGraph, (void **)&graph));
	pwtest_neg_errno_ok(spa_filter_graph_activate(graph,
				&SPA_DICT_ITEMS(SPA_DICT_ITEM(SPA_KEY_AUDIO_RATE, "48000"))));

	fill(a, 1.0f);
	fill(b, 2.0f);
	process(graph, a, out1);
	check_all(out1, 1.0f);

	/* no input buffer: the plugin reads silence, not a */
	fill(out2, -1.0f);
	process(graph, NULL, out2);
	check_all(out2, 0.0f);

	/* no output buffer: the plugin does not write to out2 */
	process(graph, b, NULL);
	check_all(out2, 0.0f);

	pwtest_neg_errno_ok(spa_filter_graph_deactivate(graph));
	pw_unload_spa_handle(handle);
	pw_context_destroy(context);
	pw_main_loop_destroy(ml);
	pw_deinit();
}

/* a plugin without NULL support gets the silence and discard buffers */
PWTEST(filter_graph_null_buffers_silence)
{
	check_null_buffers("{ nodes = [ { type = ladspa name = copy label = copy "
			"plugin = \"" PROCESS_PLUGIN "\" } ] }");
	return PWTEST_PASS;
}

/* a plugin with NULL support gets NULL */
PWTEST(filter_graph_null_buffers_null)
{
	check_null_buffers("{ nodes = [ { type = builtin name = mix label = mixer } ] "
			"inputs = [ \"mix:In 1\" ] outputs = [ \"mix:Out\" ] }");
	return PWTEST_PASS;
}

PWTEST_SUITE(filter_graph_process)
{
	pwtest_add(filter_graph_null_buffers_silence, PWTEST_NOARG);
	pwtest_add(filter_graph_null_buffers_null, PWTEST_NOARG);

	return PWTEST_PASS;
}
