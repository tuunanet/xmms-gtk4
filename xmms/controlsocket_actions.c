/*  XMMS - Cross-platform multimedia player
 *  Copyright (C) 1998-2003  Peter Alm, Mikael Alm, Olle Hallnas,
 *                           Thomas Nilsson and 4Front Technologies
 *  Copyright (C) 1999-2003  Haavard Kvaalen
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
#include "controlsocket_internal.h"

extern TButton *mainwin_repeat, *mainwin_shuffle;

void run_deferred_command(PacketNode * pkt)
{
	gpointer data = pkt->data;
	gint len;

	switch (pkt->hdr.command)
	{
		case CMD_PLAYLIST_ADD:
			if (data)
			{
				guint32 *dataptr = data;

				while ((len = *dataptr) > 0)
				{
					gchar *filename;

					dataptr++;
					filename = g_malloc0(len);
					memcpy(filename, dataptr, len);
					playlist_add_url_string(filename);
					g_free(filename);
					dataptr += (len + 3) / 4;
				}
			}
			break;
		case CMD_PLAYLIST_ADD_URL_STRING:
			playlist_add_url_string(data);
			break;
		case CMD_PLAYLIST_INS_URL_STRING:
			if (data)
			{
				int pos = *(int *) data;
				char *ptr = data;

				ptr += sizeof(int);
				playlist_ins_url_string(ptr, pos);
			}
			break;
		case CMD_PLAYLIST_DELETE:
			playlist_delete_index(*((guint32 *) data));
			break;
		case CMD_PLAYLIST_CLEAR:
			playlist_clear();
			mainwin_clear_song_info();
			mainwin_set_info_text();
			break;
		default:
			break;
	}
}

gboolean ctrlsocket_run_packet(PacketNode * pkt)
{
	gpointer data = pkt->data;
	guint32 v[2], i, num;
	gboolean tbool;
	gfloat f;

	switch (pkt->hdr.command)
	{
		case CMD_PLAY:
			if (get_input_paused())
				input_pause();
			else if (get_playlist_length())
				playlist_play();
			else
				mainwin_eject_pushed();
			break;
		case CMD_PAUSE:
			input_pause();
			break;
		case CMD_STOP:
			input_stop();
			mainwin_clear_song_info();
			break;
		case CMD_PLAY_PAUSE:
			if (get_input_playing())
				input_pause();
			else
				playlist_play();
			break;
		case CMD_PLAYLIST_ADD:
		case CMD_PLAYLIST_ADD_URL_STRING:
		case CMD_PLAYLIST_INS_URL_STRING:
		case CMD_PLAYLIST_DELETE:
		case CMD_PLAYLIST_CLEAR:
			run_deferred_command(pkt);
			break;
		case CMD_SET_PLAYLIST_POS:
			num = *((guint32 *) data);
			if (num < get_playlist_length())
				playlist_set_position(num);
			break;
		case CMD_JUMP_TO_TIME:
			num = *((guint32 *) data);
			if (playlist_get_current_length() > 0 &&
			    num < playlist_get_current_length())
				input_seek(num / 1000);
			break;
		case CMD_SET_VOLUME:
			v[0] = ((guint32 *) data)[0];
			v[1] = ((guint32 *) data)[1];
			for (i = 0; i < 2; i++)
			{
				if (v[i] > 100)
					v[i] = 100;
			}
			input_set_volume(v[0], v[1]);
			break;
		case CMD_SET_SKIN:
			load_skin(data);
			break;
		case CMD_PL_WIN_TOGGLE:
			tbool = *((gboolean *) data);
			playlistwin_show(!!tbool);
			break;
		case CMD_EQ_WIN_TOGGLE:
			tbool = *((gboolean *) data);
			equalizerwin_show(!!tbool);
			break;
		case CMD_SHOW_PREFS_BOX:
			show_prefs_window();
			break;
		case CMD_TOGGLE_AOT:
			tbool = *((gboolean *) data);
			mainwin_set_always_on_top(tbool);
			break;
		case CMD_SHOW_ABOUT_BOX:
			break;
		case CMD_EJECT:
			mainwin_eject_pushed();
			break;
		case CMD_PLAYLIST_PREV:
			playlist_prev();
			break;
		case CMD_PLAYLIST_NEXT:
			playlist_next();
			break;
		case CMD_TOGGLE_REPEAT:
		{
			gboolean toggled = !cfg.repeat;

			mainwin_repeat_pushed(toggled);
			tbutton_set_toggled(mainwin_repeat, toggled);
			break;
		}
		case CMD_TOGGLE_SHUFFLE:
		{
			gboolean toggled = !cfg.shuffle;

			mainwin_shuffle_pushed(toggled);
			tbutton_set_toggled(mainwin_shuffle, toggled);
			break;
		}
		case CMD_TOGGLE_ADVANCE:
			mainwin_advance_pushed(!cfg.no_playlist_advance);
			break;
		case CMD_MAIN_WIN_TOGGLE:
			tbool = *((gboolean *) data);
			mainwin_show(!!tbool);
			break;
		case CMD_SET_EQ:
			if(pkt->hdr.data_length >= 11 * sizeof(gfloat)) {
				gfloat *values = (gfloat *) data;

				equalizerwin_set_values(values[0], &values[1]);
			}
			break;
		case CMD_SET_EQ_PREAMP:
			f = *((gfloat *) data);
			equalizerwin_set_preamp(f);
			break;
		case CMD_SET_EQ_BAND:
			if(pkt->hdr.data_length >= sizeof(gint) + sizeof(gfloat))
			{
				i = *((gint *) data);
				memcpy(&f, (gchar *) data + sizeof(gint), sizeof(f));
				equalizerwin_set_band(i, f);
			}
			break;
		case CMD_QUIT:
			return TRUE;
		case CMD_PLAYQUEUE_ADD:
			num = *((guint32 *) data);
			if (num < get_playlist_length())
				playlist_queue_position(num);
			break;
		case CMD_PLAYQUEUE_REMOVE:
			num = *((guint32 *) data);
			if (num < get_playlist_length())
				playlist_queue_remove(num);
			break;
		case CMD_PLAYQUEUE_CLEAR:
			playlist_clear_queue();
			break;
		default:
			g_log(NULL, G_LOG_LEVEL_MESSAGE, "Unknown socket command received");
			break;
	}

	return FALSE;
}
