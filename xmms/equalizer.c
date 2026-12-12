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

#include "eq_presets.h"
#include "eq_presets_ui.h"
#include "equalizer_internal.h"

GtkWidget *equalizerwin;
static SkinnedWindow *equalizer_sw;
extern TButton *mainwin_eq;

cairo_surface_t *equalizerwin_bg;

GList *equalizerwin_wlist = NULL;

static EqPresetStore *equalizer_presets = NULL;

static void equalizerwin_capture_values(gfloat * preamp,
					gfloat bands[EQP_BANDS])
{
	gint i;

	*preamp = cfg.equalizer_preamp;
	for (i = 0; i < EQP_BANDS; i++)
		bands[i] = cfg.equalizer_bands[i];
}

void equalizerwin_set_shape_mask(void)
{
	skinnedwin_set_shape_mask(equalizer_sw);
}

void equalizerwin_set_scale(gint scale_minus_one)
{
	skinnedwin_set_scale(equalizer_sw, scale_minus_one);
}

void equalizerwin_set_shade_menu_cb(gboolean shaded)
{
	skinnedwin_set_shade(equalizer_sw, shaded);
}

void equalizerwin_shade_toggle(void)
{
	equalizerwin_set_shade(!cfg.equalizer_shaded);
}

void equalizerwin_set_shade(gboolean shaded)
{
	skinnedwin_set_shade(equalizer_sw, shaded);
	mainwin_menu_set_checked("opt-eq-shade", shaded);
}

void equalizerwin_raise(void)
{
	skinnedwin_raise(equalizer_sw);
}

void draw_equalizer_window(gboolean force)
{
	skinnedwin_draw(equalizer_sw, force);
}

static gint eq_skin_width(void)
{
	return 275;
}

static gint eq_skin_height(void)
{
	return 116;
}

static gint eq_scale(void)
{
	return EQUALIZER_SCALE + 1;
}

static void eq_shown(SkinnedWindow * sw)
{
	(void) sw;

	tbutton_set_toggled(mainwin_eq, TRUE);
	hint_set_always(cfg.always_on_top);
	hint_set_sticky(cfg.sticky);
	hint_set_skip_winlist(equalizerwin);
}

static void eq_apply_scale(SkinnedWindow * sw)
{
	skinnedwin_set_scale(sw, cfg.doublesize);
}

static void eq_hidden(SkinnedWindow * sw)
{
	(void) sw;

	tbutton_set_toggled(mainwin_eq, FALSE);
}

int equalizerwin_delete(GtkWidget * w, gpointer data)
{
	(void) w;
	(void) data;

	equalizerwin_show(FALSE);
	return TRUE;
}

static void eq_connect_events(SkinnedWindow * sw, GtkWidget * window,
			      GtkWidget * area)
{
	EqPresetUi ui;

	(void) sw;

	equalizerwin = window;
	hint_set_skip_winlist(window);

	ui.store = equalizer_presets;
	ui.anchor = area;
	ui.parent = GTK_WINDOW(window);
	ui.apply = equalizerwin_set_values;
	ui.capture = equalizerwin_capture_values;
	eqpresets_ui_attach(&ui);

	widget_connect_close(window, equalizerwin_delete, NULL);
	widget_connect_click(window, equalizerwin_press, equalizerwin_release,
			     NULL);
	widget_connect_motion(window, equalizerwin_motion, NULL);
	widget_connect_scroll(window, equalizerwin_scroll_event, NULL);
	widget_connect_focus(window, equalizerwin_focus_in,
			     equalizerwin_focus_out, NULL);
	widget_connect_key(window, equalizerwin_keypress, NULL);
}

static const SkinnedWindowSpec equalizer_spec = {
	.title = "XMMS Equalizer",
	.xclass = "XMMS_Equalizer",
	.role = SKINNED_ROLE_EQUALIZER,
	.resizable = FALSE,
	.gtk_shade_resize = FALSE,
	.draw_on_decorated_show = TRUE,
	.draw_on_recreate = FALSE,
	.shape_on_configure = FALSE,
	.shape_on_show = FALSE,
	.shape_requires_visible = FALSE,
	.raise_on_show = FALSE,
	.raise_requires_visible = TRUE,
	.use_present_for_raise = TRUE,
	.set_default_size_on_show = TRUE,
	.mask = SKINNED_MASK_EQ,
	.shade_height = 14,
	.skin_width = eq_skin_width,
	.skin_height = eq_skin_height,
	.scale = eq_scale,
	.shaded = &cfg.equalizer_shaded,
	.visible = &cfg.equalizer_visible,
	.pos_x = &cfg.equalizer_x,
	.pos_y = &cfg.equalizer_y,
	.surface = &equalizerwin_bg,
	.widgets = &equalizerwin_wlist,
	.paint_bg = eq_paint_bg,
	.apply_shade = eq_apply_shade,
	.apply_scale = eq_apply_scale,
	.shown = eq_shown,
	.hidden = eq_hidden,
	.connect_events = eq_connect_events
};

void equalizerwin_create(void)
{
	equalizer_presets = eqp_store_new();
	eqp_store_load(equalizer_presets);

	equalizer_sw = skinnedwin_create(&equalizer_spec);
	equalizerwin_create_widgets();
}

void equalizerwin_recreate(void)
{
	skinnedwin_recreate(equalizer_sw);
}

void equalizerwin_show(gboolean show)
{
	skinnedwin_show(equalizer_sw, show);
	mainwin_menu_set_checked("gen-show-eq", show);
}

void equalizerwin_real_show(void)
{
	skinnedwin_real_show(equalizer_sw);
}

void equalizerwin_real_hide(void)
{
	skinnedwin_real_hide(equalizer_sw);
}

void equalizerwin_load_auto_preset(gchar * filename)
{
	gfloat preamp, bands[EQP_BANDS];

	if (!cfg.equalizer_autoload)
		return;

	g_return_if_fail(filename != NULL);

	equalizerwin_capture_values(&preamp, bands);
	if (eqp_store_load_auto(equalizer_presets, filename,
				cfg.eqpreset_extension, cfg.eqpreset_default_file,
				&preamp, bands))
		equalizerwin_set_values(preamp, bands);
}

void equalizerwin_record_position(void)
{
	skinnedwin_record_position(equalizer_sw);
}

void equalizerwin_queue_redraw(void)
{
	skinnedwin_queue_redraw(equalizer_sw);
}
