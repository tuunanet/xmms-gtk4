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

#include <string.h>

#include "../xmms/xmms.h"
#include "../xmms/eq_state.h"

Config cfg;

static gint eq_calls;
static gint eq_on;
static gfloat eq_preamp;
static gfloat eq_bands[EQ_STATE_BANDS];

void input_set_eq(int on, float preamp, float *bands)
{
	gint i;

	eq_calls++;
	eq_on = on;
	eq_preamp = preamp;
	for (i = 0; i < EQ_STATE_BANDS; i++)
		eq_bands[i] = bands[i];
}

static void reset_state(void)
{
	gint i;

	memset(&cfg, 0, sizeof (cfg));
	eq_calls = 0;
	eq_on = -1;
	eq_preamp = 0.0f;
	for (i = 0; i < EQ_STATE_BANDS; i++)
		eq_bands[i] = 0.0f;
}

static void test_set_band_commits_config_and_playback(void)
{
	reset_state();
	cfg.equalizer_active = TRUE;

	equalizerwin_set_band(4, 4.8f);

	g_assert_cmpfloat_with_epsilon(cfg.equalizer_bands[4], 4.8f, 1e-5);
	g_assert_cmpint(eq_calls, ==, 1);
	g_assert_cmpint(eq_on, ==, TRUE);
	g_assert_cmpfloat(eq_preamp, ==, 0.0f);
	g_assert_cmpfloat_with_epsilon(eq_bands[4], 4.8f, 1e-5);
}

static void test_set_band_clamps_and_snaps(void)
{
	reset_state();

	equalizerwin_set_band(0, 80.0f);
	g_assert_cmpfloat(cfg.equalizer_bands[0], ==, 20.0f);

	equalizerwin_set_band(1, -80.0f);
	g_assert_cmpfloat(cfg.equalizer_bands[1], ==, -20.0f);

	equalizerwin_set_band(2, 0.5f);
	g_assert_cmpfloat(cfg.equalizer_bands[2], ==, 0.0f);

	equalizerwin_set_band(3, -0.5f);
	g_assert_cmpfloat(cfg.equalizer_bands[3], ==, 0.0f);

	equalizerwin_set_band(4, 1.6f);
	g_assert_cmpfloat_with_epsilon(cfg.equalizer_bands[4], 1.6f,
				       1e-5);

	g_assert_cmpint(eq_calls, ==, 5);
}

static void test_set_preamp_commits_config_and_playback(void)
{
	gint i;

	reset_state();
	cfg.equalizer_active = TRUE;
	for (i = 0; i < EQ_STATE_BANDS; i++)
		cfg.equalizer_bands[i] = i - 5.0f;

	equalizerwin_set_preamp(-6.4f);

	g_assert_cmpfloat_with_epsilon(cfg.equalizer_preamp, -6.4f, 1e-5);
	g_assert_cmpint(eq_calls, ==, 1);
	g_assert_cmpint(eq_on, ==, TRUE);
	g_assert_cmpfloat_with_epsilon(eq_preamp, -6.4f, 1e-5);
	for (i = 0; i < EQ_STATE_BANDS; i++)
		g_assert_cmpfloat(eq_bands[i], ==, i - 5.0f);
}

static void test_set_values_commits_once(void)
{
	gfloat bands[EQ_STATE_BANDS] = {
		20.0f, 12.0f, 4.0f, 0.0f, -4.0f,
		-8.0f, -12.0f, 80.0f, -80.0f, 1.6f
	};
	gint i;

	reset_state();
	cfg.equalizer_active = TRUE;

	equalizerwin_set_values(8.0f, bands);

	g_assert_cmpint(eq_calls, ==, 1);
	g_assert_cmpfloat(cfg.equalizer_preamp, ==, 8.0f);
	g_assert_cmpfloat(eq_preamp, ==, 8.0f);
	g_assert_cmpfloat(cfg.equalizer_bands[0], ==, 20.0f);
	g_assert_cmpfloat(cfg.equalizer_bands[7], ==, 20.0f);
	g_assert_cmpfloat(cfg.equalizer_bands[8], ==, -20.0f);
	g_assert_cmpfloat_with_epsilon(cfg.equalizer_bands[9], 1.6f, 1e-5);
	for (i = 0; i < EQ_STATE_BANDS; i++)
		g_assert_cmpfloat(eq_bands[i], ==, cfg.equalizer_bands[i]);
}

static void test_set_active_commits_config_and_playback(void)
{
	reset_state();
	cfg.equalizer_preamp = 2.4f;
	cfg.equalizer_bands[0] = -3.2f;

	equalizerwin_set_active(TRUE);

	g_assert_cmpint(cfg.equalizer_active, ==, TRUE);
	g_assert_cmpint(eq_calls, ==, 1);
	g_assert_cmpint(eq_on, ==, TRUE);
	g_assert_cmpfloat(eq_preamp, ==, 2.4f);
	g_assert_cmpfloat(eq_bands[0], ==, -3.2f);
}

static void test_position_mapping_roundtrips(void)
{
	gint position;

	g_assert_cmpint(eq_position_clamp(-1), ==, 0);
	g_assert_cmpint(eq_position_clamp(51), ==, 50);
	g_assert_cmpint(eq_position_clamp(23), ==, 23);
	g_assert_cmpint(eq_position_clamp(24), ==, 25);
	g_assert_cmpint(eq_position_clamp(26), ==, 25);
	g_assert_cmpint(eq_position_clamp(27), ==, 27);

	for (position = 0; position <= 50; position++)
	{
		gfloat value = eq_position_to_value(position);
		gint expected = position;

		if (position >= 24 && position <= 26)
			expected = 25;
		g_assert_cmpint(eq_value_to_position(value), ==, expected);
	}
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);

	g_test_add_func("/eq-state/set-band-commits",
			test_set_band_commits_config_and_playback);
	g_test_add_func("/eq-state/set-band-clamps-and-snaps",
			test_set_band_clamps_and_snaps);
	g_test_add_func("/eq-state/set-preamp-commits",
			test_set_preamp_commits_config_and_playback);
	g_test_add_func("/eq-state/set-values-commits-once",
			test_set_values_commits_once);
	g_test_add_func("/eq-state/set-active-commits",
			test_set_active_commits_config_and_playback);
	g_test_add_func("/eq-state/position-mapping-roundtrips",
			test_position_mapping_roundtrips);

	return g_test_run();
}
