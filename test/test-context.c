/* PipeWire */
/* SPDX-FileCopyrightText: Copyright © 2019 Wim Taymans */
/* SPDX-License-Identifier: MIT */

#include "pwtest.h"

#include <spa/utils/string.h>
#include <spa/support/dbus.h>
#include <spa/support/cpu.h>

#include <pipewire/pipewire.h>
#include <pipewire/global.h>
#include "pipewire/private.h"

#define TEST_FUNC(a,b,func)	\
do {				\
	a.func = b.func;	\
	pwtest_ptr_eq(SPA_PTRDIFF(&a.func, &a), SPA_PTRDIFF(&b.func, &b)); \
} while(0)

PWTEST(context_abi)
{
	struct pw_context_events ev;
	struct {
		uint32_t version;
		void (*destroy) (void *data);
		void (*free) (void *data);
		void (*check_access) (void *data, struct pw_impl_client *client);
		void (*global_added) (void *data, struct pw_global *global);
		void (*global_removed) (void *data, struct pw_global *global);
		void (*driver_added) (void *data, struct pw_impl_node *node);
		void (*driver_removed) (void *data, struct pw_impl_node *node);
		void (*recalc_graph) (void *data);
	} test = { PW_VERSION_CONTEXT_EVENTS, NULL };

	pw_init(0, NULL);

	TEST_FUNC(ev, test, destroy);
	TEST_FUNC(ev, test, free);
	TEST_FUNC(ev, test, check_access);
	TEST_FUNC(ev, test, global_added);
	TEST_FUNC(ev, test, global_removed);
	TEST_FUNC(ev, test, driver_added);
	TEST_FUNC(ev, test, driver_removed);
	TEST_FUNC(ev, test, recalc_graph);

	pwtest_int_eq(PW_VERSION_CONTEXT_EVENTS, 2);
	pwtest_int_eq(sizeof(ev), sizeof(test));

	pw_deinit();

	return PWTEST_PASS;
}

static void context_destroy_error(void *data)
{
	pwtest_fail_if_reached();
}
static void context_free_error(void *data)
{
	pwtest_fail_if_reached();
}
static void context_check_access_error(void *data, struct pw_impl_client *client)
{
	pwtest_fail_if_reached();
}
static void context_global_added_error(void *data, struct pw_global *global)
{
	pwtest_fail_if_reached();
}
static void context_global_removed_error(void *data, struct pw_global *global)
{
	pwtest_fail_if_reached();
}
static void context_driver_added_error(void *data, struct pw_impl_node *node)
{
	pwtest_fail_if_reached();
}
static void context_driver_removed_error(void *data, struct pw_impl_node *node)
{
	pwtest_fail_if_reached();
}
static const struct pw_context_events context_events_error =
{
	PW_VERSION_CONTEXT_EVENTS,
	.destroy = context_destroy_error,
	.free = context_free_error,
	.check_access = context_check_access_error,
	.global_added = context_global_added_error,
	.global_removed = context_global_removed_error,
	.driver_added = context_driver_added_error,
	.driver_removed = context_driver_removed_error,
};

static int destroy_count = 0;
static void context_destroy_count(void *data)
{
	destroy_count++;
}
static int free_count = 0;
static void context_free_count(void *data)
{
	free_count++;
}
static int global_removed_count = 0;
static void context_global_removed_count(void *data, struct pw_global *global)
{
	global_removed_count++;
}
static int context_foreach_count = 0;
static int context_foreach(void *data, struct pw_global *global)
{
	context_foreach_count++;
	return 0;
}
static int context_foreach_error(void *data, struct pw_global *global)
{
	context_foreach_count++;
	return -1;
}
PWTEST(context_create)
{
	struct pw_main_loop *loop;
	struct pw_context *context;
	struct spa_hook listener = { { NULL }, };
	struct pw_context_events context_events = context_events_error;
	int res;

	pw_init(0, NULL);

	loop = pw_main_loop_new(NULL);
	pwtest_ptr_notnull(loop);

	context = pw_context_new(pw_main_loop_get_loop(loop),
			pw_properties_new(
				PW_KEY_CONFIG_NAME, "null",
				NULL), 12);
	pwtest_ptr_notnull(context);
	pw_context_add_listener(context, &listener, &context_events, context);

	/* check main loop */
	pwtest_ptr_eq(pw_context_get_main_loop(context), pw_main_loop_get_loop(loop));
	/* check user data */
	pwtest_ptr_notnull(pw_context_get_user_data(context));

	/* iterate globals */
	pwtest_int_eq(context_foreach_count, 0);
	res = pw_context_for_each_global(context, context_foreach, context);
	pwtest_int_eq(res, 0);
	pwtest_int_eq(context_foreach_count, 2);
	res = pw_context_for_each_global(context, context_foreach_error, context);
	pwtest_int_eq(res, -1);
	pwtest_int_eq(context_foreach_count, 3);

	/* check destroy */
	context_events.destroy = context_destroy_count;
	context_events.free = context_free_count;
	context_events.global_removed = context_global_removed_count;

	pwtest_int_eq(destroy_count, 0);
	pwtest_int_eq(free_count, 0);
	pwtest_int_eq(global_removed_count, 0);
	pw_context_destroy(context);
	pwtest_int_eq(destroy_count, 1);
	pwtest_int_eq(free_count, 1);
	pwtest_int_eq(global_removed_count, 2);
	pw_main_loop_destroy(loop);

	pw_deinit();

	return PWTEST_PASS;
}

PWTEST(context_properties)
{
	struct pw_main_loop *loop;
	struct pw_context *context;
	const struct pw_properties *props;
	struct spa_hook listener = { { NULL }, };
	struct pw_context_events context_events = context_events_error;
	struct spa_dict_item items[3];

	pw_init(0, NULL);

	loop = pw_main_loop_new(NULL);
	context = pw_context_new(pw_main_loop_get_loop(loop),
			pw_properties_new("foo", "bar",
					  "biz", "fuzz",
					  NULL),
			0);
	pwtest_ptr_notnull(context);
	pwtest_ptr_null(pw_context_get_user_data(context));
	pw_context_add_listener(context, &listener, &context_events, context);

	props = pw_context_get_properties(context);
	pwtest_ptr_notnull(props);
	pwtest_str_eq(pw_properties_get(props, "foo"), "bar");
	pwtest_str_eq(pw_properties_get(props, "biz"), "fuzz");
	pwtest_str_eq(pw_properties_get(props, "buzz"), NULL);

	/* remove foo */
	items[0] = SPA_DICT_ITEM_INIT("foo", NULL);
	/* change biz */
	items[1] = SPA_DICT_ITEM_INIT("biz", "buzz");
	/* add buzz */
	items[2] = SPA_DICT_ITEM_INIT("buzz", "frizz");
	pw_context_update_properties(context, &SPA_DICT_INIT(items, 3));

	pwtest_ptr_eq(props, pw_context_get_properties(context));
	pwtest_str_eq(pw_properties_get(props, "foo"), NULL);
	pwtest_str_eq(pw_properties_get(props, "biz"), "buzz");
	pwtest_str_eq(pw_properties_get(props, "buzz"), "frizz");

	spa_hook_remove(&listener);
	pw_context_destroy(context);
	pw_main_loop_destroy(loop);

	pw_deinit();

	return PWTEST_PASS;
}

PWTEST(context_support)
{
	static const char * const types[] = {
		SPA_TYPE_INTERFACE_DataSystem,
		SPA_TYPE_INTERFACE_DataLoop,
		SPA_TYPE_INTERFACE_System,
		SPA_TYPE_INTERFACE_Loop,
		SPA_TYPE_INTERFACE_LoopUtils,
		SPA_TYPE_INTERFACE_Log,
#ifdef HAVE_DBUS
		SPA_TYPE_INTERFACE_DBus,
#endif
		SPA_TYPE_INTERFACE_CPU
	};

	struct pw_main_loop *loop;
	struct pw_context *context;
	const struct spa_support *support;
	uint32_t n_support;
	size_t i;

	pw_init(0, NULL);

	loop = pw_main_loop_new(NULL);
	context = pw_context_new(pw_main_loop_get_loop(loop), NULL, 0);

	support = pw_context_get_support(context, &n_support);
	pwtest_ptr_notnull(support);
	pwtest_int_gt(n_support, 0U);

	for (i = 0; i < SPA_N_ELEMENTS(types); i++) {
		pwtest_ptr_notnull(spa_support_find(support, n_support, types[i]));
	}

	pw_context_destroy(context);
	pw_main_loop_destroy(loop);

	pw_deinit();

	return PWTEST_PASS;
}

static void destroy_test_node(struct pw_impl_node *node)
{
	node->info.state = PW_NODE_STATE_SUSPENDED;
	node->pending_state = PW_NODE_STATE_SUSPENDED;
	pw_impl_node_destroy(node);
}

PWTEST(context_node_force_quantum)
{
	struct pw_main_loop *loop;
	struct pw_context *context;
	struct pw_impl_node *node;
	struct spa_io_position *pos;
	struct pw_properties *props;

	pw_init(0, NULL);

	loop = pw_main_loop_new(NULL);
	context = pw_context_new(pw_main_loop_get_loop(loop), NULL, 0);
	pwtest_ptr_notnull(context);

	/* 1. Node created with force-quantum and force-rate seeds position directly */
	props = pw_properties_new(
			PW_KEY_NODE_NAME, "test-driver",
			PW_KEY_NODE_DRIVER, "true",
			PW_KEY_NODE_FORCE_QUANTUM, "512",
			PW_KEY_NODE_FORCE_RATE, "96000",
			NULL);
	node = pw_context_create_node(context, props, 0);
	pwtest_ptr_notnull(node);
	pos = &node->rt.target.activation->position;
	pwtest_int_eq(node->target_quantum, 512U);
	pwtest_bool_true(node->forced_quantum);
	pwtest_int_eq(pos->clock.duration, 512U);
	pwtest_int_eq(pos->clock.target_duration, 512U);
	pwtest_int_eq(node->target_rate.denom, 96000U);
	pwtest_bool_true(node->forced_rate);
	pwtest_int_eq(pos->clock.rate.denom, 96000U);
	pwtest_int_eq(pos->clock.target_rate.denom, 96000U);
	destroy_test_node(node);

	/* 2. Clamped to [clock_quantum_floor, clock_quantum_limit] */
	props = pw_properties_new(
			PW_KEY_NODE_NAME, "test-clamp-low",
			PW_KEY_NODE_FORCE_QUANTUM, "1",
			NULL);
	node = pw_context_create_node(context, props, 0);
	pwtest_ptr_notnull(node);
	pwtest_int_eq(node->target_quantum, context->settings.clock_quantum_floor);
	destroy_test_node(node);

	props = pw_properties_new(
			PW_KEY_NODE_NAME, "test-clamp-high",
			PW_KEY_NODE_FORCE_QUANTUM, "999999",
			NULL);
	node = pw_context_create_node(context, props, 0);
	pwtest_ptr_notnull(node);
	pwtest_int_eq(node->target_quantum, context->settings.clock_quantum_limit);
	destroy_test_node(node);

	/* 3. Property update while SUSPENDED seeds; while RUNNING leaves target untouched */
	props = pw_properties_new(
			PW_KEY_NODE_NAME, "test-update",
			PW_KEY_NODE_DRIVER, "true",
			NULL);
	node = pw_context_create_node(context, props, 0);
	pwtest_ptr_notnull(node);
	pos = &node->rt.target.activation->position;
	pwtest_int_eq(node->target_quantum, context->settings.clock_quantum);
	pwtest_bool_false(node->forced_quantum);

	node->info.state = PW_NODE_STATE_SUSPENDED;
	props = pw_properties_new(PW_KEY_NODE_FORCE_QUANTUM, "256", NULL);
	pw_impl_node_update_properties(node, &props->dict);
	pw_properties_free(props);
	pwtest_int_eq(node->target_quantum, 256U);
	pwtest_bool_true(node->forced_quantum);
	pwtest_int_eq(pos->clock.duration, 256U);
	pwtest_int_eq(pos->clock.target_duration, 256U);

	node->info.state = PW_NODE_STATE_RUNNING;
	props = pw_properties_new(PW_KEY_NODE_FORCE_QUANTUM, "128", NULL);
	pw_impl_node_update_properties(node, &props->dict);
	pw_properties_free(props);
	pwtest_int_eq(node->force_quantum, 128U);
	pwtest_int_eq(node->target_quantum, 256U);
	destroy_test_node(node);

	/* 4. Global clock.force-quantum and clock.force-rate take precedence */
	context->settings.clock_force_quantum = 256;
	context->settings.clock_force_rate = 44100;
	props = pw_properties_new(
			PW_KEY_NODE_NAME, "test-global",
			PW_KEY_NODE_FORCE_QUANTUM, "512",
			PW_KEY_NODE_FORCE_RATE, "96000",
			NULL);
	node = pw_context_create_node(context, props, 0);
	pwtest_ptr_notnull(node);
	pwtest_int_eq(node->target_quantum, 256U);
	pwtest_bool_false(node->forced_quantum);
	pwtest_int_eq(node->target_rate.denom, 44100U);
	pwtest_bool_false(node->forced_rate);
	destroy_test_node(node);

	pw_context_destroy(context);
	pw_main_loop_destroy(loop);

	pw_deinit();

	return PWTEST_PASS;
}

PWTEST_SUITE(context)
{
	pwtest_add(context_abi, PWTEST_NOARG);
	pwtest_add(context_create, PWTEST_NOARG);
	pwtest_add(context_properties, PWTEST_NOARG);
	pwtest_add(context_support, PWTEST_NOARG);
	pwtest_add(context_node_force_quantum, PWTEST_NOARG);

	return PWTEST_PASS;
}
