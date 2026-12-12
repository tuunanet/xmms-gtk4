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

static GtkWidget *mainwin_qm = NULL;

static void mainwin_queue_manager_select_row_cb(GtkListBox * list,
						GtkListBoxRow * row,
						gpointer cb_data)
{
	GtkWidget **data = (GtkWidget **) cb_data;
	GtkListBox *clist = GTK_LIST_BOX(data[1]);
	GtkWidget *queue = GTK_WIDGET(data[3]);

	mainwin_jtf_set_qbtn_label(clist, queue);
}

static void mainwin_queue_manager_activate_cb(GtkListBox * list,
					      GtkListBoxRow * row,
					      gpointer cb_data)
{
	gint pos;

	pos = mainwin_list_row_pos(gtk_list_box_get_selected_row(
					   GTK_LIST_BOX(((GtkWidget **) cb_data)[1])));
	if (pos >= 0)
		mainwin_jump_to_file_queue_toggle(pos, cb_data);
	mainwin_queue_manager_select_row_cb(list, row, cb_data);
}

static gboolean mainwin_queue_manager_entry_keypress_cb(GtkWidget * widget,
							WidgetEvent * event,
							gpointer userdata)
{
	GtkWidget **data = (GtkWidget **) userdata;
	GtkListBox *clist = GTK_LIST_BOX(data[1]);
	gboolean stop = FALSE;

	if (!event)
		return FALSE;

	switch (event->keyval)
	{
		case GDK_KEY_Return:
		{
			gint pos;

			pos = mainwin_list_row_pos(gtk_list_box_get_selected_row(clist));
			if (pos >= 0)
				mainwin_jump_to_file_queue_toggle(pos, userdata);
			break;
		}
		case GDK_KEY_Escape:
			gtk_window_destroy(GTK_WINDOW(mainwin_qm));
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

void mainwin_queue_manager_queue_refresh(GtkWidget * widget,
						gpointer userdata)
{
	GtkListBox *qlist = GTK_LIST_BOX(userdata);
	GPtrArray *rows;
	GtkScrolledWindow *scroll;
	GtkAdjustment *adjustment;
	gdouble value = 0;
	gint row_to_select = -1;
	gint prev_focus;
	guint i;

	scroll = mainwin_list_scrolled(qlist);
	if (scroll)
	{
		adjustment = gtk_scrolled_window_get_vadjustment(scroll);
		value = gtk_adjustment_get_value(adjustment);
	}

	prev_focus = mainwin_list_row_pos(gtk_list_box_get_selected_row(qlist));

	gtk_list_box_remove_all(qlist);

	rows = playlist_snapshot_queue();
	for (i = 0; i < rows->len; i++)
	{
		PlaylistRow *row = g_ptr_array_index(rows, i);
		GtkListBoxRow *list_row;
		char *tmp_buf;

		tmp_buf = g_strdup_printf("%u", i + 1);
		list_row = mainwin_list_row_new(tmp_buf, row->title, (gint) i);
		g_free(tmp_buf);
		gtk_list_box_append(qlist, GTK_WIDGET(list_row));

		if (prev_focus != -1 && prev_focus == (gint) i)
			row_to_select = (gint) i;
	}
	playlist_rows_free(rows);

	gtk_list_box_select_row(qlist, row_to_select != -1 ?
				gtk_list_box_get_row_at_index(qlist,
							     row_to_select) :
				gtk_list_box_get_row_at_index(qlist, 0));

	if (scroll)
	{
		adjustment = gtk_scrolled_window_get_vadjustment(scroll);
		if (value + gtk_adjustment_get_page_size(adjustment) >
		    gtk_adjustment_get_upper(adjustment))
			value = gtk_adjustment_get_upper(adjustment) -
				gtk_adjustment_get_page_size(adjustment);
		gtk_adjustment_set_value(adjustment, value);
	}
}

static void mainwin_queue_manager_reorder_real(GtkListBox * widget,
					       gint arg1, gint arg2,
					       gpointer userdata)
{
	GtkWidget **data = (GtkWidget **) userdata;
	GtkEditable *edit = GTK_EDITABLE(data[0]);
	GtkListBox *clist = GTK_LIST_BOX(data[1]);
	GtkListBox *qlist = GTK_LIST_BOX(data[2]);

	playlist_queue_move(arg1, arg2);
	gtk_list_box_select_row(qlist,
				gtk_list_box_get_row_at_index(qlist, arg2));
	mainwin_queue_manager_queue_refresh(GTK_WIDGET(widget), qlist);
	mainwin_jump_to_file_clist_refresh(GTK_WIDGET(edit), clist);
}

static void mainwin_queue_manager_move_up_cb(GtkWidget * widget,
					     gpointer userdata)
{
	GtkWidget **data = (GtkWidget **) userdata;
	GtkListBox *qlist = GTK_LIST_BOX(data[2]);
	gint pos;

	pos = mainwin_list_row_pos(gtk_list_box_get_selected_row(qlist));
	if (pos > 0)
		mainwin_queue_manager_reorder_real(qlist, pos, pos - 1,
						   userdata);
}

static void mainwin_queue_manager_move_down_cb(GtkWidget * widget,
					       gpointer userdata)
{
	GtkWidget **data = (GtkWidget **) userdata;
	GtkListBox *qlist = GTK_LIST_BOX(data[2]);
	gint pos;

	pos = mainwin_list_row_pos(gtk_list_box_get_selected_row(qlist));
	if (pos >= 0 && pos < get_playlist_queue_length() - 1)
		mainwin_queue_manager_reorder_real(qlist, pos, pos + 1,
						   userdata);
}

static void mainwin_queue_manager_remove_cb(GtkWidget * widget,
					    gpointer userdata)
{
	GtkWidget **data = (GtkWidget **) userdata;
	GtkListBox *qlist = GTK_LIST_BOX(data[2]);
	gint pos;

	pos = mainwin_list_row_pos(gtk_list_box_get_selected_row(qlist));
	if (pos >= 0)
		mainwin_jump_to_file_queue_toggle(
			playlist_get_playlist_position_from_playqueue_position(pos),
			userdata);
}

static gboolean mainwin_queue_manager_search_keypress_cb(GtkWidget * widget,
							  WidgetEvent * event,
							  gpointer userdata)
{
	if (event && event->keyval == GDK_KEY_Escape)
	{
		gtk_window_destroy(GTK_WINDOW(mainwin_qm));
		return TRUE;
	}
	return FALSE;
}

static gboolean mainwin_queue_manager_qlist_keypress_cb(GtkWidget * widget,
							WidgetEvent * event,
							gpointer userdata)
{
	if (!event)
		return FALSE;
	if (event->keyval == GDK_KEY_Escape)
	{
		gtk_window_destroy(GTK_WINDOW(mainwin_qm));
		return TRUE;
	}
	if (event->keyval == GDK_KEY_Delete)
	{
		mainwin_queue_manager_remove_cb(widget, userdata);
		return TRUE;
	}
	return FALSE;
}

void mainwin_queue_manager(void)
{
	GtkWidget *bigbox, *lbox, *vbox, *qscrollwin, *scrollwin, *qlist, *clist, *qsep, *sep, *bbox, *qbox, *queue, *cancel, *edit, *queue_label, *search_label, *hbox, *move_up, *move_down, *remove;
	GtkWidget **edit_clist_qlist_and_queue = g_malloc(sizeof(GtkWidget *)*4);

	mainwin_qm = gtk_window_new();
	gtk_window_set_title(GTK_WINDOW(mainwin_qm), _("Jump to file"));
	gtk_window_set_transient_for(GTK_WINDOW(mainwin_qm),
				     GTK_WINDOW(mainwin));
	g_signal_connect(mainwin_qm, "destroy",
			 G_CALLBACK(mainwin_jump_to_file_cleanup),
			 edit_clist_qlist_and_queue);
	gtk_widget_set_margin_start(mainwin_qm, 10);
	gtk_widget_set_margin_end(mainwin_qm, 10);
	gtk_widget_set_margin_top(mainwin_qm, 10);
	gtk_widget_set_margin_bottom(mainwin_qm, 10);
	gtk_window_set_default_size(GTK_WINDOW(mainwin_qm), 600, 350);

	bigbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
	gtk_window_set_child(GTK_WINDOW(mainwin_qm), bigbox);

	lbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
	gtk_box_append(GTK_BOX(bigbox), lbox);
	gtk_widget_set_hexpand(lbox, TRUE);

	qsep = gtk_separator_new(GTK_ORIENTATION_VERTICAL);
	gtk_box_append(GTK_BOX(bigbox), qsep);

	vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
	gtk_box_append(GTK_BOX(bigbox), vbox);
	gtk_widget_set_hexpand(vbox, TRUE);

	queue = gtk_button_new_with_label(_("Queue"));

	qlist = gtk_list_box_new();
	gtk_list_box_set_selection_mode(GTK_LIST_BOX(qlist),
					GTK_SELECTION_SINGLE);
	gtk_widget_set_focusable(qlist, TRUE);
	qscrollwin = gtk_scrolled_window_new();
	gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(qscrollwin), qlist);
	queue_label = gtk_label_new(_("Queued files: "));
	gtk_box_append(GTK_BOX(lbox), queue_label);
	gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(qscrollwin),
				       GTK_POLICY_AUTOMATIC, GTK_POLICY_ALWAYS);
	gtk_box_append(GTK_BOX(lbox), qscrollwin);
	gtk_widget_set_vexpand(qscrollwin, TRUE);
	gtk_widget_set_size_request(qscrollwin, 330, 200);
	widget_connect_key(qlist, mainwin_queue_manager_qlist_keypress_cb,
			   edit_clist_qlist_and_queue);

	sep = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
	gtk_box_append(GTK_BOX(lbox), sep);

	qbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
	gtk_box_append(GTK_BOX(lbox), qbox);

	move_up = gtk_button_new_with_label(_("Move up"));
	gtk_box_append(GTK_BOX(qbox), move_up);
	g_signal_connect(move_up, "clicked",
			 G_CALLBACK(mainwin_queue_manager_move_up_cb),
			 edit_clist_qlist_and_queue);

	move_down = gtk_button_new_with_label(_("Move down"));
	gtk_box_append(GTK_BOX(qbox), move_down);
	g_signal_connect(move_down, "clicked",
			 G_CALLBACK(mainwin_queue_manager_move_down_cb),
			 edit_clist_qlist_and_queue);

	remove = gtk_button_new_with_label(_("Remove"));
	gtk_box_append(GTK_BOX(qbox), remove);
	g_signal_connect(remove, "clicked",
			 G_CALLBACK(mainwin_queue_manager_remove_cb),
			 edit_clist_qlist_and_queue);

	clist = gtk_list_box_new();
	gtk_list_box_set_selection_mode(GTK_LIST_BOX(clist),
					GTK_SELECTION_SINGLE);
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
	g_signal_connect(edit, "changed",
			 G_CALLBACK(mainwin_queue_manager_queue_refresh), qlist);
	widget_connect_key(edit, mainwin_queue_manager_entry_keypress_cb,
			   edit_clist_qlist_and_queue);
	gtk_box_append(GTK_BOX(hbox), edit);
	gtk_widget_set_hexpand(edit, TRUE);
	gtk_widget_set_margin_start(edit, 3);
	gtk_widget_set_margin_end(edit, 3);

	edit_clist_qlist_and_queue[0] = edit;
	edit_clist_qlist_and_queue[1] = clist;
	edit_clist_qlist_and_queue[2] = qlist;
	edit_clist_qlist_and_queue[3] = queue;

	g_signal_connect(clist, "row-selected",
			 G_CALLBACK(mainwin_queue_manager_select_row_cb),
			 edit_clist_qlist_and_queue);
	g_signal_connect(clist, "row-activated",
			 G_CALLBACK(mainwin_queue_manager_activate_cb),
			 edit_clist_qlist_and_queue);
	widget_connect_key(clist, mainwin_queue_manager_search_keypress_cb,
			   NULL);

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

	gtk_box_append(GTK_BOX(bbox), queue);
	g_signal_connect(queue, "clicked",
			 G_CALLBACK(mainwin_jump_to_file_queue_cb),
			 edit_clist_qlist_and_queue);

	cancel = gtk_button_new_with_label(_("Close"));
	gtk_box_append(GTK_BOX(bbox), cancel);
	g_signal_connect(cancel, "clicked",
			 G_CALLBACK(mainwin_dialog_cancel_clicked),
			 mainwin_qm);
	gtk_window_set_default_widget(GTK_WINDOW(mainwin_qm), queue);

	mainwin_jump_to_file_edit_cb(GTK_WIDGET(edit), clist);
	mainwin_queue_manager_queue_refresh(GTK_WIDGET(clist), qlist);

	gtk_list_box_select_row(GTK_LIST_BOX(clist),
				gtk_list_box_get_row_at_index(
					GTK_LIST_BOX(clist),
					get_playlist_position()));

	gtk_window_set_modal(GTK_WINDOW(mainwin_qm), TRUE);
	gtk_widget_show(mainwin_qm);
	gtk_widget_grab_focus(edit);
}
