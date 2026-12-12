/*  XMMS - Cross-platform multimedia player
 *  Copyright (C) 1998-2002  Peter Alm, Mikael Alm, Olle Hallnas,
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
#include "playlistwin_internal.h"
#include "libxmms/util.h"

static void playlistwin_physically_delete_cb(GtkWidget *widget, gpointer data)
{
	GList *node, *selected_list = data;
	int deleted = 0, length;
	char *message = NULL;

	length = g_list_length(selected_list);
	node = selected_list;
	while (node)
	{
		GList *next = g_list_next(node);
		if (unlink(node->data) == 0)
			deleted++;
		else
		{
			if (length == 1)
				message = g_strdup_printf(_("Failed to delete \"%s\": %s."), (char *) selected_list->data, strerror(errno));

			selected_list = g_list_remove_link(selected_list, node);
			g_free(node->data);
			g_list_free_1(node);
		}
		node = next;
	}

	playlist_delete_filenames(selected_list);
	g_list_foreach(selected_list, (GFunc)g_free, NULL);
	g_list_free(selected_list);

	if (length > 1 && deleted < length)
		message = g_strdup_printf(_("%d of %d files successfully deleted."), deleted, length);

	if (message)
	{
		xmms_show_message(_("XMMS: Files deleted"), message, _("OK"), FALSE, NULL, NULL);
		g_free(message);
	}
}

static void playlistwin_physically_delete_response(GtkDialog *dialog,
						   gint response,
						   gpointer data)
{
	if (response == GTK_RESPONSE_OK)
		playlistwin_physically_delete_cb(NULL, data);
	else
	{
		g_list_foreach(data, (GFunc) g_free, NULL);
		g_list_free(data);
	}
	gtk_window_destroy(GTK_WINDOW(dialog));
}

void playlistwin_physically_delete(void)
{
	GtkWidget *dialog, *label;
	GPtrArray *rows;
	GList *selected_list = NULL;
	char *text;
	int length;
	guint i;

	rows = playlist_snapshot_rows();
	for (i = 0; i < rows->len; i++)
	{
		PlaylistRow *row = g_ptr_array_index(rows, i);

		if (row->selected && !strstr(row->filename, ":/"))
			selected_list = g_list_prepend(selected_list,
						       g_strdup(row->filename));
	}
	playlist_rows_free(rows);
	selected_list = g_list_reverse(selected_list);


	if (!selected_list)
		return;

	dialog = gtk_dialog_new_with_buttons(_("XMMS: Delete files?"), NULL,
					     GTK_DIALOG_MODAL,
					     _("OK"), GTK_RESPONSE_OK,
					     _("Cancel"), GTK_RESPONSE_CANCEL,
					     NULL);

	length = g_list_length(selected_list);
	if (length > 1)
		text = g_strdup_printf(_("Really delete %d files?"), length);
	else
		text = g_strdup_printf(_("Really delete: \"%s\"?"), (char *) selected_list->data);

	label = gtk_label_new(text);
	g_free(text);
	gtk_widget_set_margin_start(label, 15);
	gtk_widget_set_margin_end(label, 15);
	gtk_widget_set_margin_top(label, 15);
	gtk_widget_set_margin_bottom(label, 15);
	gtk_box_append(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dialog))),
		       label);

	gtk_window_set_default_widget(GTK_WINDOW(dialog),
				      gtk_dialog_get_widget_for_response(
					      GTK_DIALOG(dialog),
					      GTK_RESPONSE_OK));
	g_signal_connect(dialog, "response",
			 G_CALLBACK(playlistwin_physically_delete_response),
			 selected_list);

	gtk_widget_show(dialog);
}
