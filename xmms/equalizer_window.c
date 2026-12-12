/*  XMMS - Cross-platform multimedia player
 *  Copyright (C) 1998-2002  Peter Alm, Mikael Alm, Olle Hallnas,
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
#include "xmms.h"

#include "eq_presets_ui.h"
#include "eq_state.h"
#include "equalizer_internal.h"

static TButton *equalizerwin_on, *equalizerwin_auto;
static PButton *equalizerwin_presets, *equalizerwin_shade;
PButton *equalizerwin_close;
static EqGraph *equalizerwin_graph;
static HSlider *equalizerwin_volume, *equalizerwin_balance;

EqSlider *equalizerwin_preamp, *equalizerwin_bands[10];

gboolean equalizerwin_focus = FALSE;

void eq_apply_shade(SkinnedWindow * sw, gboolean shaded)
{
	(void) sw;

	if (shaded)
	{
		pbutton_set_button_data(equalizerwin_shade, -1, 3, -1, 47);
		pbutton_set_skin_index1(equalizerwin_shade, SKIN_EQ_EX);
		pbutton_set_button_data(equalizerwin_close, 11, 38, 11, 47);
		pbutton_set_skin_index(equalizerwin_close, SKIN_EQ_EX);
		show_widget(equalizerwin_volume);
		show_widget(equalizerwin_balance);
	}
	else
	{
		pbutton_set_button_data(equalizerwin_shade, -1, 137, -1, 38);
		pbutton_set_skin_index1(equalizerwin_shade, SKIN_EQMAIN);
		pbutton_set_button_data(equalizerwin_close, 0, 116, 0, 125);
		pbutton_set_skin_index(equalizerwin_close, SKIN_EQMAIN);
		hide_widget(equalizerwin_volume);
		hide_widget(equalizerwin_balance);
	}
}

void eq_paint_bg(SkinnedWindow * sw, cairo_t * cr)
{
	(void) sw;

	skin_draw_pixmap(cr, SKIN_EQMAIN, 0, 0, 0, 0, 275, 116);
	if (equalizerwin_focus || !cfg.dim_titlebar)
	{
		if (!cfg.equalizer_shaded)
			skin_draw_pixmap(cr, SKIN_EQMAIN, 0, 134, 0, 0, 275, 14);
		else
			skin_draw_pixmap(cr, SKIN_EQ_EX, 0, 0, 0, 0, 275, 14);
	}
	else
	{
		if (!cfg.equalizer_shaded)
			skin_draw_pixmap(cr, SKIN_EQMAIN, 0, 149, 0, 0, 275, 14);
		else
			skin_draw_pixmap(cr, SKIN_EQ_EX, 0, 15, 0, 0, 275, 14);
	}
}

static void equalizerwin_state_changed(gpointer data)
{
	gint i;

	(void) data;

	eqslider_set_position(equalizerwin_preamp, cfg.equalizer_preamp);
	for (i = 0; i < EQ_STATE_BANDS; i++)
		eqslider_set_position(equalizerwin_bands[i],
				      cfg.equalizer_bands[i]);
	draw_widget(equalizerwin_graph);
}

static void equalizerwin_on_pushed(gboolean toggled)
{
	equalizerwin_set_active(toggled);
}

static void equalizerwin_presets_pushed(void)
{
	WidgetEvent event = { 0 };
	gint x_root = 0, y_root = 0, origin_x = 0, origin_y = 0;
	GdkRectangle pointing;

	widget_event_update_pointer(equalizerwin, &event);
	x_root = (gint) event.x_root;
	y_root = (gint) event.y_root;

	widget_surface_root_origin(equalizerwin, &origin_x, &origin_y);
	pointing.x = x_root - origin_x;
	pointing.y = y_root - origin_y;
	pointing.width = 1;
	pointing.height = 1;
	eqpresets_ui_popup(&pointing);
}

static void equalizerwin_auto_pushed(gboolean toggled)
{
	cfg.equalizer_autoload = toggled;
}

static gboolean inside_sensitive_widgets(gint x, gint y)
{
	return (inside_widget(x, y, equalizerwin_on) ||
		inside_widget(x, y, equalizerwin_auto) ||
		inside_widget(x, y, equalizerwin_presets) ||
		inside_widget(x, y, equalizerwin_close) ||
		inside_widget(x, y, equalizerwin_shade) ||
		inside_widget(x, y, equalizerwin_preamp) ||
		inside_widget(x, y, equalizerwin_bands[0]) ||
		inside_widget(x, y, equalizerwin_bands[1]) ||
		inside_widget(x, y, equalizerwin_bands[2]) ||
		inside_widget(x, y, equalizerwin_bands[3]) ||
		inside_widget(x, y, equalizerwin_bands[4]) ||
		inside_widget(x, y, equalizerwin_bands[5]) ||
		inside_widget(x, y, equalizerwin_bands[6]) ||
		inside_widget(x, y, equalizerwin_bands[7]) ||
		inside_widget(x, y, equalizerwin_bands[8]) ||
		inside_widget(x, y, equalizerwin_bands[9]) ||
		inside_widget(x, y, equalizerwin_volume) ||
		inside_widget(x, y, equalizerwin_balance));
}

gboolean equalizerwin_scroll_event(GtkWidget * widget, WidgetEvent * event,
				   gpointer callback_data)
{
	EqSlider *sliders[11];
	gint i, dir, x, y;

	(void) widget;
	(void) callback_data;

	if (cfg.equalizer_shaded)
		return FALSE;

	if (event->direction == GDK_SCROLL_UP)
		dir = -1;
	else if (event->direction == GDK_SCROLL_DOWN)
		dir = 1;
	else
		return FALSE;

	x = event->x;
	y = event->y;
	x /= util_to_logical_scale(EQUALIZER_SCALE + 1);
	y /= util_to_logical_scale(EQUALIZER_SCALE + 1);

	sliders[0] = equalizerwin_preamp;
	for (i = 0; i < 10; i++)
		sliders[i + 1] = equalizerwin_bands[i];
	for (i = 0; i < 11; i++)
	{
		if (inside_widget(x, y, &sliders[i]->es_widget))
		{
			eqslider_scroll(sliders[i], dir);
			return TRUE;
		}
	}
	return FALSE;
}

void equalizerwin_press(GtkWidget * widget, WidgetEvent * event,
			gpointer callback_data)
{
	(void) callback_data;

	event->x /= util_to_logical_scale(EQUALIZER_SCALE + 1);
	event->y /= util_to_logical_scale(EQUALIZER_SCALE + 1);

	if (event->button == 1 && event->n_press == 1 &&
	    ((cfg.easy_move || cfg.equalizer_shaded || event->y < 14) &&
	     !inside_sensitive_widgets(event->x, event->y)))
	{
		equalizerwin_raise();
		dock_move_press(dock_window_list, equalizerwin, event, FALSE);
	}
	else if (event->button == 1 && event->n_press == 2 && event->y < 14)
	{
		equalizerwin_set_shade(!cfg.equalizer_shaded);
		if (dock_is_moving(equalizerwin))
			dock_move_release(equalizerwin);
	}
	else if (event->button == 3 &&
		 !(inside_widget(event->x, event->y, equalizerwin_on) ||
		   inside_widget(event->x, event->y, equalizerwin_auto)))
	{
		util_menu_popup(mainwin_general_menu, event->x_root,
				event->y_root + 2);
	}
	else
	{
		handle_press_cb(equalizerwin_wlist, widget, event);
		draw_equalizer_window(FALSE);
	}
}

void equalizerwin_motion(GtkWidget * widget, WidgetEvent * event,
			 gpointer callback_data)
{
	(void) callback_data;

	event->x /= util_to_logical_scale(EQUALIZER_SCALE + 1);
	event->y /= util_to_logical_scale(EQUALIZER_SCALE + 1);
	if (dock_is_moving(equalizerwin))
	{
		dock_move_motion(equalizerwin, event);
	}
	else
	{
		handle_motion_cb(equalizerwin_wlist, widget, event);
		draw_main_window(FALSE);
	}
}

void equalizerwin_release(GtkWidget * widget, WidgetEvent * event,
			  gpointer callback_data)
{
	(void) callback_data;

	if (dock_is_moving(equalizerwin))
	{
		dock_move_release(equalizerwin);
	}
	else
	{
		handle_release_cb(equalizerwin_wlist, widget, event);
		draw_equalizer_window(FALSE);
	}
}

void equalizerwin_focus_in(GtkWidget * widget, WidgetEvent * event,
			   gpointer callback_data)
{
	(void) widget;
	(void) event;
	(void) callback_data;

	equalizerwin_close->pb_allow_draw = TRUE;
	equalizerwin_shade->pb_allow_draw = TRUE;
	equalizerwin_focus = TRUE;
	draw_equalizer_window(TRUE);
}

void equalizerwin_focus_out(GtkWidget * widget, WidgetEvent * event,
			    gpointer callback_data)
{
	(void) widget;
	(void) event;
	(void) callback_data;

	equalizerwin_close->pb_allow_draw = FALSE;
	equalizerwin_shade->pb_allow_draw = FALSE;
	equalizerwin_focus = FALSE;
	draw_equalizer_window(TRUE);
}

static gint equalizerwin_volume_frame_cb(gint pos)
{
	if (equalizerwin_volume)
	{
		if (pos < 32)
			equalizerwin_volume->hs_knob_nx = equalizerwin_volume->hs_knob_px = 1;
		else if (pos < 63)
			equalizerwin_volume->hs_knob_nx = equalizerwin_volume->hs_knob_px = 4;
		else
			equalizerwin_volume->hs_knob_nx = equalizerwin_volume->hs_knob_px = 7;
	}
	return 1;
}

static void equalizerwin_volume_motion_cb(gint pos)
{
	gint v = (gint) rint(pos * 100 / 94.0);

	mainwin_adjust_volume_motion(v);
	mainwin_set_volume_slider(v);
}

static void equalizerwin_volume_release_cb(gint pos)
{
	(void) pos;

	mainwin_adjust_volume_release();
}

static gint equalizerwin_balance_frame_cb(gint pos)
{
	if (equalizerwin_balance)
	{
		if (pos < 13)
			equalizerwin_balance->hs_knob_nx = equalizerwin_balance->hs_knob_px = 11;
		else if (pos < 26)
			equalizerwin_balance->hs_knob_nx = equalizerwin_balance->hs_knob_px = 14;
		else
			equalizerwin_balance->hs_knob_nx = equalizerwin_balance->hs_knob_px = 17;
	}

	return 1;
}

static void equalizerwin_balance_motion_cb(gint pos)
{
	gint b;

	pos = MIN(pos, 38);
	b = (gint) rint((pos - 19) * 100 / 19.0);
	mainwin_adjust_balance_motion(b);
	mainwin_set_balance_slider(b);
}

static void equalizerwin_balance_release_cb(gint pos)
{
	(void) pos;

	mainwin_adjust_balance_release();
}

void equalizerwin_set_balance_slider(gint percent)
{
	hslider_set_position(equalizerwin_balance,
			     (gint) rint((percent * 19 / 100.0) + 19));
}

void equalizerwin_set_volume_slider(gint percent)
{
	hslider_set_position(equalizerwin_volume,
			     (gint) rint(percent * 94 / 100.0));
}

static void equalizerwin_close_cb(void)
{
	equalizerwin_show(FALSE);
}

void equalizerwin_create_widgets(void)
{
	int i;

	equalizerwin_on = create_tbutton(&equalizerwin_wlist, equalizerwin_bg,
					 14, 18, 25, 12, 10, 119, 128, 119,
					 69, 119, 187, 119,
					 equalizerwin_on_pushed, SKIN_EQMAIN);
	tbutton_set_toggled(equalizerwin_on, cfg.equalizer_active);
	equalizerwin_auto = create_tbutton(&equalizerwin_wlist, equalizerwin_bg,
					   39, 18, 33, 12, 35, 119, 153, 119,
					   94, 119, 212, 119,
					   equalizerwin_auto_pushed, SKIN_EQMAIN);
	tbutton_set_toggled(equalizerwin_auto, cfg.equalizer_autoload);
	equalizerwin_presets = create_pbutton(&equalizerwin_wlist,
					      equalizerwin_bg, 217, 18, 44, 12,
					      224, 164, 224, 176,
					      equalizerwin_presets_pushed,
					      SKIN_EQMAIN);
	equalizerwin_close = create_pbutton(&equalizerwin_wlist,
					    equalizerwin_bg, 264, 3, 9, 9, 0,
					    116, 0, 125,
					    equalizerwin_close_cb, SKIN_EQMAIN);
	equalizerwin_close->pb_allow_draw = FALSE;

	equalizerwin_shade = create_pbutton_ex(&equalizerwin_wlist,
					       equalizerwin_bg, 254, 3, 9, 9,
					       254, 137, 1, 38,
					       equalizerwin_shade_toggle,
					       SKIN_EQMAIN, SKIN_EQ_EX);
	equalizerwin_shade->pb_allow_draw = FALSE;

	equalizerwin_graph = create_eqgraph(&equalizerwin_wlist,
					    equalizerwin_bg, 86, 17);
	equalizerwin_preamp = create_eqslider(&equalizerwin_wlist,
					      equalizerwin_bg, 21, 38,
					      EQ_STATE_PREAMP);
	eqslider_set_position(equalizerwin_preamp, cfg.equalizer_preamp);
	for (i = 0; i < EQ_STATE_BANDS; i++)
	{
		equalizerwin_bands[i] = create_eqslider(&equalizerwin_wlist,
							equalizerwin_bg,
							78 + (i * 18), 38,
							i);
		eqslider_set_position(equalizerwin_bands[i],
				      cfg.equalizer_bands[i]);
	}
	eq_state_set_changed_func(equalizerwin_state_changed, NULL);
	equalizerwin_set_values(cfg.equalizer_preamp, cfg.equalizer_bands);

	equalizerwin_volume = create_hslider(&equalizerwin_wlist,
					     equalizerwin_bg, 61, 4, 97, 8, 1,
					     30, 1, 30, 3, 7, 4, 61, 0, 94,
					     equalizerwin_volume_frame_cb,
					     equalizerwin_volume_motion_cb,
					     equalizerwin_volume_release_cb,
					     SKIN_EQ_EX);
	equalizerwin_balance = create_hslider(&equalizerwin_wlist,
					      equalizerwin_bg, 164, 4, 42, 8,
					      11, 30, 11, 30, 3, 7, 4, 164, 0,
					      39,
					      equalizerwin_balance_frame_cb,
					      equalizerwin_balance_motion_cb,
					      equalizerwin_balance_release_cb,
					      SKIN_EQ_EX);

	if (!cfg.equalizer_shaded)
	{
		hide_widget(equalizerwin_volume);
		hide_widget(equalizerwin_balance);
	}
	else
	{
		pbutton_set_button_data(equalizerwin_shade, -1, 3, -1, 47);
		pbutton_set_skin_index1(equalizerwin_shade, SKIN_EQ_EX);
		pbutton_set_button_data(equalizerwin_close, 11, 38, 11, 47);
		pbutton_set_skin_index(equalizerwin_close, SKIN_EQ_EX);
	}
}
