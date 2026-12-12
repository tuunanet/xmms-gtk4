#ifndef OUTPUT_CORE_INTERNAL_H
#define OUTPUT_CORE_INTERNAL_H

#include <pthread.h>

#include "output_core.h"

struct output_core
{
	const OutputCoreOps *ops;
	void *ctx;
	const OutputCoreEffectOps *effects;
	void *effect_ctx;

	char *buffer;
	int buffer_size;
	int prebuffer_size;
	int reserve;
	int chunk_size;
	int rd_index;
	int wr_index;
	int device_buffer_used;
	int output_time_offset;
	int written_bps;
	guint64 written;
	guint64 output_bytes;

	gboolean going;
	gboolean prebuffer;
	gboolean paused;
	gboolean do_pause;
	gboolean unpause;
	gboolean remove_prebuffer;
	gboolean realtime;

	int flush;
	gboolean flush_reset_ring;
	gboolean flush_reset_prebuffer;

	OutputCoreFormat input;
	OutputCoreFormat effect;
	OutputCoreFormat output;

	pthread_t thread;
	gboolean thread_started;
};

gboolean output_core_pump_once(output_core *core);
int output_core_ring_used(output_core *core);
void *output_core_loop(void *arg);
void output_core_ring_write(output_core *core, const void *data, int len);
gboolean output_core_pause_tick(output_core *core);
void output_core_flush_apply(output_core *core, int time, guint64 written,
			     gboolean reset_ring, gboolean reset_prebuffer);

#endif
