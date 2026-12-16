/* PipeWire */
/* SPDX-FileCopyrightText: Copyright © 2026 Aurora Silicon */
/* SPDX-License-Identifier: MIT */

/* A LADSPA plugin for test-filter-graph-process: copies In to Out and, like
 * most plugins, does not accept NULL ports. */

#include <stdlib.h>
#include <string.h>

#include "ladspa.h"

struct copy {
	LADSPA_Data *in, *out;
};

static LADSPA_Handle copy_instantiate(const LADSPA_Descriptor *d, unsigned long rate)
{
	return calloc(1, sizeof(struct copy));
}

static void copy_connect(LADSPA_Handle h, unsigned long port, LADSPA_Data *data)
{
	struct copy *c = h;
	if (port == 0)
		c->in = data;
	else
		c->out = data;
}

static void copy_run(LADSPA_Handle h, unsigned long n_samples)
{
	struct copy *c = h;
	memcpy(c->out, c->in, n_samples * sizeof(LADSPA_Data));
}

static void copy_cleanup(LADSPA_Handle h)
{
	free(h);
}

static const LADSPA_PortDescriptor copy_port_desc[] = {
	LADSPA_PORT_INPUT | LADSPA_PORT_AUDIO,
	LADSPA_PORT_OUTPUT | LADSPA_PORT_AUDIO,
};
static const char * const copy_port_names[] = { "In", "Out" };
static const LADSPA_PortRangeHint copy_port_hints[] = { { 0, 0, 0 }, { 0, 0, 0 } };

static const LADSPA_Descriptor copy_desc = {
	.UniqueID = 0x7e58,
	.Label = "copy",
	.Name = "Copy In to Out",
	.Maker = "PipeWire test",
	.Copyright = "MIT",
	.PortCount = 2,
	.PortDescriptors = copy_port_desc,
	.PortNames = copy_port_names,
	.PortRangeHints = copy_port_hints,
	.instantiate = copy_instantiate,
	.connect_port = copy_connect,
	.run = copy_run,
	.cleanup = copy_cleanup,
};

__attribute__((visibility("default")))
const LADSPA_Descriptor *ladspa_descriptor(unsigned long index)
{
	return index == 0 ? &copy_desc : NULL;
}
