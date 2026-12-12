/*  XMMS - Cross-platform multimedia player
 *  Copyright (C) 1998-2002  Peter Alm, Mikael Alm, Olle Hallnas,
 *                           Thomas Nilsson and 4Front Technologies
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

#include "equalizer_internal.h"

#define EQ_SLIDER_DOWN(slider)	eqslider_nudge(slider, -1.6f)
#define EQ_SLIDER_UP(slider)	eqslider_nudge(slider, 1.6f)

gboolean equalizerwin_keypress(GtkWidget * w, WidgetEvent * event,
			       gpointer data)
{
	(void) w;
	(void) data;

	switch (event->keyval)
	{
		case GDK_KEY_Left:
		case GDK_KEY_KP_Left:
			if (cfg.equalizer_shaded)
				mainwin_set_balance_diff(-4);
			else
				mainwin_keypress(mainwin, event, NULL);
			break;
		case GDK_KEY_Right:
		case GDK_KEY_KP_Right:
			if (cfg.equalizer_shaded)
				mainwin_set_balance_diff(4);
			else
				mainwin_keypress(mainwin, event, NULL);
			break;
		case GDK_KEY_quoteleft:
			EQ_SLIDER_UP(equalizerwin_preamp);
			break;
		case GDK_KEY_Tab:
			EQ_SLIDER_DOWN(equalizerwin_preamp);
			break;
		case GDK_KEY_1:
			EQ_SLIDER_UP(equalizerwin_bands[0]);
			break;
		case GDK_KEY_q:
			EQ_SLIDER_DOWN(equalizerwin_bands[0]);
			break;
		case GDK_KEY_2:
			EQ_SLIDER_UP(equalizerwin_bands[1]);
			break;
		case GDK_KEY_w:
			EQ_SLIDER_DOWN(equalizerwin_bands[1]);
			break;
		case GDK_KEY_3:
			EQ_SLIDER_UP(equalizerwin_bands[2]);
			break;
		case GDK_KEY_e:
			EQ_SLIDER_DOWN(equalizerwin_bands[2]);
			break;
		case GDK_KEY_4:
			EQ_SLIDER_UP(equalizerwin_bands[3]);
			break;
		case GDK_KEY_r:
			EQ_SLIDER_DOWN(equalizerwin_bands[3]);
			break;
		case GDK_KEY_5:
			EQ_SLIDER_UP(equalizerwin_bands[4]);
			break;
		case GDK_KEY_t:
			EQ_SLIDER_DOWN(equalizerwin_bands[4]);
			break;
		case GDK_KEY_6:
			EQ_SLIDER_UP(equalizerwin_bands[5]);
			break;
		case GDK_KEY_y:
			EQ_SLIDER_DOWN(equalizerwin_bands[5]);
			break;
		case GDK_KEY_7:
			EQ_SLIDER_UP(equalizerwin_bands[6]);
			break;
		case GDK_KEY_u:
			EQ_SLIDER_DOWN(equalizerwin_bands[6]);
			break;
		case GDK_KEY_8:
			EQ_SLIDER_UP(equalizerwin_bands[7]);
			break;
		case GDK_KEY_i:
			EQ_SLIDER_DOWN(equalizerwin_bands[7]);
			break;
		case GDK_KEY_9:
			EQ_SLIDER_UP(equalizerwin_bands[8]);
			break;
		case GDK_KEY_o:
			EQ_SLIDER_DOWN(equalizerwin_bands[8]);
			break;
		case GDK_KEY_0:
			EQ_SLIDER_UP(equalizerwin_bands[9]);
			break;
		case GDK_KEY_p:
			EQ_SLIDER_DOWN(equalizerwin_bands[9]);
			break;
		default:
			mainwin_keypress(mainwin, event, NULL);
			break;
	}

	return TRUE;
}
