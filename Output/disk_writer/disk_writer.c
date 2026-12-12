/*  XMMS - Cross-platform multimedia player
 *  Copyright (C) 1998-2004  Peter Alm, Mikael Alm, Olle Hallnas,
 *                           Thomas Nilsson and 4Front Technologies
 *  Copyright (C) 1999-2004  Haavard Kvaalen
 *
 *  File name suffix option added by Heikki Orsila 2003
 *  <heikki.orsila@iki.fi> (no copyrights claimed)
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

#include "config.h"

#include "xmms/i18n.h"
#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>

#include "xmms/plugin.h"
#include "libxmms/xmmsctrl.h"
#include "libxmms/dirbrowser.h"
#include "libxmms/configfile.h"
#include "libxmms/util.h"
#include "output_core.h"

struct wavhead
{
	guint32 main_chunk;
	guint32 length;
	guint32 chunk_type;
	guint32 sub_chunk;
	guint32 sc_len;
	guint16 format;
	guint16 modus;
	guint32 sample_fq;
	guint32 byte_p_sec;
	guint16 byte_p_spl;
	guint16 bit_p_spl;
	guint32 data_chunk;
	guint32 data_length;
};

typedef struct
{
	FILE *file;
	AFormat format;
	int frequency;
	int channels;
	OutputCoreFormat input;
	OutputCoreFormat wav;
} DiskState;

static DiskState disk_state;
static output_core *core;

static GtkWidget *configure_win = NULL, *configure_vbox;
static GtkWidget *path_hbox, *path_label, *path_entry, *path_browse, *path_dirbrowser = NULL;
static GtkWidget *configure_separator;
static GtkWidget *configure_bbox, *configure_ok, *configure_cancel;

static GtkWidget *use_suffix_toggle = NULL;
static gboolean use_suffix = FALSE;

static gchar *file_path = NULL;
static struct wavhead header;
gint ctrlsocket_get_session_id(void);

static void disk_init(void);
static gint disk_open(AFormat fmt, gint rate, gint nch);
static void disk_write(void *ptr, gint length);
static void disk_close(void);
static void disk_flush(gint time);
static void disk_pause(short p);
static gint disk_free(void);
static gint disk_playing(void);
static gint disk_get_written_time(void);
static gint disk_get_output_time(void);
static void disk_configure(void);

OutputPlugin disk_op =
{
	NULL,
	NULL,
	NULL,
	disk_init,
	NULL,
	disk_configure,
	NULL,
	NULL,
	disk_open,
	disk_write,
	disk_close,
	disk_flush,
	disk_pause,
	disk_free,
	disk_playing,
	disk_get_output_time,
	disk_get_written_time,
};

OutputPlugin *get_oplugin_info(void)
{
	disk_op.description = g_strdup_printf(_("Disk Writer Plugin %s"), VERSION);
	return &disk_op;
}

static void disk_init(void)
{
	ConfigFile *cfgfile;

	cfgfile = xmms_cfg_open_default_file();
	if (cfgfile)
	{
		xmms_cfg_read_string(cfgfile, "disk_writer", "file_path", &file_path);
		xmms_cfg_read_boolean(cfgfile, "disk_writer", "use_suffix", &use_suffix);
		xmms_cfg_free(cfgfile);
	}

	if (!file_path)
		file_path = g_strdup(g_get_home_dir());
}

static OutputSampleKind disk_sample_kind(AFormat fmt)
{
	switch (fmt)
	{
		case FMT_U8:
			return OUTPUT_SAMPLE_U8;
		case FMT_S8:
			return OUTPUT_SAMPLE_S8;
		case FMT_U16_LE:
		case FMT_U16_BE:
		case FMT_U16_NE:
			return OUTPUT_SAMPLE_U16;
		default:
			return OUTPUT_SAMPLE_S16;
	}
}

static gboolean disk_native_endian(AFormat fmt)
{
	if (fmt == FMT_S16_LE || fmt == FMT_U16_LE)
		return G_BYTE_ORDER == G_LITTLE_ENDIAN;
	if (fmt == FMT_S16_BE || fmt == FMT_U16_BE)
		return G_BYTE_ORDER == G_BIG_ENDIAN;
	return TRUE;
}

static int disk_write_chunk(void *ctx, const char *buf, int len)
{
	DiskState *state = ctx;

	if (!state->file)
		return 0;

	return (int) fwrite(buf, 1, len, state->file);
}

static void disk_effect_get_format(void *ctx, OutputCoreFormat *fmt)
{
	DiskState *state = ctx;

	*fmt = state->input;
}

static int disk_effect_process(void *ctx, gpointer *data, int len)
{
	DiskState *state = ctx;
	EffectPlugin *ep = get_current_effect_plugin();

	if (effects_enabled() && ep && ep->mod_samples)
		len = ep->mod_samples(data, len, state->format,
				      state->frequency, state->channels);

	output_core_convert(*data, len, &state->input, &state->wav);
	return len;
}

static const OutputCoreOps disk_ops = {
	.write_chunk = disk_write_chunk,
};

static const OutputCoreEffectOps disk_effect_ops = {
	.get_format = disk_effect_get_format,
	.process = disk_effect_process,
};

static gint disk_open(AFormat fmt, gint rate, gint nch)
{
	gchar *filename, *title, *temp;
	gint pos;
	OutputCoreFormat in, effect, wav;
	OutputSampleKind sample;
	gboolean eight_bit;
	int sample_bytes;

	if (xmms_check_realtime_priority())
	{
		xmms_show_message(_("Error"),
				  _("You cannot use the Disk Writer plugin\n"
				    "when you're running in realtime mode."),
				  _("OK"), FALSE, NULL, NULL);
		return 0;
	}

	pos = xmms_remote_get_playlist_pos(ctrlsocket_get_session_id());
	title = xmms_remote_get_playlist_file(ctrlsocket_get_session_id(), pos);
	if (!use_suffix) {
		if (title != NULL && (temp = strrchr(title, '.')) != NULL) {
			*temp = '\0';
		}
	}
	if (title == NULL || strlen(g_basename(title)) == 0)
	{
		g_free(title);
		title = xmms_remote_get_playlist_title(ctrlsocket_get_session_id(), pos);
		while (title != NULL && (temp = strchr(title, '/')) != NULL)
			*temp = '-';

		if (title == NULL || strlen(g_basename(title)) == 0)
		{
			g_free(title);
			title = g_strdup_printf("xmms-%d", pos);
		}
	}
	filename = g_strdup_printf("%s/%s.wav", file_path, g_basename(title));
	g_free(title);

	disk_state.file = fopen(filename, "wb");
	g_free(filename);

	if (!disk_state.file)
		return 0;

	memcpy(&header.main_chunk, "RIFF", 4);
	header.length = GUINT32_TO_LE(0);
	memcpy(&header.chunk_type, "WAVE", 4);
	memcpy(&header.sub_chunk, "fmt ", 4);
	header.sc_len = GUINT32_TO_LE(16);
	header.format = GUINT16_TO_LE(1);
	header.modus = GUINT16_TO_LE(nch);
	header.sample_fq = GUINT32_TO_LE(rate);
	if (fmt == FMT_U8 || fmt == FMT_S8)
		header.bit_p_spl = GUINT16_TO_LE(8);
	else
		header.bit_p_spl = GUINT16_TO_LE(16);
	header.byte_p_sec = GUINT32_TO_LE(rate * header.modus * (GUINT16_FROM_LE(header.bit_p_spl) / 8));
	header.byte_p_spl = GUINT16_TO_LE((GUINT16_FROM_LE(header.bit_p_spl) / (8 / nch)));
	memcpy(&header.data_chunk, "data", 4);
	header.data_length = GUINT32_TO_LE(0);
	fwrite(&header, sizeof (struct wavhead), 1, disk_state.file);

	disk_state.format = fmt;
	disk_state.frequency = rate;
	disk_state.channels = nch;
	eight_bit = fmt == FMT_U8 || fmt == FMT_S8;
	sample_bytes = eight_bit ? 1 : 2;
	sample = eight_bit ? OUTPUT_SAMPLE_U8 : OUTPUT_SAMPLE_S16;

	output_core_format_set(&in, fmt, rate, nch, rate * nch * sample_bytes,
			       disk_sample_kind(fmt),
			       disk_native_endian(fmt));
	output_core_format_set(&effect, fmt, rate, nch,
			       rate * nch * sample_bytes,
			       disk_sample_kind(fmt),
			       disk_native_endian(fmt));
	output_core_format_set(&wav, 0, rate, nch, rate * nch * sample_bytes,
			       sample,
			       G_BYTE_ORDER == G_LITTLE_ENDIAN);
	disk_state.input = in;
	disk_state.wav = wav;

	if (!core)
	{
		core = output_core_new(&disk_ops, &disk_state);
		output_core_set_effects(core, &disk_effect_ops, &disk_state);
	}
	output_core_set_formats(core, &in, &effect, &wav);
	output_core_set_written_bps(core, in.bps);

	if (!output_core_start(core, 64 * 1024, 0, 0, 8192, FALSE, TRUE))
	{
		disk_close();
		return 0;
	}

	return 1;
}

static void disk_write(void *ptr, gint length)
{
	if (core)
		output_core_write(core, ptr, length);
}

static void disk_close(void)
{
	guint64 written = 0;

	if (core)
	{
		output_core_pause(core, FALSE);
		if (!output_core_drain(core))
			g_warning("disk_writer: drain failed; output truncated");
		output_core_stop(core);
		written = output_core_output_bytes(core);
		output_core_destroy(core);
		core = NULL;
	}

	if (disk_state.file)
	{
		header.length = GUINT32_TO_LE(written + sizeof (struct wavhead) - 8);

		header.data_length = GUINT32_TO_LE(written);
		fseek(disk_state.file, 0, SEEK_SET);
		fwrite(&header, sizeof (struct wavhead), 1, disk_state.file);

		fclose(disk_state.file);
		disk_state.file = NULL;
	}
}

static void disk_flush(gint time)
{
}

static void disk_pause(short p)
{
	if (core)
		output_core_pause(core, p);
}

static gint disk_free(void)
{
	if (!core)
		return 0;
	return output_core_free(core);
}

static gint disk_playing(void)
{
	if (!core)
		return 0;
	return output_core_playing(core);
}

static gint disk_get_written_time(void)
{
	if (!core)
		return 0;
	return output_core_written_time(core);
}

static gint disk_get_output_time(void)
{
	if (!core)
		return 0;
	return output_core_output_time(core);
}

static void path_dirbrowser_cb(gchar * dir)
{
	gtk_editable_set_text(GTK_EDITABLE(path_entry), dir);
}

static void path_dirbrowser_destroyed(GtkWidget * widget, gpointer data)
{
	*(GtkWidget **) data = NULL;
}

static void path_browse_cb(GtkWidget * w, gpointer data)
{
	if (!path_dirbrowser)
	{
		path_dirbrowser = xmms_create_dir_browser(_("Select the directory where you want to store the output files:"), file_path, GTK_SELECTION_SINGLE, path_dirbrowser_cb);
		g_signal_connect(path_dirbrowser, "destroy",
				 G_CALLBACK(path_dirbrowser_destroyed),
				 &path_dirbrowser);
		gtk_window_set_transient_for(GTK_WINDOW(path_dirbrowser), GTK_WINDOW(configure_win));
		gtk_window_present(GTK_WINDOW(path_dirbrowser));
	}
}

static void configure_ok_cb(gpointer data)
{
	ConfigFile *cfgfile;

	if (file_path)
		g_free(file_path);
	file_path = g_strdup(gtk_editable_get_text(GTK_EDITABLE(path_entry)));

	use_suffix =
		gtk_check_button_get_active(GTK_CHECK_BUTTON(use_suffix_toggle));

	cfgfile = xmms_cfg_open_default_file();
	if (!cfgfile)
		cfgfile = xmms_cfg_new();

	xmms_cfg_write_string(cfgfile, "disk_writer", "file_path", file_path);
	xmms_cfg_write_boolean(cfgfile, "disk_writer", "use_suffix", use_suffix);
	xmms_cfg_write_default_file(cfgfile);
	xmms_cfg_free(cfgfile);

	gtk_window_destroy(GTK_WINDOW(configure_win));
	if (path_dirbrowser)
		gtk_window_destroy(GTK_WINDOW(path_dirbrowser));
}

static void configure_destroy(GtkWidget * widget, gpointer data)
{
	if (path_dirbrowser)
		gtk_window_destroy(GTK_WINDOW(path_dirbrowser));
}

static void configure_destroyed(GtkWidget * widget, gpointer data)
{
	*(GtkWidget **) data = NULL;
}

static void disk_configure(void)
{
	if (!configure_win)
	{
		configure_win = gtk_window_new();

		g_signal_connect(configure_win, "destroy",
				 G_CALLBACK(configure_destroy), NULL);
		g_signal_connect(configure_win, "destroy",
				 G_CALLBACK(configure_destroyed),
				 &configure_win);
		gtk_window_set_title(GTK_WINDOW(configure_win), _("Disk Writer Configuration"));

		configure_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
		gtk_widget_set_margin_start(configure_vbox, 10);
		gtk_widget_set_margin_end(configure_vbox, 10);
		gtk_widget_set_margin_top(configure_vbox, 10);
		gtk_widget_set_margin_bottom(configure_vbox, 10);
		gtk_window_set_child(GTK_WINDOW(configure_win), configure_vbox);

		path_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
		gtk_box_append(GTK_BOX(configure_vbox), path_hbox);

		path_label = gtk_label_new(_("Path:"));
		gtk_box_append(GTK_BOX(path_hbox), path_label);

		path_entry = gtk_entry_new();
		if (file_path)
			gtk_editable_set_text(GTK_EDITABLE(path_entry), file_path);
		gtk_widget_set_size_request(path_entry, 200, -1);
		gtk_box_append(GTK_BOX(path_hbox), path_entry);
		gtk_widget_set_hexpand(path_entry, TRUE);
		gtk_widget_set_vexpand(path_entry, TRUE);

		path_browse = gtk_button_new_with_label(_("Browse"));
		g_signal_connect(path_browse, "clicked",
				 G_CALLBACK(path_browse_cb), NULL);
		gtk_box_append(GTK_BOX(path_hbox), path_browse);

		use_suffix_toggle = gtk_check_button_new_with_label(_("Don't strip file name extension"));
		gtk_check_button_set_active(GTK_CHECK_BUTTON(use_suffix_toggle), use_suffix);
		gtk_box_append(GTK_BOX(configure_vbox), use_suffix_toggle);
		gtk_widget_set_tooltip_text(use_suffix_toggle, "If enabled, the extension from the original filename will not be stripped before adding the .wav extension to the end.");

		configure_separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
		gtk_box_append(GTK_BOX(configure_vbox), configure_separator);

		configure_bbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
		gtk_box_set_homogeneous(GTK_BOX(configure_bbox), TRUE);
		gtk_widget_set_halign(configure_bbox, GTK_ALIGN_END);
		gtk_box_append(GTK_BOX(configure_vbox), configure_bbox);

		configure_ok = gtk_button_new_with_label(_("OK"));
		g_signal_connect(configure_ok, "clicked",
				 G_CALLBACK(configure_ok_cb), NULL);
		gtk_box_append(GTK_BOX(configure_bbox), configure_ok);
		gtk_window_set_default_widget(GTK_WINDOW(configure_win),
					      configure_ok);

		configure_cancel = gtk_button_new_with_label(_("Cancel"));
		g_signal_connect_swapped(configure_cancel, "clicked",
					 G_CALLBACK(gtk_window_destroy),
					 configure_win);
		gtk_box_append(GTK_BOX(configure_bbox), configure_cancel);

		gtk_window_present(GTK_WINDOW(configure_win));
	}
}
