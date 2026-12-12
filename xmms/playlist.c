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

GList *playlist = NULL;
GList *shuffle_list = NULL;
GList *queued_list = NULL;
pthread_mutex_t playlist_mutex = PTHREAD_MUTEX_INITIALIZER;
static PlaylistEntry *playlist_position;

static int __get_playlist_length(void);

PlaylistEntry *playlist_current_locked(void)
{
	return playlist_position;
}

void playlist_set_current_locked(PlaylistEntry *entry)
{
	playlist_position = entry;
}

GList *find_playlist_position_list(void)
{
	if (!playlist_position)
	{
		if (cfg.shuffle)
			return shuffle_list;
		return playlist;
	}
	if (cfg.shuffle)
		return g_list_find(shuffle_list, playlist_position);
	return g_list_find(playlist, playlist_position);
}

void play_queued(void)
{
	GList *temp = queued_list;

	playlist_position = queued_list->data;
	queued_list = g_list_remove_link(queued_list, queued_list);
	g_list_free_1(temp);
}

void playlist_clear(void)
{
	GList *node;
	PlaylistEntry *entry;

	if (get_input_playing())
		input_stop();

	PL_LOCK();
	if (playlist)
	{
		node = playlist;
		while (node)
		{
			entry = node->data;
			if (entry->filename)
				g_free(entry->filename);
			if (entry->title)
				g_free(entry->title);
			g_free(entry);
			node = node->next;
		}
		g_list_free(playlist);
		playlist = NULL;
		playlist_position = NULL;
	}

	if (queued_list)
	{
		g_list_free(queued_list);
		queued_list = NULL;
	}

	PL_UNLOCK();
	playlist_generate_shuffle_list();
	playlist_notify_list();
}

void playlist_delete_node(GList *node, gboolean *set_info_text, gboolean *restart_playing)
{
	PlaylistEntry *entry = node->data;
	GList *playing_song = NULL;
	GList *queued_song = NULL;

	if (playlist_position)
		playing_song = g_list_find(playlist, playlist_position);

	if ((queued_song = g_list_find(queued_list, entry)) != NULL)
	{
		queued_list = g_list_remove_link(queued_list, queued_song);
		g_list_free_1(queued_song);
	}

	if (playing_song == node)
	{
		*set_info_text = TRUE;
		if (get_input_playing())
		{
			PL_UNLOCK();
			input_stop();
			PL_LOCK();
			*restart_playing = TRUE;
		}
		playing_song = find_playlist_position_list();
		if (queued_list)
			play_queued();
		else if (g_list_next(playing_song))
			playlist_position = playing_song->next->data;
		else if (g_list_previous(playing_song))
			playlist_position = playing_song->prev->data;
		else
			playlist_position = NULL;
		if (g_list_index(get_playlist(), entry) == -1)
			return;
	}
	else if (playing_song &&
		 g_list_position(playlist, playing_song) >
		 g_list_position(playlist, node))
		*set_info_text = TRUE;

	if (entry->filename)
		g_free(entry->filename);
	if (entry->title)
		g_free(entry->title);
	shuffle_list = g_list_remove(shuffle_list, entry);
	playlist = g_list_remove_link(playlist, node);
	g_free(entry);
	g_list_free_1(node);
}

gboolean playlist_move_selected_up(void)
{
	GList *node;
	gboolean moved = FALSE;

	PL_LOCK();
	if (playlist && !((PlaylistEntry *) playlist->data)->selected)
	{
		for (node = playlist; node; node = g_list_next(node))
		{
			if (((PlaylistEntry *) node->data)->selected)
			{
				glist_moveup(node);
				moved = TRUE;
			}
		}
	}
	PL_UNLOCK();

	return moved;
}

gboolean playlist_move_selected_down(void)
{
	GList *node;
	gboolean moved = FALSE;

	PL_LOCK();
	node = g_list_last(playlist);
	if (node && !((PlaylistEntry *) node->data)->selected)
	{
		while (node)
		{
			if (((PlaylistEntry *) node->data)->selected)
			{
				glist_movedown(node);
				moved = TRUE;
			}
			node = g_list_previous(node);
		}
	}
	PL_UNLOCK();

	return moved;
}

void playlist_delete_index(glong index)
{
	gboolean restart_playing = FALSE, set_info_text = FALSE;
	GList *node;

	PL_LOCK();
	if (!playlist)
	{
		PL_UNLOCK();
		return;
	}

	node = g_list_nth(playlist, index);
	if(!node)
	{
		PL_UNLOCK();
		return;
	}

	playlist_delete_node(node, &set_info_text, &restart_playing);

	PL_UNLOCK();

	playlist_notify_list();
	if (restart_playing)
	{
		if (playlist_position)
			playlist_play();
		else
			playlist_notify_clear();
	}
	else if (set_info_text)
		playlist_notify_info_text();
}

void playlist_delete_filenames(GList *filenames)
{
	GList *node, *fnode;
	gboolean set_info_text = FALSE, restart_playing = FALSE;

	PL_LOCK();
	for (fnode = filenames; fnode; fnode = g_list_next(fnode))
	{
		node = playlist;
		while (node)
		{
			GList *next = g_list_next(node);
			PlaylistEntry *entry = node->data;
			if (!strcmp(entry->filename, fnode->data))
				playlist_delete_node(node, &set_info_text,
						     &restart_playing);
			node = next;
		}
	}

	PL_UNLOCK();

	playlist_notify_list();
	if (restart_playing)
	{
		if (playlist_position)
			playlist_play();
		else
			playlist_notify_clear();
	}
	else if (set_info_text)
		playlist_notify_info_text();
}

void playlist_delete(gboolean crop)
{
	gboolean restart_playing = FALSE, set_info_text = FALSE;
	GList *node, *next;
	PlaylistEntry *entry;

	PL_LOCK();

	node = playlist;

	while (node)
	{
		entry = node->data;
		next = g_list_next(node);
		if ((entry->selected && !crop) || (!entry->selected && crop))
			playlist_delete_node(node, &set_info_text, &restart_playing);
		node = next;
	}
	PL_UNLOCK();

	playlist_notify_list();
	if (restart_playing)
	{
		if (playlist_position)
			playlist_play();
		else
			playlist_notify_clear();
	}
	else if (set_info_text)
		playlist_notify_info_text();
}

void __playlist_ins_with_info(char *filename, long pos, char* title, int len)
{
	PlaylistEntry *entry;

	entry = g_malloc0(sizeof (PlaylistEntry));
	entry->filename = g_strdup(filename);
	if (title)
	{
		char *repaired = xmms_charset_repair_double_utf8(title);
		entry->title = g_strdup(repaired ? repaired : title);
		g_free(repaired);
	}
	entry->length = len;

	PL_LOCK();
	playlist = g_list_insert(playlist, entry, pos);
	PL_UNLOCK();

	playlist_request_info_scan();
}

void __playlist_ins(char * filename, long pos)
{
	__playlist_ins_with_info(filename, pos, NULL, -1);
}

static gboolean is_playlist_name(char *pathname)
{
	char *ext;

	ext = strrchr (pathname, '.');
	if (ext && ((!strcasecmp(ext, ".m3u") || !strcasecmp(ext, ".pls"))))
		return TRUE;

	return FALSE;
}


void playlist_ins(char * filename, long pos)
{
	gboolean ispl = FALSE;

	ispl = is_playlist_name (filename);

	if (!ispl && !input_check_file(filename))
	{
		struct stat stat_buf;

		if (!stat(filename, &stat_buf) && S_ISREG(stat_buf.st_mode))
		{
			char buf[64], *p;
			FILE *file;
			int r;

			if ((file = fopen(filename, "r")) != NULL)
			{
				r = fread(buf, 1, sizeof(buf), file);
				fclose(file);

				for (p = buf; r-- > 0 && (*p == '\r' || *p == '\n'); p++)
					;
				if (r > 5 && !strncasecmp(p, "http:", 5))
					ispl = TRUE;
			}
		}

	}

	if (ispl)
		playlist_load_ins(filename, pos);
	else
		if (input_check_file(filename))
		{
			__playlist_ins(filename, pos);
			playlist_generate_shuffle_list();
			playlist_notify_list();
		}
}

guint playlist_ins_url_string(char * string, long pos)
{
	char *temp;
	struct stat statbuf;
	int i = 1, entries = 0;

	while (*string)
	{
		temp = strchr(string, '\n');
		if (temp)
		{
			if (*(temp - 1) == '\r')
				*(temp - 1) = '\0';
			*temp = '\0';
		}
		if (!strncasecmp(string, "file:", 5)) {
			if(!xmms_urldecode_path(string))
				return 0;
		}

		stat(string, &statbuf);
		if (S_ISDIR(statbuf.st_mode))
			i = playlist_ins_dir(string, pos, FALSE);
		else
		{
			if (is_playlist_name (string))
				i = playlist_load_ins(string, pos);
			else
			{
				playlist_ins(string, pos);
				i = 1;
			}
		}
		entries += i;
		if (pos >= 0)
			pos += i;
		if (!temp)
			break;
		string = temp + 1;
	}
	playlist_generate_shuffle_list();
	playlist_notify_list();

	return entries;
}

int get_playlist_length(void)
{
	int retval;

	PL_LOCK();
	retval = __get_playlist_length();
	PL_UNLOCK();

	return retval;
}

static int __get_playlist_length(void)
{
	if (playlist)
		return(g_list_length(playlist));
	return 0;
}

int playlist_get_current_length(void)
{
	int retval = 0;

	PL_LOCK();
	if (playlist && playlist_position)
		retval = playlist_position->length;
	PL_UNLOCK();
	return retval;
}



typedef struct { PlaylistEntry *entry; char *filename; gboolean dead; } DeadFileEntry;

