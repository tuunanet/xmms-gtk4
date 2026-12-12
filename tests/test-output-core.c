#include <glib.h>
#include <string.h>

#include "output_core_internal.h"

typedef struct
{
	output_core *core;
	GByteArray *written;
	GString *log;
	int device_buffer;
	gboolean writable;
	gboolean reopen_ok;
	int reopen_calls;
	int process_calls;
	int close_calls;
	OutputCoreFormat effect_format;
} Fixture;

static void log_event(Fixture *f, const char *event)
{
	g_string_append(f->log, event);
	g_string_append_c(f->log, ' ');
}

static int fake_write_chunk(void *ctx, const char *buf, int len)
{
	Fixture *f = ctx;

	log_event(f, "write");
	g_byte_array_append(f->written, (const guint8 *) buf, len);
	return len;
}

static int fake_device_buffer_used(void *ctx)
{
	Fixture *f = ctx;

	return f->device_buffer;
}

static gboolean fake_wait_writable(void *ctx, int timeout_us)
{
	Fixture *f = ctx;

	(void) timeout_us;
	return f->writable;
}

static gboolean fake_reopen(void *ctx)
{
	Fixture *f = ctx;

	f->reopen_calls++;
	log_event(f, "reopen");
	return f->reopen_ok;
}

static void fake_after_drain(void *ctx)
{
	log_event(ctx, "drain");
}

static void fake_pause_begin(void *ctx)
{
	log_event(ctx, "pause");
}

static void fake_unpause(void *ctx)
{
	log_event(ctx, "unpause");
}

static void fake_flush_begin(void *ctx)
{
	log_event(ctx, "flush");
}

static void fake_close_device(void *ctx)
{
	Fixture *f = ctx;

	f->close_calls++;
	log_event(f, "close");
}

static const OutputCoreOps ops = {
	.write_chunk = fake_write_chunk,
	.device_buffer_used = fake_device_buffer_used,
	.wait_writable = fake_wait_writable,
	.reopen = fake_reopen,
	.after_drain = fake_after_drain,
	.pause_begin = fake_pause_begin,
	.unpause = fake_unpause,
	.flush_begin = fake_flush_begin,
	.close_device = fake_close_device,
};

static void fake_get_format(void *ctx, OutputCoreFormat *fmt)
{
	Fixture *f = ctx;

	*fmt = f->effect_format;
}

static int fake_process(void *ctx, gpointer *data, int len)
{
	Fixture *f = ctx;

	f->process_calls++;
	log_event(f, "process");
	if (len > 0)
		((guint8 *) *data)[0] ^= 0xff;
	return len;
}

static const OutputCoreEffectOps effects = {
	.get_format = fake_get_format,
	.process = fake_process,
};

static OutputCoreFormat fmt16(int rate, int channels)
{
	OutputCoreFormat f;

	memset(&f, 0, sizeof(f));
	f.platform_tag = 0;
	f.frequency = rate;
	f.channels = channels;
	f.bps = rate * channels * 2;
	f.kind = OUTPUT_SAMPLE_S16;
	f.native_endian = TRUE;

	return f;
}

static Fixture *fixture_new(void)
{
	Fixture *f = g_new0(Fixture, 1);

	f->written = g_byte_array_new();
	f->log = g_string_new(NULL);
	f->writable = TRUE;
	f->reopen_ok = TRUE;
	f->core = output_core_new(&ops, f);
	output_core_set_effects(f->core, &effects, f);
	return f;
}

static void fixture_start(Fixture *f, int buffer_size, int prebuffer_size,
			  int reserve, int chunk_size, gboolean realtime)
{
	OutputCoreFormat in = fmt16(44100, 2);

	f->effect_format = in;
	output_core_set_formats(f->core, &in, &in, &in);
	g_assert_true(output_core_start(f->core, buffer_size, prebuffer_size,
					reserve, chunk_size, realtime, FALSE));
}

static void fixture_free(Fixture *f)
{
	output_core_stop(f->core);
	output_core_destroy(f->core);
	g_byte_array_free(f->written, TRUE);
	g_string_free(f->log, TRUE);
	g_free(f);
}

static void drain(Fixture *f)
{
	int guard = 0;

	while (output_core_used(f->core) > 0 && guard++ < 1000)
		output_core_pump_once(f->core);
}

static void test_written_time(void)
{
	Fixture *f = fixture_new();
	char data[176400];

	memset(data, 0, sizeof(data));
	fixture_start(f, 200000, 1000, 0, 8192, FALSE);

	g_assert_cmpint(output_core_written_time(f->core), ==, 0);
	g_assert_true(output_core_write(f->core, data, sizeof(data)));
	g_assert_cmpint(output_core_written_time(f->core), ==, 1000);

	fixture_free(f);
}

static void test_output_time(void)
{
	Fixture *f = fixture_new();

	fixture_start(f, 4096, 1024, 0, 512, FALSE);
	output_core_flush_apply(f->core, 500, 0, FALSE, FALSE);
	f->core->output_bytes = 2 * 176400;
	f->device_buffer = 176400;

	g_assert_cmpint(output_core_output_time(f->core), ==, 1500);

	f->device_buffer = 176400 * 2;
	g_assert_cmpint(output_core_output_time(f->core), ==, 500);

	fixture_free(f);
}

static void test_format_change_accounting(void)
{
	Fixture *f = fixture_new();

	fixture_start(f, 4096, 1024, 0, 512, FALSE);
	f->core->output_bytes = 176400;
	output_core_note_format_change(f->core);

	g_assert_cmpint(output_core_output_time_offset(f->core), ==, 1000);
	g_assert_cmpuint(output_core_output_bytes(f->core), ==, 0);

	fixture_free(f);
}

static void test_ring_used_free_and_wrap(void)
{
	Fixture *f = fixture_new();
	char data[100];

	memset(data, 0, sizeof(data));
	fixture_start(f, 100, 0, 0, 1000, FALSE);
	output_core_set_prebuffer(f->core, FALSE);

	g_assert_cmpint(output_core_used(f->core), ==, 0);
	g_assert_cmpint(output_core_free(f->core), ==, 99);

	output_core_write(f->core, data, 70);
	g_assert_cmpint(output_core_used(f->core), ==, 70);
	g_assert_cmpint(output_core_free(f->core), ==, 29);
	g_assert_cmpint(output_core_playing(f->core), ==, TRUE);

	drain(f);
	g_assert_cmpint(output_core_used(f->core), ==, 0);
	g_assert_cmpuint(output_core_output_bytes(f->core), ==, 70);

	output_core_write(f->core, data, 60);
	g_assert_cmpint(output_core_used(f->core), ==, 60);
	g_assert_cmpint(output_core_free(f->core), ==, 39);

	drain(f);
	g_assert_cmpint(output_core_used(f->core), ==, 0);
	g_assert_cmpuint(output_core_output_bytes(f->core), ==, 130);

	fixture_free(f);
}

static void test_ring_reserve(void)
{
	Fixture *f = fixture_new();

	fixture_start(f, 100, 50, 10, 10, FALSE);
	output_core_set_prebuffer(f->core, FALSE);

	g_assert_cmpint(output_core_free(f->core), ==, 89);

	fixture_free(f);
}

static void test_remove_prebuffer(void)
{
	Fixture *f = fixture_new();

	fixture_start(f, 100, 50, 0, 10, FALSE);

	g_assert_true(output_core_is_prebuffering(f->core));
	output_core_free(f->core);
	g_assert_true(output_core_is_prebuffering(f->core));
	output_core_free(f->core);
	g_assert_false(output_core_is_prebuffering(f->core));

	fixture_free(f);
}

static void test_prebuffer_gates_writes(void)
{
	Fixture *f = fixture_new();
	char data[60];

	memset(data, 0, sizeof(data));
	fixture_start(f, 100, 50, 0, 10, FALSE);

	output_core_write(f->core, data, 40);
	g_assert_false(output_core_pump_once(f->core));
	g_assert_cmpuint(f->written->len, ==, 0);
	g_assert_true(output_core_is_prebuffering(f->core));

	output_core_write(f->core, data, 20);
	g_assert_true(output_core_pump_once(f->core));
	g_assert_cmpuint(f->written->len, ==, 10);
	g_assert_false(output_core_is_prebuffering(f->core));

	fixture_free(f);
}

static void test_write_and_drain(void)
{
	Fixture *f = fixture_new();
	char data[250];

	memset(data, 0, sizeof(data));
	fixture_start(f, 4096, 0, 0, 100, FALSE);

	output_core_write(f->core, data, sizeof(data));

	g_assert_true(output_core_pump_once(f->core));
	g_assert_cmpuint(f->written->len, ==, 100);
	g_assert_cmpint(output_core_used(f->core), ==, 150);

	g_assert_true(output_core_pump_once(f->core));
	g_assert_cmpuint(f->written->len, ==, 200);

	g_assert_true(output_core_pump_once(f->core));
	g_assert_cmpuint(f->written->len, ==, 250);
	g_assert_cmpint(output_core_used(f->core), ==, 0);
	g_assert_cmpuint(output_core_output_bytes(f->core), ==, 250);
	g_assert_cmpstr(f->log->str, ==,
			"process write write write drain ");

	fixture_free(f);
}

static void test_pause_and_unpause(void)
{
	Fixture *f = fixture_new();
	char data[100];

	memset(data, 0, sizeof(data));
	fixture_start(f, 4096, 0, 0, 100, FALSE);

	output_core_write(f->core, data, sizeof(data));
	drain(f);
	g_assert_cmpuint(f->written->len, ==, 100);
	g_string_truncate(f->log, 0);

	output_core_pause(f->core, TRUE);
	output_core_write(f->core, data, sizeof(data));
	g_assert_true(output_core_pump_once(f->core));
	g_assert_cmpuint(f->written->len, ==, 100);
	g_assert_true(output_core_is_paused(f->core));
	{
		gboolean paused_last =
			g_str_has_suffix(f->log->str, "pause ");

		g_assert_true(paused_last);
	}

	output_core_pause(f->core, FALSE);
	g_assert_true(output_core_pump_once(f->core));
	g_assert_false(output_core_is_paused(f->core));
	g_assert_cmpuint(f->written->len, ==, 200);

	fixture_free(f);
}

static void test_flush(void)
{
	Fixture *f = fixture_new();
	char data[100];

	memset(data, 0, sizeof(data));
	fixture_start(f, 4096, 0, 0, 100, FALSE);

	output_core_write(f->core, data, sizeof(data));
	output_core_flush(f->core, 500, TRUE, TRUE, TRUE);
	g_assert_true(output_core_flush_pending(f->core));

	g_assert_true(output_core_pump_once(f->core));
	g_assert_false(output_core_flush_pending(f->core));
	g_assert_cmpint(output_core_used(f->core), ==, 0);
	g_assert_cmpint(output_core_written_time(f->core), ==, 500);
	g_assert_cmpint(output_core_output_time_offset(f->core), ==, 500);
	{
		gboolean flushed_first =
			g_str_has_prefix(f->log->str, "process flush ");

		g_assert_true(flushed_first);
	}

	output_core_write(f->core, data, sizeof(data));
	output_core_flush(f->core, 250, FALSE, TRUE, FALSE);
	g_assert_false(output_core_flush_pending(f->core));
	g_assert_cmpint(output_core_used(f->core), ==, 0);
	g_assert_cmpint(output_core_output_time_offset(f->core), ==, 250);

	fixture_free(f);
}

static void test_reopen_before_process(void)
{
	Fixture *f = fixture_new();
	char data[100];

	memset(data, 0, sizeof(data));
	fixture_start(f, 4096, 0, 0, 100, FALSE);
	f->effect_format = fmt16(22050, 2);

	output_core_write(f->core, data, sizeof(data));

	g_assert_cmpint(f->reopen_calls, ==, 1);
	g_assert_cmpint(f->process_calls, ==, 1);
	g_assert_cmpstr(f->log->str, ==, "reopen process ");

	drain(f);
	g_assert_cmpstr(f->log->str, ==, "reopen process write drain ");

	fixture_free(f);
}

static void test_reopen_failure_stops_writing(void)
{
	Fixture *f = fixture_new();
	char data[100];

	memset(data, 0, sizeof(data));
	fixture_start(f, 4096, 0, 0, 100, FALSE);
	f->effect_format = fmt16(22050, 2);
	f->reopen_ok = FALSE;

	g_assert_false(output_core_write(f->core, data, sizeof(data)));
	g_assert_false(output_core_is_going(f->core));
	g_assert_cmpint(output_core_used(f->core), ==, 0);

	fixture_free(f);
}

static void test_start_returns_success_and_stop_closes(void)
{
	Fixture *f = fixture_new();

	fixture_start(f, 4096, 0, 0, 100, FALSE);
	output_core_stop(f->core);
	g_assert_cmpint(f->close_calls, ==, 1);
	{
		gboolean closed_last =
			g_str_has_suffix(f->log->str, "close ");

		g_assert_true(closed_last);
	}

	fixture_free(f);
}

static void test_realtime_write(void)
{
	Fixture *f = fixture_new();
	char data[100];

	memset(data, 0, sizeof(data));
	fixture_start(f, 4096, 1024, 0, 512, TRUE);

	g_assert_true(output_core_write(f->core, data, sizeof(data)));
	g_assert_cmpint(f->process_calls, ==, 1);
	g_assert_cmpint(f->reopen_calls, ==, 0);
	g_assert_cmpuint(f->written->len, ==, sizeof(data));
	g_assert_cmpint(output_core_used(f->core), ==, 0);
	g_assert_cmpuint(output_core_output_bytes(f->core), ==, sizeof(data));

	fixture_free(f);
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	g_test_add_func("/output-core/written-time", test_written_time);
	g_test_add_func("/output-core/output-time", test_output_time);
	g_test_add_func("/output-core/format-change-accounting",
			test_format_change_accounting);
	g_test_add_func("/output-core/ring-used-free-and-wrap",
			test_ring_used_free_and_wrap);
	g_test_add_func("/output-core/ring-reserve", test_ring_reserve);
	g_test_add_func("/output-core/remove-pre-buffer", test_remove_prebuffer);
	g_test_add_func("/output-core/prebuffer-gates-writes",
			test_prebuffer_gates_writes);
	g_test_add_func("/output-core/write-and-drain", test_write_and_drain);
	g_test_add_func("/output-core/pause-and-unpause",
			test_pause_and_unpause);
	g_test_add_func("/output-core/flush", test_flush);
	g_test_add_func("/output-core/reopen-before-process",
			test_reopen_before_process);
	g_test_add_func("/output-core/reopen-failure-stops-writing",
			test_reopen_failure_stops_writing);
	g_test_add_func("/output-core/start-stop-contract",
			test_start_returns_success_and_stop_closes);
	g_test_add_func("/output-core/realtime-write", test_realtime_write);

	return g_test_run();
}
