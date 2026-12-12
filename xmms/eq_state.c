/*  XMMS - Cross-platform multimedia player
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

#include "eq_state.h"

static EqStateChangedFunc eq_state_changed;
static gpointer eq_state_changed_data;

void eq_state_set_changed_func(EqStateChangedFunc func, gpointer data)
{
	eq_state_changed = func;
	eq_state_changed_data = data;
}

gint eq_position_clamp(gint position)
{
	if (position < 0)
		return 0;
	if (position > 50)
		return 50;
	if (position >= 24 && position <= 26)
		return 25;
	return position;
}

gint eq_value_to_position(gfloat value)
{
	gint position;

	if (isnan(value))
		value = 0.0f;
	else if (value > 20.0f)
		value = 20.0f;
	else if (value < -20.0f)
		value = -20.0f;

	position = 25 - (gint) round((gdouble) value * 25.0 / 20.0);
	return eq_position_clamp(position);
}

gfloat eq_position_to_value(gint position)
{
	return 20.0 - (((gfloat) position * 20.0) / 25.0);
}

static gfloat eq_state_normalize(gfloat value)
{
	return eq_position_to_value(eq_value_to_position(value));
}

static void eq_state_push(void)
{
	input_set_eq(cfg.equalizer_active, cfg.equalizer_preamp,
		     cfg.equalizer_bands);
}

static void eq_state_emit(void)
{
	eq_state_push();
	if (eq_state_changed)
		eq_state_changed(eq_state_changed_data);
}

void equalizerwin_set_preamp(gfloat preamp)
{
	cfg.equalizer_preamp = eq_state_normalize(preamp);
	eq_state_emit();
}

void equalizerwin_set_band(gint band, gfloat value)
{
	g_return_if_fail(band >= 0 && band < EQ_STATE_BANDS);

	cfg.equalizer_bands[band] = eq_state_normalize(value);
	eq_state_emit();
}

void equalizerwin_set_values(gfloat preamp,
			     const gfloat bands[EQ_STATE_BANDS])
{
	gint i;

	cfg.equalizer_preamp = eq_state_normalize(preamp);
	for (i = 0; i < EQ_STATE_BANDS; i++)
		cfg.equalizer_bands[i] = eq_state_normalize(bands[i]);
	eq_state_emit();
}

void equalizerwin_set_active(gboolean active)
{
	cfg.equalizer_active = active;
	eq_state_emit();
}

void equalizerwin_apply_state(void)
{
	eq_state_push();
}

gfloat equalizerwin_get_preamp(void)
{
	return cfg.equalizer_preamp;
}

gfloat equalizerwin_get_band(gint band)
{
	g_return_val_if_fail(band >= 0 && band < EQ_STATE_BANDS, 0.0f);

	return cfg.equalizer_bands[band];
}
