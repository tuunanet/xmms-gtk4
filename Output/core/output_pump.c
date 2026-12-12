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
#include "output_core_internal.h"

#define PUMP_WAIT_US 10000

static gboolean read_chunk(output_core *core, int budget)
{
	gboolean wrote = FALSE;
	int span, written;

	while (budget > 0 && core->going)
	{
		span = MIN(budget, core->buffer_size - core->rd_index);
		written = core->ops->write_chunk(core->ctx,
						 core->buffer + core->rd_index,
						 span);
		/* Nothing accepted: the device failed. Stop instead of retrying
		 * forever with a full ring. */
		if (written <= 0)
		{
			core->going = FALSE;
			break;
		}

		core->rd_index = (core->rd_index + written) %
			core->buffer_size;
		core->output_bytes += (guint64) written;
		budget -= written;
		wrote = TRUE;
		if (written < span)
			break;
	}

	return wrote;
}

gboolean output_core_pump_once(output_core *core)
{
	gboolean progress = FALSE;

	if (output_core_ring_used(core) > core->prebuffer_size)
		core->prebuffer = FALSE;

	if (output_core_pause_tick(core))
		progress = TRUE;

	if (core->flush != -1)
	{
		output_core_flush_apply(core, core->flush,
					(guint64) core->flush *
					core->input.bps / 1000,
					core->flush_reset_ring,
					core->flush_reset_prebuffer);
		progress = TRUE;
	}

	if (output_core_ring_used(core) > 0 && !core->paused && !core->prebuffer &&
	    core->ops->write_chunk)
	{
		if (!core->ops->wait_writable ||
		    core->ops->wait_writable(core->ctx, PUMP_WAIT_US))
		{
			if (read_chunk(core, MIN(core->chunk_size,
						 output_core_ring_used(core))))
				progress = TRUE;

			if (!output_core_ring_used(core) && core->ops->after_drain)
				core->ops->after_drain(core->ctx);
		}
	}

	if (core->ops->device_buffer_used)
		core->device_buffer_used =
			core->ops->device_buffer_used(core->ctx);

	return progress;
}

void *output_core_loop(void *arg)
{
	output_core *core = arg;

	while (core->going)
	{
		if (!output_core_pump_once(core))
			g_usleep(10000);
	}

	return NULL;
}

