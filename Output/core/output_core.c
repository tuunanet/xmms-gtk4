/*  XMMS - Cross-platform multimedia player
 *  Copyright (C) 1998-2003  Peter Alm, Mikael Alm, Olle Hallnas,
 *                           Thomas Nilsson and 4Front Technologies
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */
#include <string.h>

#include "output_core_internal.h"

int output_core_ring_used(output_core *core)
{
	if (core->wr_index >= core->rd_index)
		return core->wr_index - core->rd_index;
	return core->buffer_size - (core->rd_index - core->wr_index);
}

static gboolean format_equal(const OutputCoreFormat *a,
			     const OutputCoreFormat *b)
{
	return a->platform_tag == b->platform_tag &&
		a->frequency == b->frequency &&
		a->channels == b->channels &&
		a->bps == b->bps &&
		a->kind == b->kind &&
		a->native_endian == b->native_endian;
}

output_core *output_core_new(const OutputCoreOps *ops, void *ctx)
{
	output_core *core;

	core = g_malloc0(sizeof(*core));
	core->ops = ops;
	core->ctx = ctx;
	core->flush = -1;

	return core;
}

void output_core_destroy(output_core *core)
{
	if (!core)
		return;

	g_free(core->buffer);
	g_free(core);
}

void output_core_set_effects(output_core *core,
			     const OutputCoreEffectOps *effects, void *ctx)
{
	core->effects = effects;
	core->effect_ctx = ctx;
}

void output_core_set_formats(output_core *core,
			     const OutputCoreFormat *input,
			     const OutputCoreFormat *effect,
			     const OutputCoreFormat *output)
{
	core->input = *input;
	core->effect = *effect;
	core->output = *output;
	core->written_bps = effect->bps;
}

void output_core_set_written_bps(output_core *core, int bps)
{
	core->written_bps = bps;
}

void output_core_format_set(OutputCoreFormat *fmt, int platform_tag,
			    int frequency, int channels, int bps,
			    OutputSampleKind kind, gboolean native_endian)
{
	fmt->platform_tag = platform_tag;
	fmt->frequency = frequency;
	fmt->channels = channels;
	fmt->bps = bps;
	fmt->kind = kind;
	fmt->native_endian = native_endian;
}

gboolean output_core_start(output_core *core, int buffer_size,
			   int prebuffer_size, int reserve, int chunk_size,
			   gboolean realtime, gboolean start_thread)
{
	g_free(core->buffer);

	core->buffer_size = buffer_size;
	core->prebuffer_size = prebuffer_size;
	core->reserve = reserve;
	core->chunk_size = chunk_size;
	core->realtime = realtime;
	core->buffer = g_malloc0(buffer_size);

	core->rd_index = 0;
	core->wr_index = 0;
	core->device_buffer_used = 0;
	core->output_time_offset = 0;
	core->written = 0;
	core->output_bytes = 0;
	core->going = TRUE;
	core->prebuffer = TRUE;
	core->paused = FALSE;
	core->do_pause = FALSE;
	core->unpause = FALSE;
	core->remove_prebuffer = FALSE;
	core->flush = -1;
	core->thread_started = FALSE;

	if (start_thread && !realtime)
	{
		if (pthread_create(&core->thread, NULL, output_core_loop,
				   core) != 0)
		{
			core->going = FALSE;
			return FALSE;
		}
		core->thread_started = TRUE;
	}

	return TRUE;
}

void output_core_stop(output_core *core)
{
	if (!core)
		return;

	core->going = FALSE;
	if (core->thread_started)
	{
		pthread_join(core->thread, NULL);
		core->thread_started = FALSE;
	}
	if (core->ops->close_device)
		core->ops->close_device(core->ctx);
	core->rd_index = 0;
	core->wr_index = 0;
}

gboolean output_core_drain(output_core *core)
{
	if (!core)
		return FALSE;

	core->prebuffer = FALSE;
	core->remove_prebuffer = FALSE;

	if (!core->thread_started)
	{
		while (output_core_ring_used(core) > 0 && core->going)
			output_core_pump_once(core);
	}
	else
	{
		while (output_core_ring_used(core) > 0 && core->going)
			g_usleep(1000);
	}

	return output_core_ring_used(core) == 0;
}

int output_core_is_going(output_core *core)
{
	return core->going;
}

int output_core_bytes_per_second(OutputSampleKind kind, int rate, int channels)
{
	int bytes = 1;

	if (kind == OUTPUT_SAMPLE_S16 || kind == OUTPUT_SAMPLE_U16)
		bytes = 2;

	return rate * channels * bytes;
}

void output_core_ring_write(output_core *core, const void *data, int len)
{
	const char *src = data;
	int cnt, off = 0;

	while (len > 0)
	{
		cnt = MIN(len, core->buffer_size - core->wr_index);
		memcpy(core->buffer + core->wr_index, src + off, cnt);
		core->wr_index = (core->wr_index + cnt) % core->buffer_size;
		len -= cnt;
		off += cnt;
	}
}

gboolean output_core_write(output_core *core, const void *data, int len)
{
	gpointer buf = (gpointer) data;
	int out_len = len;

	if (!core || !core->going || len <= 0)
		return FALSE;

	core->remove_prebuffer = FALSE;

	if (core->effects)
	{
		if (core->effects->get_format)
		{
			OutputCoreFormat effect = core->effect;

			core->effects->get_format(core->effect_ctx, &effect);
			if (!format_equal(&effect, &core->effect))
			{
				core->effect = effect;
				if (core->ops->reopen &&
				    !core->ops->reopen(core->ctx))
				{
					core->going = FALSE;
					return FALSE;
				}
			}
		}
		if (core->effects->process)
		{
			out_len = core->effects->process(core->effect_ctx,
							 &buf, len);
			if (out_len < 0)
				return FALSE;
			if (out_len == 0)
			{
				core->written += len;
				return TRUE;
			}
		}
	}

	core->written += len;

	if (core->realtime)
	{
		if (core->paused)
			return TRUE;
		if (core->ops->write_chunk)
			core->output_bytes +=
				(guint64) core->ops->write_chunk(core->ctx,
								 buf, out_len);
		return TRUE;
	}

	output_core_ring_write(core, buf, out_len);
	return TRUE;
}

void output_core_note_format_change(output_core *core)
{
	if (core->output.bps)
		core->output_time_offset +=
			(core->output_bytes * 1000) / core->output.bps;
	core->output_bytes = 0;
}

int output_core_used(output_core *core)
{
	if (core->realtime)
		return 0;
	return output_core_ring_used(core);
}

int output_core_free(output_core *core)
{
	if (core->realtime)
		return core->paused ? 0 : 1000000;

	if (core->remove_prebuffer && core->prebuffer)
	{
		core->prebuffer = FALSE;
		core->remove_prebuffer = FALSE;
	}
	if (core->prebuffer)
		core->remove_prebuffer = TRUE;

	if (core->rd_index > core->wr_index)
		return (core->rd_index - core->wr_index) -
			core->reserve - 1;
	return (core->buffer_size - (core->wr_index - core->rd_index)) -
		core->reserve - 1;
}

int output_core_playing(output_core *core)
{
	if (!core->going)
		return 0;
	if (core->ops->device_buffer_used)
		core->device_buffer_used =
			core->ops->device_buffer_used(core->ctx);
	if (!output_core_ring_used(core) &&
	    (core->device_buffer_used - (3 * core->chunk_size)) <= 0)
		return FALSE;

	return TRUE;
}

int output_core_output_time(output_core *core)
{
	guint64 bytes;

	if (!core->going)
		return 0;

	if (core->ops->device_buffer_used)
		core->device_buffer_used =
			core->ops->device_buffer_used(core->ctx);
	bytes = core->output_bytes < (guint64) core->device_buffer_used ?
		0 : core->output_bytes - core->device_buffer_used;

	return core->output_time_offset +
		((bytes * 1000) / core->output.bps);
}

int output_core_written_time(output_core *core)
{
	if (!core->going)
		return 0;
	return (core->written * 1000) / core->written_bps;
}

int output_core_output_time_offset(output_core *core)
{
	return core->output_time_offset;
}

guint64 output_core_output_bytes(output_core *core)
{
	return core->output_bytes;
}

void output_core_pause(output_core *core, short p)
{
	if (!core->realtime)
	{
		if (p == TRUE)
			core->do_pause = TRUE;
		else
			core->unpause = TRUE;
	}
	else
		core->paused = p;
}

gboolean output_core_pause_tick(output_core *core)
{
	if (core->do_pause && !core->paused)
	{
		core->do_pause = FALSE;
		core->paused = TRUE;
		if (core->ops->pause_begin)
			core->ops->pause_begin(core->ctx);
		return TRUE;
	}
	else if (core->unpause && core->paused)
	{
		core->unpause = FALSE;
		if (core->ops->unpause)
			core->ops->unpause(core->ctx);
		core->paused = FALSE;
		return TRUE;
	}

	return FALSE;
}

void output_core_flush_apply(output_core *core, int time, guint64 written,
			     gboolean reset_ring, gboolean reset_prebuffer)
{
	if (core->ops->flush_begin)
		core->ops->flush_begin(core->ctx);

	core->output_time_offset = time;
	core->written = written;
	core->output_bytes = 0;
	if (reset_ring)
		core->rd_index = core->wr_index = 0;
	if (reset_prebuffer)
		core->prebuffer = TRUE;
	core->flush = -1;
}

void output_core_flush(output_core *core, int time, gboolean defer,
		       gboolean reset_ring, gboolean reset_prebuffer)
{
	if (!defer || !core->going)
	{
		output_core_flush_apply(core, time,
					(guint64) time * core->input.bps / 1000,
					reset_ring, reset_prebuffer);
		return;
	}

	core->flush = time;
	core->flush_reset_ring = reset_ring;
	core->flush_reset_prebuffer = reset_prebuffer;

	while (core->thread_started && core->going && core->flush != -1)
		g_usleep(1000);
}

gboolean output_core_flush_pending(output_core *core)
{
	return core->flush != -1;
}

void output_core_set_prebuffer(output_core *core, gboolean prebuffer)
{
	core->prebuffer = prebuffer;
}

gboolean output_core_is_prebuffering(output_core *core)
{
	return core->prebuffer;
}

gboolean output_core_is_paused(output_core *core)
{
	return core->paused;
}
