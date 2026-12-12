#ifndef OUTPUT_CORE_H
#define OUTPUT_CORE_H

#include <glib.h>

typedef enum
{
	OUTPUT_SAMPLE_S8,
	OUTPUT_SAMPLE_U8,
	OUTPUT_SAMPLE_S16,
	OUTPUT_SAMPLE_U16
} OutputSampleKind;

typedef struct
{
	int platform_tag;	/* adapter-private; the core only compares it */
	int frequency;
	int channels;
	int bps;
	OutputSampleKind kind;
	gboolean native_endian;
} OutputCoreFormat;

typedef struct output_core output_core;

/* Device-side ops: the core owns ring position and device-buffer
 * bookkeeping; the adapter owns the device write and its lock. */
typedef struct
{
	int (*write_chunk)(void *ctx, const char *buf, int len);
	int (*device_buffer_used)(void *ctx);
	gboolean (*wait_writable)(void *ctx, int timeout_us);
	gboolean (*reopen)(void *ctx);
	void (*after_drain)(void *ctx);
	void (*pause_begin)(void *ctx);
	void (*unpause)(void *ctx);
	void (*flush_begin)(void *ctx);
	void (*close_device)(void *ctx);
} OutputCoreOps;

/* Producer-side effect chain, implemented on top of the xmms effect API.
 * The core never includes plugin.h. */
typedef struct
{
	void (*get_format)(void *ctx, OutputCoreFormat *fmt);
	int (*process)(void *ctx, gpointer *data, int len);
} OutputCoreEffectOps;

output_core *output_core_new(const OutputCoreOps *ops, void *ctx);
void output_core_destroy(output_core *core);
void output_core_set_effects(output_core *core,
			     const OutputCoreEffectOps *effects, void *ctx);

void output_core_set_formats(output_core *core,
			     const OutputCoreFormat *input,
			     const OutputCoreFormat *effect,
			     const OutputCoreFormat *output);
void output_core_format_set(OutputCoreFormat *fmt, int platform_tag,
			    int frequency, int channels, int bps,
			    OutputSampleKind kind, gboolean native_endian);
void output_core_set_written_bps(output_core *core, int bps);

gboolean output_core_start(output_core *core, int buffer_size,
			   int prebuffer_size, int reserve, int chunk_size,
			   gboolean realtime, gboolean start_thread);
void output_core_stop(output_core *core);
gboolean output_core_drain(output_core *core);

int output_core_is_going(output_core *core);
int output_core_bytes_per_second(OutputSampleKind kind, int rate, int channels);

gboolean output_core_write(output_core *core, const void *data, int len);

void output_core_pause(output_core *core, short p);
void output_core_flush(output_core *core, int time, gboolean defer,
		       gboolean reset_ring, gboolean reset_prebuffer);
gboolean output_core_flush_pending(output_core *core);

int output_core_used(output_core *core);
int output_core_free(output_core *core);
int output_core_playing(output_core *core);
int output_core_output_time(output_core *core);
int output_core_written_time(output_core *core);
int output_core_output_time_offset(output_core *core);
guint64 output_core_output_bytes(output_core *core);

void output_core_note_format_change(output_core *core);

void output_core_set_prebuffer(output_core *core, gboolean prebuffer);
gboolean output_core_is_prebuffering(output_core *core);
gboolean output_core_is_paused(output_core *core);

void output_core_bswap16(void *data, int len);
void output_core_swap_sign(void *data, int len, int bits);
void output_core_copy_convert(void *dst, const void *src, int len,
			      gboolean native_endian, gboolean is_signed,
			      int precision);
void output_core_convert(void *data, int len, const OutputCoreFormat *from,
			 const OutputCoreFormat *to);

#endif
