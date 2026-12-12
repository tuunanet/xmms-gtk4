#include "xmms.h"
#include "playlist_internal.h"

#include <string.h>

Config cfg;

void playlist_notify_init(pthread_t main_thread) { (void) main_thread; }
void playlist_notify_list(void) {}
void playlist_notify_position(void) {}
void playlist_notify_check_position(int pos) { (void) pos; }
void playlist_notify_clear(void) {}
void playlist_notify_info_text(void) {}
void playlist_notify_song_info(int rate, int freq, int nch)
{
	(void) rate; (void) freq; (void) nch;
}
void playlist_notify_playback_start(void) {}
void playlist_notify_playback_started(const char *filename) { (void) filename; }
void playlist_notify_set_viewport(int first, int count)
{
	(void) first; (void) count;
}
void playlist_notify_get_viewport(int *first, int *count)
{
	*first = 0;
	*count = 0;
}
void playlist_request_info_scan(void) {}

GList *skinlist = NULL;

gboolean get_input_playing(void) { return FALSE; }
void input_play(char *filename) { (void) filename; }
void input_stop(void) {}
int input_get_time(void) { return -1; }
void scan_skins(void) {}
void load_skin(const gchar *path) { (void) path; }

static GdkRGBA painter_normal_bg = {1.0, 1.0, 1.0, 1.0};
static GdkRGBA painter_selected_bg = {0.0, 1.0, 0.0, 1.0};
static GdkRGBA painter_normal = {0.0, 0.0, 1.0, 1.0};
static GdkRGBA painter_current = {1.0, 1.0, 0.0, 1.0};

GdkRGBA *get_skin_color(SkinColorIndex si)
{
	switch (si)
	{
	case SKIN_PLEDIT_NORMALBG:
		return &painter_normal_bg;
	case SKIN_PLEDIT_SELECTEDBG:
		return &painter_selected_bg;
	case SKIN_PLEDIT_CURRENT:
		return &painter_current;
	default:
		return &painter_normal;
	}
}

static gint current_fheight(void)
{
	BitmapFont *font = playlist_list_get_font();

	g_assert_nonnull(font);
	return bitmap_font_ascent(font) + bitmap_font_descent(font) + 1;
}

static void assert_row_pitch(gint doublesize, gint font_scale,
			     gint expect_fheight, gint expect_pitch)
{
	gint fheight;

	cfg.doublesize = doublesize;
	cfg.use_fontsets = FALSE;
	playlist_list_set_font(XMMS_DEFAULT_PLAYLIST_FONT, font_scale);
	fheight = current_fheight();
	g_assert_cmpint(fheight, ==, expect_fheight);
	g_assert_cmpint(fheight * (cfg.doublesize + 1), ==, expect_pitch);
}

static void assert_default_row_pitch(gint doublesize, gint expect_fheight,
				     gint expect_pitch)
{
	assert_row_pitch(doublesize,
			 util_playlist_font_scale_for_skin_scale(doublesize + 1),
			 expect_fheight, expect_pitch);
}

static void test_row_pitch_1x(void)
{
	assert_row_pitch(0, XMMS_DEFAULT_PLAYLIST_FONT_SCALE, 13, 13);
}

static void test_row_pitch_2x(void)
{
	assert_row_pitch(1, XMMS_DEFAULT_PLAYLIST_FONT_SCALE, 21, 42);
}

static void test_row_pitch_3x(void)
{
	assert_row_pitch(2, XMMS_DEFAULT_PLAYLIST_FONT_SCALE, 21, 63);
}

static void test_default_row_pitch_1x(void)
{
	assert_default_row_pitch(0, 13, 13);
}

static void test_default_row_pitch_2x(void)
{
	assert_default_row_pitch(1, 13, 26);
}

static void test_default_row_pitch_3x(void)
{
	assert_default_row_pitch(2, 13, 39);
}

static guint32 pixel_at(cairo_surface_t *surface, gint x, gint y)
{
	guint32 *data = (guint32 *) cairo_image_surface_get_data(surface);
	gint stride = cairo_image_surface_get_stride(surface) / 4;

	return data[y * stride + x];
}

/*
 * The painter consumes a row snapshot and needs no playlist window, no
 * playlist model, and no X11 window: the test supplies the rows.
 */
static void test_draw_rows_from_snapshot(void)
{
	PlayList_List pl = {0};
	GPtrArray *rows;
	PlaylistRow first = {0};
	PlaylistRow second = {0};
	cairo_surface_t *surface;
	cairo_t *cr;
	gint fheight;

	cfg.use_fontsets = FALSE;
	cfg.show_numbers_in_pl = FALSE;
	playlist_list_set_font(XMMS_DEFAULT_PLAYLIST_FONT,
			       XMMS_DEFAULT_PLAYLIST_FONT_SCALE);
	fheight = current_fheight();

	pl.pl_widget.x = 0;
	pl.pl_widget.y = 0;
	pl.pl_widget.width = 200;
	pl.pl_widget.height = 3 * fheight;

	first.position = 0;
	first.title = "First";
	first.length = -1;
	first.queue_position = -1;
	second.position = 1;
	second.title = "Second";
	second.length = -1;
	second.selected = TRUE;
	second.current = TRUE;
	second.queue_position = -1;

	rows = g_ptr_array_new();
	g_ptr_array_add(rows, &first);
	g_ptr_array_add(rows, &second);

	surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32,
					     pl.pl_widget.width,
					     pl.pl_widget.height);
	cr = cairo_create(surface);
	cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
	cairo_paint(cr);

	playlist_list_draw_rows(cr, &pl, rows);
	cairo_surface_flush(surface);

	g_assert_cmpint(pl.pl_num_visible, ==, 3);
	g_assert_cmphex(pixel_at(surface, 195, 2), ==, 0xffffffff);
	g_assert_cmphex(pixel_at(surface, 195, fheight + 2), ==, 0xff00ff00);

	cairo_destroy(cr);
	cairo_surface_destroy(surface);
	g_ptr_array_free(rows, TRUE);
}

static void clear_playlist(void)
{
	GList *node;

	for (node = playlist; node; node = g_list_next(node))
	{
		PlaylistEntry *entry = node->data;

		g_free(entry->filename);
		g_free(entry->title);
		g_free(entry);
	}
	g_list_free(playlist);
	playlist = NULL;
	g_list_free(shuffle_list);
	shuffle_list = NULL;
	g_list_free(queued_list);
	queued_list = NULL;
	playlist_set_current_locked(NULL);
}

static PlaylistEntry *add_entry(const char *filename, const char *title,
				int length)
{
	PlaylistEntry *entry = g_new0(PlaylistEntry, 1);

	entry->filename = g_strdup(filename);
	entry->title = g_strdup(title);
	entry->length = length;
	playlist = g_list_append(playlist, entry);
	return entry;
}

static void test_snapshot_rows(void)
{
	GPtrArray *rows;
	PlaylistRow *row;
	PlaylistEntry *second;

	clear_playlist();
	add_entry("/tmp/a.mp3", "Bravo", 125000);
	second = add_entry("/tmp/b.mp3", NULL, -1);
	add_entry("/tmp/c.mp3", "Charlie", 65000);
	playlist_queue_position(1);

	rows = playlist_snapshot_rows();
	g_assert_cmpuint(rows->len, ==, 3);

	row = g_ptr_array_index(rows, 0);
	g_assert_cmpint(row->position, ==, 0);
	g_assert_cmpstr(row->filename, ==, "/tmp/a.mp3");
	g_assert_cmpstr(row->title, ==, "Bravo");
	g_assert_cmpint(row->length, ==, 125000);
	g_assert_false(row->selected);
	/* Nothing playing: the first row keeps the legacy current marker. */
	g_assert_true(row->current);
	g_assert_cmpint(row->queue_position, ==, -1);

	row = g_ptr_array_index(rows, 1);
	g_assert_cmpstr(row->title, ==, "b.mp3");
	g_assert_cmpint(row->queue_position, ==, 0);
	playlist_rows_free(rows);

	playlist_set_current_locked(second);
	rows = playlist_snapshot_rows();
	g_assert_false(((PlaylistRow *) g_ptr_array_index(rows, 0))->current);
	g_assert_true(((PlaylistRow *) g_ptr_array_index(rows, 1))->current);
	playlist_rows_free(rows);

	rows = playlist_snapshot_queue();
	g_assert_cmpuint(rows->len, ==, 1);
	row = g_ptr_array_index(rows, 0);
	g_assert_cmpint(row->position, ==, 1);
	g_assert_cmpint(row->queue_position, ==, 0);
	g_assert_true(row->current);
	playlist_rows_free(rows);

	clear_playlist();
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);

	g_test_add_func("/playlist-font-scale/1x", test_row_pitch_1x);
	g_test_add_func("/playlist-font-scale/2x", test_row_pitch_2x);
	g_test_add_func("/playlist-font-scale/3x", test_row_pitch_3x);
	g_test_add_func("/playlist-font-scale/default-1x",
			test_default_row_pitch_1x);
	g_test_add_func("/playlist-font-scale/default-2x",
			test_default_row_pitch_2x);
	g_test_add_func("/playlist-font-scale/default-3x",
			test_default_row_pitch_3x);
	g_test_add_func("/playlist-painter/draw-rows-from-snapshot",
			test_draw_rows_from_snapshot);
	g_test_add_func("/playlist-model/snapshot-rows", test_snapshot_rows);

	return g_test_run();
}
