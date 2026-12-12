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

void playlist_play(void)
{
	char *filename = NULL;

	if (get_playlist_length() == 0)
		return;

	if (cfg.random_skin_on_play)
	{
		scan_skins();
		if (g_list_length(skinlist)) {
			int randval = (gint)(random() / (RAND_MAX + 1.0) * (g_list_length(skinlist) + 1));
			if (randval == 0)
				load_skin(NULL);
			else
			{
				struct SkinNode *skin;
				skin = g_list_nth(skinlist, randval - 1)->data;
				load_skin(skin->path);
			}
		}
		scan_skins();
	}

	if (get_input_playing())
		input_stop();

	playlist_notify_playback_start();

	PL_LOCK();
	if (playlist)
	{
		if (!playlist_current_locked())
		{
			if (cfg.shuffle)
				playlist_set_current_locked(shuffle_list->data);
			else
				playlist_set_current_locked(playlist->data);
		}
		filename = playlist_current_locked()->filename;
	}
	PL_UNLOCK();

	if (!filename)
		return;

	input_play(filename);

	if (input_get_time() != -1)
		playlist_notify_playback_started(filename);
	playlist_check_pos_current();
}

void playlist_set_info(char *title, int length, int rate, int freq, int nch)
{
	char *repaired;

	PL_LOCK();
	if (playlist_current_locked())
	{
		repaired = xmms_charset_repair_double_utf8(title);
		g_free(playlist_current_locked()->title);
		playlist_current_locked()->title = g_strdup(repaired ? repaired : title);
		g_free(repaired);
		playlist_current_locked()->length = length;
	}
	PL_UNLOCK();
	playlist_notify_song_info(rate, freq, nch);
}

void playlist_check_pos_current(void)
{
	int pos;

	PL_LOCK();
	if (!playlist || !playlist_current_locked())
	{
		PL_UNLOCK();
		return;
	}
	pos = g_list_index(playlist, playlist_current_locked());
	PL_UNLOCK();

	playlist_notify_check_position(pos);
}

void playlist_next(void)
{
	GList *plist_pos_list;
	gboolean restart_playing = FALSE;

	PL_LOCK();
	if (!playlist)
	{
		PL_UNLOCK();
		return;
	}

	plist_pos_list = find_playlist_position_list();

	if (!cfg.repeat && !g_list_next(plist_pos_list) && !queued_list)
	{
		PL_UNLOCK();
		return;
	}

	if (get_input_playing())
	{
		PL_UNLOCK();
		input_stop();
		PL_LOCK();
		restart_playing = TRUE;
	}

	plist_pos_list = find_playlist_position_list();
	if (queued_list)
		play_queued();
	else if (g_list_next(plist_pos_list))
		playlist_set_current_locked(plist_pos_list->next->data);
	else if (cfg.repeat)
	{
		playlist_set_current_locked(NULL);
		__playlist_generate_shuffle_list();
		if (cfg.shuffle)
			playlist_set_current_locked(shuffle_list->data);
		else
			playlist_set_current_locked(playlist->data);
	}
	PL_UNLOCK();

	if (restart_playing)
	{
		playlist_check_pos_current();
		playlist_play();
	}
	else
		playlist_notify_position();
}

void playlist_prev(void)
{
	GList *plist_pos_list;
	gboolean restart_playing = FALSE;

	PL_LOCK();
	if (!playlist)
	{
		PL_UNLOCK();
		return;
	}

	plist_pos_list = find_playlist_position_list();

	if (!cfg.repeat && !g_list_previous(plist_pos_list))
	{
		PL_UNLOCK();
		return;
	}

	if (get_input_playing())
	{
		PL_UNLOCK();
		input_stop();
		PL_LOCK();
		restart_playing = TRUE;
	}

	plist_pos_list = find_playlist_position_list();
	if (g_list_previous(plist_pos_list))
		playlist_set_current_locked(plist_pos_list->prev->data);
	else if (cfg.repeat)
	{
		GList *node;
		playlist_set_current_locked(NULL);
		__playlist_generate_shuffle_list();
		if (cfg.shuffle)
			node = g_list_last(shuffle_list);
		else
			node = g_list_last(playlist);
		if (node)
			playlist_set_current_locked(node->data);
	}
	PL_UNLOCK();

	if (restart_playing)
	{
		playlist_check_pos_current();
		playlist_play();
	}
	else
		playlist_notify_position();
}

static void playlist_queue_toggle(void *data)
{
	GList *temp;

	temp = g_list_find(queued_list, data);
	if (temp)
	{
		queued_list = g_list_remove_link(queued_list, temp);
		g_list_free_1(temp);
	}
	else
		queued_list = g_list_append(queued_list, data);
}

gint get_playlist_queue_length(void)
{
	gint qlength;

	PL_LOCK();
	qlength = g_list_length(queued_list);
	PL_UNLOCK();

	return qlength;
}

void playlist_queue_selected(void)
{
	GList *node;

	PL_LOCK();
	for (node = get_playlist(); node; node = node->next)
	{
		PlaylistEntry *entry = node->data;

		if (!entry->selected)
			continue;

		playlist_queue_toggle(entry);
	}
	PL_UNLOCK();

	playlist_notify_list();
}

void playlist_queue_position(int pos)
{
	void *entry;

	PL_LOCK();
	entry = g_list_nth_data(playlist, pos);
	playlist_queue_toggle(entry);
	PL_UNLOCK();

	playlist_notify_list();
}

gboolean playlist_is_position_queued(int pos)
{
	PlaylistEntry *entry;
	GList *temp;

	PL_LOCK();
	entry = g_list_nth_data(playlist, pos);
	temp = g_list_find(queued_list, entry);
	PL_UNLOCK();

	return temp != NULL;
}

gboolean playlist_is_position_selected(int pos)
{
	PlaylistEntry *entry;
	gboolean selected;

	PL_LOCK();
	entry = g_list_nth_data(playlist, pos);
	selected = entry && entry->selected;
	PL_UNLOCK();

	return selected;
}

void playlist_clear_queue(void)
{
	PL_LOCK();
	g_list_free(queued_list);
	queued_list = NULL;
	PL_UNLOCK();

	playlist_notify_list();
}

void playlist_queue_remove(int pos)
{
	void *entry;

	PL_LOCK();
	entry = g_list_nth_data(playlist, pos);
	queued_list = g_list_remove(queued_list, entry);
	PL_UNLOCK();

	playlist_notify_list();
}

void playlist_queue_move(int oldpos, int newpos)
{
	GList *tmp;

	PL_LOCK();
	tmp = g_list_nth(queued_list, oldpos);
	queued_list = g_list_remove_link (queued_list, tmp);
	queued_list = g_list_insert(queued_list, tmp->data, newpos);
	g_list_free_1 (tmp);
	PL_UNLOCK();

	playlist_notify_list();
}

static int playlist_queue_index(PlaylistEntry *entry)
{
	return g_list_index(queued_list, entry);
}

int playlist_get_playqueue_position_from_playlist_position(int pos)
{
	int retval;

	PL_LOCK();
	retval = playlist_queue_index(g_list_nth_data(playlist, pos));
	PL_UNLOCK();

	return retval;
}

int playlist_get_playlist_position_from_playqueue_position(int pos)
{
	int retval;

	PL_LOCK();
	retval = g_list_index(playlist, g_list_nth_data(queued_list, pos));
	PL_UNLOCK();

	return retval;
}

void playlist_set_position(int pos)
{
	GList *node;
	gboolean restart_playing = FALSE;

	PL_LOCK();
	if (!playlist)
	{
		PL_UNLOCK();
		return;
	}

	node = g_list_nth(playlist, pos);
	if (!node)
	{
		PL_UNLOCK();
		return;
	}

	if (get_input_playing())
	{
		PL_UNLOCK();
		input_stop();
		PL_LOCK();
		restart_playing = TRUE;
	}

	playlist_set_current_locked(node->data);
	PL_UNLOCK();

	if (restart_playing)
	{
		playlist_check_pos_current();
		playlist_play();
	}
	else
		playlist_notify_position();

	playlist_generate_shuffle_list();
}

void playlist_eof_reached(void)
{
	GList *plist_pos_list;

	input_stop();

	PL_LOCK();
	plist_pos_list = find_playlist_position_list();

	if (cfg.no_playlist_advance)
	{
		PL_UNLOCK();
		playlist_notify_clear();
		if (cfg.repeat)
			playlist_play();
		return;
	}
	if (queued_list)
		play_queued();
	else if (!g_list_next(plist_pos_list))
	{
		if (cfg.shuffle)
		{
			playlist_set_current_locked(NULL);
			__playlist_generate_shuffle_list();
		}
		else
			playlist_set_current_locked(playlist->data);
		if (!cfg.repeat)
		{
			PL_UNLOCK();
			playlist_notify_clear();
			playlist_notify_info_text();
			return;
		}
	}
	else
		playlist_set_current_locked(plist_pos_list->next->data);
	PL_UNLOCK();
	playlist_check_pos_current();
	playlist_play();
	playlist_notify_info_text();
	playlist_notify_list();
}
