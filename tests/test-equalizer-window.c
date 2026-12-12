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


#include "../xmms/equalizer_window.c"


Config cfg;

void draw_widget(void *w)
{
	(void) w;
}

void input_set_eq(int on, float preamp, float *bands)
{
	(void) on;
	(void) preamp;
	(void) bands;
}

void mainwin_lock_info_text(gchar * text)
{
	(void) text;
}

void mainwin_release_info_text(void)
{
}


static EqSlider *make_slider(gint position)
{
	EqSlider *es;

	es = (EqSlider *) g_malloc0(sizeof (EqSlider));
	es->es_position = position;
	es->es_band = EQ_STATE_PREAMP;
	return es;
}

static void free_slider(EqSlider * es)
{
	g_free(es);
}

static void place_sliders(void)
{
	gint i;

	equalizerwin_preamp = make_slider(25);
	for (i = 0; i < 10; i++)
		equalizerwin_bands[i] = make_slider(i * 5);
}

static void forget_sliders(void)
{
	gint i;

	free_slider(equalizerwin_preamp);
	equalizerwin_preamp = NULL;
	for (i = 0; i < 10; i++)
	{
		free_slider(equalizerwin_bands[i]);
		equalizerwin_bands[i] = NULL;
	}
}

static void test_slider_mapping(void)
{
	EqSlider *es;

	place_sliders();
	es = make_slider(0);

	eqslider_set_position(es, 20.0f);
	g_assert_cmpint(es->es_position, ==, 0);
	g_assert_cmpfloat(eqslider_get_position(es), ==, 20.0f);

	eqslider_set_position(es, 0.0f);
	g_assert_cmpint(es->es_position, ==, 25);
	g_assert_cmpfloat(eqslider_get_position(es), ==, 0.0f);

	eqslider_set_position(es, -20.0f);
	g_assert_cmpint(es->es_position, ==, 50);
	g_assert_cmpfloat(eqslider_get_position(es), ==, -20.0f);

	eqslider_set_position(es, 100.0f);
	g_assert_cmpint(es->es_position, ==, 0);
	eqslider_set_position(es, -100.0f);
	g_assert_cmpint(es->es_position, ==, 50);

	eqslider_set_position(es, 0.8f);
	g_assert_cmpint(es->es_position, ==, 25);
	eqslider_set_position(es, -0.8f);
	g_assert_cmpint(es->es_position, ==, 25);

	eqslider_set_position(es, -20.0f);
	eqslider_scroll(es, 1);
	g_assert_cmpint(es->es_position, ==, 50);
	eqslider_set_position(es, 20.0f);
	eqslider_scroll(es, -1);
	g_assert_cmpint(es->es_position, ==, 0);
	eqslider_set_position(es, 0.0f);
	eqslider_scroll(es, -1);
	g_assert_cmpint(es->es_position, ==, 23);

	free_slider(es);
	forget_sliders();
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);

	g_test_add_func("/equalizer-window/slider-mapping",
			test_slider_mapping);

	return g_test_run();
}
