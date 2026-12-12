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

#include <X11/Xatom.h>

static BitmapFont *playlist_list_font = NULL;

static void playlist_list_request_update(PlayList_List *pl)
{
	if (pl->pl_update_func)
		pl->pl_update_func();
}

void playlist_list_set_update_func(PlayList_List *pl, void (*func)(void))
{
	pl->pl_update_func = func;
}

static void playlist_list_set_color(cairo_t *cr, const GdkRGBA *c)
{
	cairo_set_source_rgba(cr, c->red, c->green, c->blue, c->alpha);
}

static int playlist_list_auto_drag_down_func(gpointer data)
{
	PlayList_List *pl = data;

	if (pl->pl_auto_drag_down)
	{
		playlist_list_move_down(pl);
		pl->pl_first++;
		playlist_list_request_update(pl);
		return TRUE;

	}
	return FALSE;
}

static int playlist_list_auto_drag_up_func(gpointer data)
{
	PlayList_List *pl = data;

	if (pl->pl_auto_drag_up)
	{
		playlist_list_move_up(pl);
		pl->pl_first--;
		playlist_list_request_update(pl);
		return TRUE;

	}
	return FALSE;
}

void playlist_list_move_up(PlayList_List *pl)
{
	if (!playlist_move_selected_up())
		return;
	if (pl->pl_prev_selected != -1)
		pl->pl_prev_selected--;
	if (pl->pl_prev_min != -1)
		pl->pl_prev_min--;
	if (pl->pl_prev_max != -1)
		pl->pl_prev_max--;
}

void playlist_list_move_down(PlayList_List *pl)
{
	if (!playlist_move_selected_down())
		return;
	if (pl->pl_prev_selected != -1)
		pl->pl_prev_selected++;
	if (pl->pl_prev_min != -1)
		pl->pl_prev_min++;
	if (pl->pl_prev_max != -1)
		pl->pl_prev_max++;
}

void playlist_list_button_press_cb(GtkWidget * widget, WidgetEvent * event, gpointer data)
{
	PlayList_List *pl = data;

	if (event->button == 1 && pl->pl_fheight &&
	    inside_widget(event->x, event->y, &pl->pl_widget))
	{
		int nr, y;

		y = event->y - pl->pl_widget.y;
		nr = (y / pl->pl_fheight) + pl->pl_first;
		if (nr >= get_playlist_length())
			nr = get_playlist_length() - 1;
		if (!(event->state & GDK_CONTROL_MASK))
			playlist_select_all(FALSE);

		if (event->state & GDK_SHIFT_MASK && pl->pl_prev_selected != -1)
		{
			playlist_select_range(pl->pl_prev_selected, nr, TRUE);
			pl->pl_prev_min = pl->pl_prev_selected;
			pl->pl_prev_max = nr;
			pl->pl_drag_pos = nr - pl->pl_first;
		}
		else
		{
			if (playlist_select_invert(nr))
			{
				if (event->state & GDK_CONTROL_MASK)
				{
					if (pl->pl_prev_min == -1)
					{
						pl->pl_prev_min =
							pl->pl_prev_selected;
						pl->pl_prev_max =
							pl->pl_prev_selected;
					}
					if (nr < pl->pl_prev_min)
						pl->pl_prev_min = nr;
					else if (nr > pl->pl_prev_max)
						pl->pl_prev_max = nr;
				}
				else
					pl->pl_prev_min = -1;
				pl->pl_prev_selected = nr;
				pl->pl_drag_pos = nr - pl->pl_first;
			}
		}
		if (event->n_press == 2)
		{
			playlist_set_position(nr);
			if (!get_input_playing())
				playlist_play();
		}
		pl->pl_dragging = TRUE;
		playlist_list_request_update(pl);
	}
}

int playlist_list_get_playlist_position(PlayList_List *pl, int x, int y)
{
	int iy, length;

	if (!inside_widget(x, y, pl) || !pl->pl_fheight)
		return -1;

	if ((length = get_playlist_length()) == 0)
		return -1;
	iy = y - pl->pl_widget.y;

	return(MIN((iy / pl->pl_fheight) + pl->pl_first, length - 1));
}

void playlist_list_motion_cb(GtkWidget * widget, WidgetEvent * event, gpointer data)
{
	PlayList_List *pl = data;
	gint nr, y, off, i;

	if (pl->pl_dragging)
	{
		y = event->y - pl->pl_widget.y;
		nr = (y / pl->pl_fheight);
		if (nr < 0)
		{
			nr = 0;
			if (!pl->pl_auto_drag_up)
			{
				pl->pl_auto_drag_up = TRUE;
				pl->pl_auto_drag_up_tag = g_timeout_add(100, playlist_list_auto_drag_up_func, pl);
			}
		}
		else if (pl->pl_auto_drag_up)
			pl->pl_auto_drag_up = FALSE;

		if (nr >= pl->pl_num_visible)
		{
			nr = pl->pl_num_visible - 1;
			if (!pl->pl_auto_drag_down)
			{
				pl->pl_auto_drag_down = TRUE;
				pl->pl_auto_drag_down_tag = g_timeout_add(100, playlist_list_auto_drag_down_func, pl);
			}
		}
		else if (pl->pl_auto_drag_down)
			pl->pl_auto_drag_down = FALSE;

		off = nr - pl->pl_drag_pos;
		if (off)
		{
			for (i = 0; i < abs(off); i++)
			{
				if (off < 0)
					playlist_list_move_up(pl);
				else
					playlist_list_move_down(pl);

			}
			playlist_list_request_update(pl);
		}
		pl->pl_drag_pos = nr;
	}
}

void playlist_list_button_release_cb(GtkWidget * widget, WidgetEvent * event, gpointer data)
{
	PlayList_List *pl = data;

	pl->pl_dragging = FALSE;
	pl->pl_auto_drag_down = FALSE;
	pl->pl_auto_drag_up = FALSE;
}

static void playlist_list_substitute(gchar *text)
{
	gchar *tmp;

	if (cfg.convert_underscore)
		while ((tmp = strchr(text, '_')) != NULL)
			*tmp = ' ';
	if (cfg.convert_twenty)
		while ((tmp = strstr(text, "%20")) != NULL)
		{
			gchar *src = tmp + 3;

			*(tmp++) = ' ';
			while (*src)
				*(tmp++) = *(src++);
			*tmp = '\0';
		}
}

void playlist_list_draw_string(cairo_t *cr, PlayList_List *pl,
			       BitmapFont *font, gint line, gint width,
			       gchar *text, const GdkRGBA *color)
{
	int len;

	playlist_list_substitute(text);
	len = strlen(text);
	while (bitmap_font_text_width_bytes(font, text, len) > width &&
	       len > 4)
	{
		len--;
		text[len - 3] = '.';
		text[len - 2] = '.';
		text[len - 1] = '.';
		text[len] = '\0';
	}
	bitmap_font_draw_bytes(cr, font, pl->pl_widget.x,
			       pl->pl_widget.y + line * pl->pl_fheight +
			       bitmap_font_ascent(font),
			       text, len, color);
}

void playlist_list_draw_string_utf8(cairo_t *cr, PlayList_List *pl,
				    BitmapFont *font, gint line, gint width,
				    gchar *text, const GdkRGBA *color)
{
	GArray *cps;
	gunichar *ucs;
	glong n, i, len, newlen;
	gchar *draw;

	playlist_list_substitute(text);
	ucs = g_utf8_to_ucs4(text, -1, NULL, NULL, NULL);
	n = 0;
	if (ucs)
	{
		while (ucs[n] != 0)
			n++;
	}
	cps = g_array_sized_new(FALSE, FALSE, sizeof(gunichar), n + 3);
	for (i = 0; i < n; i++)
		g_array_append_val(cps, ucs[i]);
	g_array_set_size(cps, n + 3);
	g_free(ucs);
	len = n;
	newlen = len + 2;

	while (len > 4)
	{
		gint w = 0;

		for (i = 0; i < len; i++)
			w += bitmap_font_char_width(font,
						    g_array_index(cps,
								  gunichar,
								  i));
		if (w <= width)
			break;
		len = newlen--;
		g_array_index(cps, gunichar, len - 3) = '.';
		g_array_index(cps, gunichar, len - 2) = '.';
		g_array_index(cps, gunichar, len - 1) = '.';
		if ((gint) cps->len > len)
			g_array_index(cps, gunichar, len) = 0;
	}
	draw = g_ucs4_to_utf8((const gunichar *) cps->data, len, NULL, NULL,
			      NULL);
	bitmap_font_draw(cr, font, pl->pl_widget.x,
			 pl->pl_widget.y + line * pl->pl_fheight +
			 bitmap_font_ascent(font),
			 draw, color);
	g_free(draw);
	g_array_free(cps, TRUE);
}

void playlist_list_draw_rows(cairo_t *cr, PlayList_List *pl,
			     const GPtrArray *rows)
{
	gint width, max_first, first;
	const gchar *title;
	char *text;
	int tw;
	guint i;

	if (playlist_list_font == NULL)
		return;

	width = pl->pl_widget.width;
	pl->pl_fheight = bitmap_font_ascent(playlist_list_font) +
			  bitmap_font_descent(playlist_list_font) + 1;
	pl->pl_num_visible = pl->pl_widget.height / pl->pl_fheight;

	max_first = (gint) rows->len - pl->pl_num_visible;
	if (max_first < 0)
		max_first = 0;
	if (pl->pl_first >= max_first)
		pl->pl_first = max_first;
	if (pl->pl_first < 0)
		pl->pl_first = 0;

	first = pl->pl_first;
	for (i = first;
	     i < rows->len && i < (guint) (first + pl->pl_num_visible);
	     i++)
	{
		const PlaylistRow *row = g_ptr_array_index(rows, i);
		char qstr[20] = "", length[40] = "";
		int pos;
		const GdkRGBA *color;

		if (row->selected)
		{
			playlist_list_set_color(cr,
						get_skin_color(SKIN_PLEDIT_SELECTEDBG));
			cairo_rectangle(cr, pl->pl_widget.x,
					pl->pl_widget.y +
					((i - first) * pl->pl_fheight),
					width, pl->pl_fheight);
			cairo_fill(cr);
		}
		if (row->current)
			color = get_skin_color(SKIN_PLEDIT_CURRENT);
		else
			color = get_skin_color(SKIN_PLEDIT_NORMAL);
		playlist_list_set_color(cr, color);

		title = row->title;

		pos = row->queue_position;

		if (pos != -1)
			sprintf(qstr, "|%d|%s", pos + 1,
				row->length != -1 ? " " : "");

		if (row->length != -1)
			sprintf(length, "%d:%-2.2d", row->length / 60000,
				(row->length / 1000) % 60);

		if (pos != -1 || row->length != -1)
		{
			int x, y;
			char tail[60];

			sprintf(tail, "%s%s", qstr, length);
			x = pl->pl_widget.x + width -
				bitmap_font_text_width_bytes(playlist_list_font,
							     tail,
							     strlen(tail)) - 2;
			y = pl->pl_widget.y +
				(i - first) * pl->pl_fheight +
				bitmap_font_ascent(playlist_list_font);
			bitmap_font_draw_bytes(cr, playlist_list_font, x, y,
					       tail, strlen(tail), color);
			tw = width -
				bitmap_font_text_width_bytes(playlist_list_font,
							     tail,
							     strlen(tail)) - 5;
		}
		else
			tw = width;
		if (cfg.show_numbers_in_pl)
			text = g_strdup_printf("%d. %s", row->position + 1,
					       title);
		else
			text = g_strdup_printf("%s", title);
		{
			gchar *filtered = util_filter_text(text);
			g_free(text);
			text = filtered;
		}

		if (cfg.use_fontsets)
			playlist_list_draw_string_utf8(cr, pl,
						       playlist_list_font,
						       i - first, tw,
						       text, color);
		else
			playlist_list_draw_string(cr, pl, playlist_list_font,
						  i - first, tw, text,
						  color);
		g_free(text);
	}
}

void playlist_list_draw(Widget * w)
{
	PlayList_List *pl = (PlayList_List *) w;
	GPtrArray *rows;
	cairo_t *cr;
	int width, height;

	width = pl->pl_widget.width;
	height = pl->pl_widget.height;

	cr = cairo_create(pl->pl_widget.parent);
	playlist_list_set_color(cr, get_skin_color(SKIN_PLEDIT_NORMALBG));
	cairo_rectangle(cr, pl->pl_widget.x, pl->pl_widget.y, width, height);
	cairo_fill(cr);

	if (playlist_list_font == NULL)
	{
		g_log(NULL, G_LOG_LEVEL_CRITICAL,
		      "Couldn't open playlist font");
		cairo_destroy(cr);
		return;
	}

	rows = playlist_snapshot_rows();
	playlist_list_draw_rows(cr, pl, rows);
	playlist_rows_free(rows);
	cairo_destroy(cr);
}

PlayList_List *create_playlist_list(GList ** wlist, cairo_surface_t * parent, gint x, gint y, gint w, gint h)
{
	PlayList_List *pl;

	pl = (PlayList_List *) g_malloc0(sizeof (PlayList_List));
	pl->pl_widget.parent = parent;
	pl->pl_widget.x = x;
	pl->pl_widget.y = y;
	pl->pl_widget.width = w;
	pl->pl_widget.height = h;
	pl->pl_widget.visible = TRUE;
	pl->pl_widget.button_press_cb = playlist_list_button_press_cb;
	pl->pl_widget.button_release_cb = playlist_list_button_release_cb;
	pl->pl_widget.motion_cb = playlist_list_motion_cb;
	pl->pl_widget.draw = playlist_list_draw;
	pl->pl_prev_selected = -1;
	pl->pl_prev_min = -1;
	pl->pl_prev_max = -1;
	add_widget(wlist, pl);
	return pl;
}

void playlist_list_set_font(char *font, gint scale)
{
	gint percent;
	gchar *scaled;
	BitmapFont *f;

	if (playlist_list_font)
		bitmap_font_free(playlist_list_font);

	percent = scale * PLAYLIST_SCALE;
	scaled = util_font_scale_name(font, percent);
	f = util_font_try_load(scaled ? scaled : font);
	if (!f)
	{
		f = util_font_try_load(util_font_snap_default(
			util_font_resolve_default(font), percent));
		if (!f)
			f = util_font_try_load(font);
	}
	if (!f)
		f = util_font_load(scaled ? scaled : font);
	playlist_list_font = f;
	g_free(scaled);
}

BitmapFont *playlist_list_get_font(void)
{
	return playlist_list_font;
}
