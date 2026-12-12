/*  XMMS - Cross-platform multimedia player
 *  Copyright (C) 1998-2003  Peter Alm, Mikael Alm, Olle Hallnas,
 *                           Thomas Nilsson and 4Front Technologies
 *  Copyright (C) 1999-2004  Haavard Kvaalen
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

#include "main_internal.h"

static GtkWidget *mainwin_jtf = NULL;

static void mainwin_jump_to_file_real_cb(GtkListBox * list)
{
	GtkListBoxRow *row;
	gint pos;

	row = gtk_list_box_get_selected_row(list);
	pos = mainwin_list_row_pos(row);
	if (pos < 0)
		return;
	if (get_input_playing())
		input_stop();
	playlist_set_position(pos);
	playlist_play();
	gtk_window_destroy(GTK_WINDOW(mainwin_jtf));
}

void mainwin_jtf_set_qbtn_label(GtkListBox * list, GtkWidget * button)
{
	const char *label = _("Queue");
	gint pos;

	pos = mainwin_list_row_pos(gtk_list_box_get_selected_row(list));
	if (pos >= 0 && playlist_is_position_queued(pos))
		label = _("Unqueue");
	gtk_button_set_label(GTK_BUTTON(button), label);
}

static void mainwin_jump_to_file_row_selected(GtkListBox * list,
					      GtkListBoxRow * row,
					      gpointer cb_data)
{
	mainwin_jtf_set_qbtn_label(list, GTK_WIDGET(cb_data));
}

static void mainwin_jump_to_file_row_activated(GtkListBox * list,
					       GtkListBoxRow * row,
					       gpointer cb_data)
{
	mainwin_jump_to_file_real_cb(list);
}

static gboolean mainwin_jump_to_file_keypress_cb(GtkWidget * widget,
						 WidgetEvent * event,
						 gpointer userdata)
{
	if (!event)
		return FALSE;
	if (event->keyval == GDK_KEY_Return)
	{
		mainwin_jump_to_file_real_cb(GTK_LIST_BOX(widget));
		return TRUE;
	}
	if (event->keyval == GDK_KEY_Escape)
	{
		gtk_window_destroy(GTK_WINDOW(mainwin_jtf));
		return TRUE;
	}
	return FALSE;
}



static gboolean mainwin_jump_to_file_entry_keypress_cb(GtkWidget * widget,
						       WidgetEvent * event,
						       gpointer userdata)
{
	GtkListBox *clist = GTK_LIST_BOX(userdata);
	gboolean stop = FALSE;

	if (!event)
		return FALSE;

	switch (event->keyval)
	{
		case GDK_KEY_Return:
			mainwin_jump_to_file_real_cb(clist);
			break;
		case GDK_KEY_Escape:
			gtk_window_destroy(GTK_WINDOW(mainwin_jtf));
			break;
		case GDK_KEY_Up:
			mainwin_list_move_selection(clist, -1);
			stop = TRUE;
			break;
		case GDK_KEY_Down:
			mainwin_list_move_selection(clist, 1);
			stop = TRUE;
			break;
		case GDK_KEY_Page_Up:
			mainwin_list_move_selection(clist, -MAINWIN_LIST_PAGE);
			stop = TRUE;
			break;
		case GDK_KEY_Page_Down:
			mainwin_list_move_selection(clist, MAINWIN_LIST_PAGE);
			stop = TRUE;
			break;
		case GDK_KEY_BackSpace:
		case GDK_KEY_Delete:
			if (strlen(gtk_editable_get_text(GTK_EDITABLE(widget))) == 0)
				stop = TRUE;
			break;
		default:
			return FALSE;
	}

	return stop;
}

static void mainwin_jump_to_file_jump_cb(GtkButton * widget, gpointer userdata)
{
	mainwin_jump_to_file_real_cb(GTK_LIST_BOX(userdata));
}

static int mainwin_jump_to_file_match(gchar * song, gchar * keys[], gint nw)
{
	gint i;

	for (i = 0; i < nw; i++)
	{
		if (!strstr(song, keys[i]))
			return 0;
	}

	return 1;
}



static void mainwin_jump_to_file_edit_real(GtkWidget * widget,
					   gpointer userdata)
{
	char *key;
	GtkListBox *clist;
	GPtrArray *rows;
	GPtrArray *entries;
	gint i;
	char *words[20];
	gint nw = 0;
	char *ptr;
	guint r;

	key = g_strdup(gtk_editable_get_text(GTK_EDITABLE(widget)));
	clist = GTK_LIST_BOX(userdata);

	gint row_to_select = -1;
	gint prev_focus = -1;

	prev_focus = mainwin_list_row_pos(gtk_list_box_get_selected_row(clist));

	g_strdown(key);

	for (ptr = key; nw < 20; ptr = strchr(ptr, ' '))
	{
		if (!ptr)
			break;
		else if (*ptr == ' ')
		{
			while (*ptr == ' ')
			{
				*ptr = '\0';
				ptr++;
			}
			words[nw++] = ptr;
		}
		else
		{
			words[nw++] = ptr;
		}
	}

	entries = g_ptr_array_new_with_free_func(mainwin_list_entry_free);

	rows = playlist_snapshot_rows();
	for (r = 0; r < rows->len; r++)
	{
		PlaylistRow *row = g_ptr_array_index(rows, r);
		int match = 0;
		char *title = row->title;
		char *filename = row->filename;

		if (nw == 0 ||
		    (nw == 1 && words[0][0] == '\0') ||
		    (nw == 1 && strlen(words[0]) == 1 &&
		     ((title && (strchr(title, tolower(words[0][0])) ||
		      strchr(title, toupper(words[0][0])))) ||
		      strchr(filename, tolower(words[0][0])) ||
		      strchr(filename, toupper(words[0][0])))))
			match = 1;
		else if (nw == 1 && strlen(words[0]) == 1)
			match = 0;
		else
		{
			char song[256];

			for (ptr = (char *) title, i = 0; ptr && *ptr && i < 254;
			     i++, ptr++)
				song[i] = tolower(*ptr);
			for (ptr = filename; *ptr && i < 254; i++, ptr++)
				song[i] = tolower(*ptr);
			song[i] = '\0';

			match = mainwin_jump_to_file_match(song, words, nw);
		}

		if (match)
		{
			MainwinListEntry *entry;

			entry = g_new0(MainwinListEntry, 1);
			entry->pos = row->position;
			entry->queue = row->queue_position != -1 ?
				g_strdup_printf("%i", row->queue_position + 1) :
				g_strdup(" ");
			entry->title = g_strdup(title);
			g_ptr_array_add(entries, entry);
		}
	}
	playlist_rows_free(rows);

	if (cfg.sort_jump_to_file)
		g_ptr_array_sort(entries, mainwin_list_entry_compare);

	gtk_list_box_remove_all(clist);
	for (i = 0; i < (gint) entries->len; i++)
	{
		MainwinListEntry *entry = g_ptr_array_index(entries, i);
		GtkListBoxRow *row;

		row = mainwin_list_row_new(entry->queue, entry->title,
					   entry->pos);
		gtk_list_box_append(clist, GTK_WIDGET(row));
		if (entry->pos == prev_focus)
			row_to_select = i;
	}
	g_ptr_array_free(entries, TRUE);

	gtk_list_box_select_row(clist, row_to_select >= 0 ?
				gtk_list_box_get_row_at_index(clist,
							     row_to_select) :
				gtk_list_box_get_row_at_index(clist, 0));

	g_free(key);
}

void mainwin_jump_to_file_edit_cb(GtkWidget * widget, gpointer userdata)
{
	mainwin_jump_to_file_edit_real(widget, userdata);
	mainwin_list_scroll_into_view(GTK_LIST_BOX(userdata));
}

void mainwin_jump_to_file_clist_refresh(GtkWidget * widget,
					       gpointer userdata)
{
	GtkListBox *clist = GTK_LIST_BOX(userdata);
	GtkScrolledWindow *scroll;
	GtkAdjustment *adjustment;
	gdouble value = 0;

	scroll = mainwin_list_scrolled(clist);
	if (scroll)
	{
		adjustment = gtk_scrolled_window_get_vadjustment(scroll);
		value = gtk_adjustment_get_value(adjustment);
	}
	mainwin_jump_to_file_edit_real(widget, userdata);
	if (scroll)
	{
		adjustment = gtk_scrolled_window_get_vadjustment(scroll);
		gtk_adjustment_set_value(adjustment, value);
	}
}

void mainwin_jump_to_file_queue_toggle(gint pos, gpointer userdata)
{
	GtkWidget **data = (GtkWidget **) userdata;
	GtkEditable *edit = GTK_EDITABLE(data[0]);
	GtkListBox *clist = GTK_LIST_BOX(data[1]);
	gpointer qlist = data[2];

	playlist_queue_position(pos);
	if (strlen(gtk_editable_get_text(edit)) > 0) {
		gtk_editable_delete_text(edit, 0, -1);
	} else {
		mainwin_jump_to_file_clist_refresh(GTK_WIDGET(edit), clist);
		if (qlist != NULL)
			mainwin_queue_manager_queue_refresh(GTK_WIDGET(edit),
							    GTK_LIST_BOX(qlist));
	}
}

void mainwin_jump_to_file_queue_cb(GtkButton * widget, gpointer userdata)
{
	GtkWidget **data = (GtkWidget **) userdata;
	GtkListBox *clist = GTK_LIST_BOX(data[1]);
	gint pos;

	pos = mainwin_list_row_pos(gtk_list_box_get_selected_row(clist));
	if (pos >= 0)
		mainwin_jump_to_file_queue_toggle(pos, userdata);
	mainwin_jtf_set_qbtn_label(clist, GTK_WIDGET(widget));
}

void mainwin_jump_to_file_cleanup(GtkWidget * window, gpointer userdata)
{
	mainwin_widget_destroyed(window, &window);
	g_free(userdata);
}

void mainwin_jump_to_file(void)
{
	GtkWidget *vbox, *scrollwin, *clist, *sep, *bbox, *jump, *queue, *cancel, *edit, *search_label, *hbox;
	GtkListBox *list;
	GtkWidget **edit_clist_qlist_and_queue = g_malloc(sizeof(GtkWidget *)*4);

	mainwin_jtf = gtk_window_new();
	gtk_window_set_title(GTK_WINDOW(mainwin_jtf), _("Jump to file"));
	gtk_window_set_transient_for(GTK_WINDOW(mainwin_jtf),
				     GTK_WINDOW(mainwin));
	g_signal_connect(mainwin_jtf, "destroy",
			 G_CALLBACK(mainwin_jump_to_file_cleanup),
			 edit_clist_qlist_and_queue);
	gtk_widget_set_margin_start(mainwin_jtf, 10);
	gtk_widget_set_margin_end(mainwin_jtf, 10);
	gtk_widget_set_margin_top(mainwin_jtf, 10);
	gtk_widget_set_margin_bottom(mainwin_jtf, 10);
	gtk_window_set_default_size(GTK_WINDOW(mainwin_jtf), 300, 350);

	vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
	gtk_window_set_child(GTK_WINDOW(mainwin_jtf), vbox);

	queue = gtk_button_new_with_label(_("Queue"));

	clist = gtk_list_box_new();
	list = GTK_LIST_BOX(clist);
	gtk_list_box_set_selection_mode(list, GTK_SELECTION_SINGLE);
	gtk_widget_set_focusable(clist, TRUE);

	hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 3);
	gtk_box_append(GTK_BOX(vbox), hbox);
	gtk_widget_set_margin_top(hbox, 3);
	gtk_widget_set_margin_bottom(hbox, 3);

	search_label = gtk_label_new(_("Search: "));
	gtk_box_append(GTK_BOX(hbox), search_label);

	edit = gtk_entry_new();
	gtk_editable_set_editable(GTK_EDITABLE(edit), TRUE);
	g_signal_connect(edit, "changed",
			 G_CALLBACK(mainwin_jump_to_file_edit_cb), clist);
	widget_connect_key(edit, mainwin_jump_to_file_entry_keypress_cb, clist);
	gtk_box_append(GTK_BOX(hbox), edit);
	gtk_widget_set_hexpand(edit, TRUE);
	gtk_widget_set_margin_start(edit, 3);
	gtk_widget_set_margin_end(edit, 3);

	edit_clist_qlist_and_queue[0] = edit;
	edit_clist_qlist_and_queue[1] = clist;
	edit_clist_qlist_and_queue[2] = NULL;
	edit_clist_qlist_and_queue[3] = queue;

	scrollwin = gtk_scrolled_window_new();
	gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrollwin), clist);
	gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrollwin),
				       GTK_POLICY_AUTOMATIC, GTK_POLICY_ALWAYS);
	gtk_box_append(GTK_BOX(vbox), scrollwin);
	gtk_widget_set_vexpand(scrollwin, TRUE);
	gtk_widget_set_size_request(scrollwin, 330, 200);

	sep = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
	gtk_box_append(GTK_BOX(vbox), sep);

	bbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
	gtk_widget_set_halign(bbox, GTK_ALIGN_END);
	gtk_box_append(GTK_BOX(vbox), bbox);

	jump = gtk_button_new_with_label(_("Jump"));
	gtk_box_append(GTK_BOX(bbox), jump);
	g_signal_connect(jump, "clicked",
			 G_CALLBACK(mainwin_jump_to_file_jump_cb), clist);

	gtk_box_append(GTK_BOX(bbox), queue);
	g_signal_connect(queue, "clicked",
			 G_CALLBACK(mainwin_jump_to_file_queue_cb),
			 edit_clist_qlist_and_queue);

	cancel = gtk_button_new_with_label(_("Close"));
	gtk_box_append(GTK_BOX(bbox), cancel);
	g_signal_connect(cancel, "clicked",
			 G_CALLBACK(mainwin_dialog_cancel_clicked),
			 mainwin_jtf);
	gtk_window_set_default_widget(GTK_WINDOW(mainwin_jtf), jump);

	g_signal_connect(clist, "row-selected",
			 G_CALLBACK(mainwin_jump_to_file_row_selected), queue);
	g_signal_connect(clist, "row-activated",
			 G_CALLBACK(mainwin_jump_to_file_row_activated), NULL);
	widget_connect_key(clist, mainwin_jump_to_file_keypress_cb, NULL);

	mainwin_jump_to_file_edit_cb(GTK_WIDGET(edit), clist);

	gtk_list_box_select_row(list,
				gtk_list_box_get_row_at_index(list,
							      get_playlist_position()));

	gtk_window_set_modal(GTK_WINDOW(mainwin_jtf), TRUE);
	gtk_widget_show(mainwin_jtf);
	gtk_widget_grab_focus(edit);
}
