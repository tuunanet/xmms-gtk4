#include <glib.h>
#include <string.h>

#include "output_core.h"

#define DRAIN_TRAP_TIMEOUT_US (2 * G_TIME_SPAN_SECOND)

typedef struct
{
	gboolean fails;
} Sink;

static int sink_write(void *ctx, const char *buf, int len)
{
	(void) buf;
	return ((Sink *) ctx)->fails ? 0 : len;
}

static const OutputCoreOps ops = {
	.write_chunk = sink_write,
};

static gboolean run_drain(gboolean fails, gboolean threaded)
{
	Sink sink = { fails };
	output_core *core = output_core_new(&ops, &sink);
	OutputCoreFormat fmt;
	char data[64];
	gboolean drained;

	memset(data, 0, sizeof(data));
	output_core_format_set(&fmt, 0, 44100, 2, 176400,
			       OUTPUT_SAMPLE_S16, TRUE);
	output_core_set_formats(core, &fmt, &fmt, &fmt);
	g_assert_true(output_core_start(core, 4096, 0, 0, 100, FALSE,
					threaded));
	g_assert_true(output_core_write(core, data, sizeof(data)));
	drained = output_core_drain(core);
	output_core_stop(core);
	output_core_destroy(core);

	return drained;
}

static void test_drain_returns_when_write_fails(void)
{
	if (!g_test_subprocess())
	{
		g_test_trap_subprocess(NULL, DRAIN_TRAP_TIMEOUT_US, 0);
		g_test_trap_assert_passed();
		return;
	}

	g_assert_false(run_drain(TRUE, FALSE));
	g_assert_false(run_drain(TRUE, TRUE));
}

static void test_drain_reports_success(void)
{
	g_assert_true(run_drain(FALSE, FALSE));
	g_assert_true(run_drain(FALSE, TRUE));
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	g_test_add_func("/output-drain/returns-on-failed-write",
			test_drain_returns_when_write_fails);
	g_test_add_func("/output-drain/reports-success",
			test_drain_reports_success);

	return g_test_run();
}
