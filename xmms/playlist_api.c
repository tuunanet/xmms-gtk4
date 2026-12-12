/*  XMMS - Cross-platform multimedia player
 *  Copyright (C) 1998-2003  Peter Alm, Mikael Alm, Olle Hallnas,
 *                           Thomas Nilsson and 4Front Technologies
 *  Copyright (C) 1999-2006  Haavard Kvaalen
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
#include "xmms.h"
#include "playlist_internal.h"
#include <time.h>
#include "libxmms/util.h"
#include "libxmms/charset.h"
#include <sys/stat.h>
#include <unistd.h>

GList *get_playlist(void)
{
	return playlist;
}

GList *get_queue(void)
{
	return queued_list;
}

static void playlist_row_free(PlaylistRow *row)
{
	if (!row)
		return;
	g_free(row->filename);
	g_free(row->title);
	g_free(row);
}

static GHashTable *playlist_index_map(GList *list)
{
	GHashTable *map = g_hash_table_new(g_direct_hash, g_direct_equal);
	GList *node;
	gint index = 0;

	for (node = list; node; node = g_list_next(node), index++)
		g_hash_table_insert(map, node->data, GINT_TO_POINTER(index + 1));

	return map;
}

static gint playlist_map_lookup(GHashTable *map, gpointer data)
{
	return GPOINTER_TO_INT(g_hash_table_lookup(map, data)) - 1;
}

static PlaylistRow *playlist_row_new(gint position, PlaylistEntry *entry,
				     gboolean current, gint queue_position)
{
	PlaylistRow *row = g_new0(PlaylistRow, 1);

	row->position = position;
	row->filename = g_strdup(entry->filename);
	row->title = entry->title ?
		g_strdup(entry->title) : g_path_get_basename(entry->filename);
	row->length = entry->length;
	row->selected = entry->selected;
	row->current = current;
	row->queue_position = queue_position;
	return row;
}

GPtrArray *playlist_snapshot_rows(void)
{
	GPtrArray *rows;
	GHashTable *queue_index;
	PlaylistEntry *current;
	GList *node;
	gint position = 0;

	rows = g_ptr_array_new_with_free_func((GDestroyNotify) playlist_row_free);

	PL_LOCK();
	current = playlist_current_locked();
	queue_index = playlist_index_map(queued_list);
	for (node = playlist; node; node = g_list_next(node), position++)
	{
		PlaylistEntry *entry = node->data;
		gboolean is_current = current ? entry == current : position == 0;

		g_ptr_array_add(rows,
				playlist_row_new(position, entry, is_current,
						 playlist_map_lookup(queue_index,
								     entry)));
	}
	g_hash_table_destroy(queue_index);
	PL_UNLOCK();

	return rows;
}

GPtrArray *playlist_snapshot_queue(void)
{
	GPtrArray *rows;
	GHashTable *playlist_index;
	PlaylistEntry *current;
	GList *node;
	gint queue_position = 0;

	rows = g_ptr_array_new_with_free_func((GDestroyNotify) playlist_row_free);

	PL_LOCK();
	current = playlist_current_locked();
	playlist_index = playlist_index_map(playlist);
	for (node = queued_list; node;
	     node = g_list_next(node), queue_position++)
	{
		PlaylistEntry *entry = node->data;

		g_ptr_array_add(rows,
				playlist_row_new(playlist_map_lookup(playlist_index,
								     entry),
						 entry, entry == current,
						 queue_position));
	}
	g_hash_table_destroy(playlist_index);
	PL_UNLOCK();

	return rows;
}

void playlist_rows_free(GPtrArray *rows)
{
	if (rows)
		g_ptr_array_free(rows, TRUE);
}

int __get_playlist_position(void)
{
	if (playlist && playlist_current_locked())
		return g_list_index(playlist, playlist_current_locked());
	return 0;
}

int get_playlist_position(void)
{
	int retval;

	PL_LOCK();
	retval = __get_playlist_position();
	PL_UNLOCK();

	return retval;
}

char * playlist_get_filename(int pos)
{
	char *ret;
	PlaylistEntry *entry;
	GList *node;

	PL_LOCK();
	if (!playlist)
	{
		PL_UNLOCK();
		return NULL;
	}
	node = g_list_nth(playlist, pos);
	if (!node)
	{
		PL_UNLOCK();
		return NULL;
	}
	entry = node->data;

	ret = g_strdup(entry->filename);
	PL_UNLOCK();

	return ret;
}

char * playlist_get_songtitle(int pos)
{
	char *title = NULL, *filename;
	PlaylistEntry *entry;
	GList *node;

	PL_LOCK();
	if (!playlist)
	{
		PL_UNLOCK();
		return NULL;
	}
	node = g_list_nth(playlist, pos);
	if (!node)
	{
		PL_UNLOCK();
		return NULL;
	}
	entry = node->data;

	filename = g_strdup(entry->filename);

	if (entry->title == NULL && entry->length == -1)
	{
		if (playlist_get_info_entry(entry))
			title = g_strdup(entry->title);

		PL_UNLOCK();
	}
	else
	{
		title = g_strdup(entry->title);
		PL_UNLOCK();
	}

	if (title == NULL)
		title = g_strdup(g_basename(filename));

	g_free(filename);

	return title;
}

int playlist_get_songtime(int pos)
{
	int retval = -1;
	PlaylistEntry *entry;
	GList *node;

	PL_LOCK();
	if (!playlist)
	{
		PL_UNLOCK();
		return -1;
	}
	node = g_list_nth(playlist, pos);
	if (!node)
	{
		PL_UNLOCK();
		return -1;
	}
	entry = node->data;

	if (entry->title == NULL && entry->length == -1)
	{
		if (playlist_get_info_entry(entry))
			retval = entry->length;

		PL_UNLOCK();
	}
	else
	{
		retval = entry->length;
		PL_UNLOCK();
	}

	return retval;
}

char *playlist_get_info_text(void)
{
	char *text, *title, *tmp, *numbers, *length;

	PL_LOCK();
	if (!playlist_current_locked())
	{
		PL_UNLOCK();
		return NULL;
	}

	if (playlist_current_locked()->title)
		title = playlist_current_locked()->title;
	else
		title = g_basename(playlist_current_locked()->filename);


	if (cfg.show_numbers_in_pl)
		numbers = g_strdup_printf("%d. ", __get_playlist_position() + 1);
	else
		numbers = g_strdup("");

	if (playlist_current_locked()->length != -1)
		length = g_strdup_printf(" (%d:%-2.2d)",
					 playlist_current_locked()->length / 60000,
					 (playlist_current_locked()->length / 1000) % 60);
	else
		length = g_strdup("");

	text = g_strdup_printf("%s%s%s", numbers, title, length);
	g_free(numbers);
	g_free(length);

	PL_UNLOCK();

	if (cfg.convert_underscore)
		while ((tmp = strchr(text, '_')) != NULL)
			*tmp = ' ';
	if (cfg.convert_twenty)
		while ((tmp = strstr(text, "%20")) != NULL)
		{
			char *tmp2;
			tmp2 = tmp + 3;
			*(tmp++) = ' ';
			while (*tmp2)
				*(tmp++) = *(tmp2++);
			*tmp = '\0';
		}

	return text;
}
