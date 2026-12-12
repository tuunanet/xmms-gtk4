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
#ifndef EQ_STATE_H
#define EQ_STATE_H

#include <glib.h>

#define EQ_STATE_BANDS 10
#define EQ_STATE_PREAMP (-1)

typedef void (*EqStateChangedFunc) (gpointer data);

gint eq_position_clamp(gint position);
gint eq_value_to_position(gfloat value);
gfloat eq_position_to_value(gint position);

void eq_state_set_changed_func(EqStateChangedFunc func, gpointer data);

#endif
