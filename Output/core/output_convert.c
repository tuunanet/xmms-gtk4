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

void output_core_bswap16(void *data, int len)
{
	guint16 *ptr = data;
	int i;

	for (i = 0; i < len; i += 2, ptr++)
		*ptr = GUINT16_SWAP_LE_BE(*ptr);
}

void output_core_swap_sign(void *data, int len, int bits)
{
	int i;

	if (bits == 16)
	{
		guint16 *ptr = data;

		for (i = 0; i < len; i += 2, ptr++)
			*ptr ^= 1 << 15;
	}
	else
	{
		guint8 *ptr = data;

		for (i = 0; i < len; i++, ptr++)
			*ptr ^= 1 << 7;
	}
}

void output_core_copy_convert(void *dst, const void *src, int len,
			      gboolean native_endian, gboolean is_signed,
			      int precision)
{
	if (native_endian && is_signed)
	{
		memcpy(dst, src, len);
		return;
	}

	if (!native_endian)
	{
		guint16 *csrc = (guint16 *) src;
		guint16 *csend = (guint16 *) ((char *) src + len);
		guint16 *cdst = dst;

		while (csrc < csend)
		{
			*cdst = GUINT16_SWAP_LE_BE(*csrc);
			if (!is_signed)
				*cdst ^= 1 << 15;
			csrc++;
			cdst++;
		}
		return;
	}

	if (precision == 16)
	{
		guint16 *csrc = (guint16 *) src;
		guint16 *csend = (guint16 *) ((char *) src + len);
		guint16 *cdst = dst;

		while (csrc < csend)
			*cdst++ = *csrc++ ^ (1 << 15);
	}
	else
	{
		guint8 *csrc = (guint8 *) src;
		guint8 *csend = (guint8 *) src + len;
		guint8 *cdst = dst;

		while (csrc < csend)
			*cdst++ = *csrc++ ^ (1 << 7);
	}
}

static gboolean sample_is_signed(OutputSampleKind kind)
{
	return kind == OUTPUT_SAMPLE_S8 || kind == OUTPUT_SAMPLE_S16;
}

static int sample_bytes(OutputSampleKind kind)
{
	if (kind == OUTPUT_SAMPLE_S16 || kind == OUTPUT_SAMPLE_U16)
		return 2;
	return 1;
}

void output_core_convert(void *data, int len, const OutputCoreFormat *from,
			 const OutputCoreFormat *to)
{
	int bytes = sample_bytes(from->kind);

	if (bytes != sample_bytes(to->kind) || len <= 0)
		return;

	if (from->native_endian != to->native_endian)
	{
		if (bytes == 2)
			output_core_bswap16(data, len);
		else
			return;
	}

	if (sample_is_signed(from->kind) != sample_is_signed(to->kind))
		output_core_swap_sign(data, len, bytes * 8);
}
