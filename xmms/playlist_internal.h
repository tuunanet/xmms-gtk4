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
#ifndef PLAYLIST_INTERNAL_H
#define PLAYLIST_INTERNAL_H

#include "playlist.h"

extern GList *playlist;
extern GList *shuffle_list;
extern GList *queued_list;

#define PL_LOCK()    pthread_mutex_lock(&playlist_mutex)
#define PL_UNLOCK()  pthread_mutex_unlock(&playlist_mutex)

extern pthread_mutex_t playlist_mutex;

GList *get_playlist(void);
GList *get_queue(void);
int __get_playlist_position(void);

PlaylistEntry *playlist_current_locked(void);
void playlist_set_current_locked(PlaylistEntry *entry);

GList *find_playlist_position_list(void);
void play_queued(void);
void __playlist_ins_with_info(char *filename, long pos, char *title, int len);
void __playlist_ins(char *filename, long pos);
void playlist_generate_shuffle_list(void);
void __playlist_generate_shuffle_list(void);
gboolean playlist_get_info_entry(PlaylistEntry *entry);
void playlist_request_info_scan(void);
int playlist_sort_str_by_path_cmpfunc(gconstpointer a, gconstpointer b);
guint playlist_load_ins(char *filename, long pos);
void playlist_delete_node(GList *node, gboolean *set_info_text,
			  gboolean *restart_playing);

#endif
