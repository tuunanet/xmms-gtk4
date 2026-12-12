#include <gtk/gtk.h>
#include "prefplugin.h"

typedef struct {
	const gchar *description;
	const gchar *filename;
	gboolean can_configure;
	gboolean can_about;
	gboolean enabled;
} FakePlugin;

static FakePlugin fixtures[3] = {
	{ "Alpha", "a.so", TRUE, FALSE, FALSE },
	{ "Beta", "b.so", TRUE, TRUE, TRUE },
	{ "Gamma", "c.so", FALSE, FALSE, FALSE },
};

static GList *fake_items;
static gint configure_calls;
static gint about_calls;
static gint set_enabled_calls;
static gint commit_calls;
static gint last_index;
static gboolean last_enabled;
static gint current_index;

static void reset_fakes(void)
{
	gint i;

	g_list_free(fake_items);
	fake_items = NULL;
	for (i = 0; i < 3; i++)
	{
		fixtures[i].can_configure = i != 2;
		fixtures[i].can_about = i == 1;
		fixtures[i].enabled = i == 1;
		fake_items = g_list_append(fake_items, &fixtures[i]);
	}
	configure_calls = 0;
	about_calls = 0;
	set_enabled_calls = 0;
	commit_calls = 0;
	last_index = -1;
	last_enabled = FALSE;
	current_index = -1;
}

static GList *fake_list(void)
{
	return fake_items;
}

static gchar *fake_description(gpointer plugin)
{
	FakePlugin *fake = plugin;

	return g_strdup_printf("%s   [%s]", fake->description, fake->filename);
}

static gboolean fake_has_configure(gpointer plugin)
{
	return ((FakePlugin *) plugin)->can_configure;
}

static gboolean fake_has_about(gpointer plugin)
{
	return ((FakePlugin *) plugin)->can_about;
}

static gboolean fake_enabled(gint index)
{
	FakePlugin *fake = g_list_nth_data(fake_items, index);

	return fake != NULL && fake->enabled;
}

static void fake_set_enabled(gint index, gboolean enabled)
{
	FakePlugin *fake = g_list_nth_data(fake_items, index);

	set_enabled_calls++;
	last_index = index;
	last_enabled = enabled;
	if (fake)
		fake->enabled = enabled;
}

static void fake_configure(gint index)
{
	configure_calls++;
	last_index = index;
}

static void fake_about(gint index)
{
	about_calls++;
	last_index = index;
}

static gint fake_current(void)
{
	return current_index;
}

static void fake_commit(gint index)
{
	commit_calls++;
	last_index = index;
}

static PrefPluginOps make_ops(PrefPluginContainer container,
			      PrefPluginMarker marker,
			      gboolean has_enable,
			      gboolean deferred_commit)
{
	PrefPluginOps ops = { 0 };

	ops.frame_title = "Test Plugins";
	ops.list_spacing = 10;
	ops.list_height = 80;
	ops.container = container;
	ops.marker = marker;
	ops.has_enable = has_enable;
	ops.deferred_commit = deferred_commit;
	ops.list = fake_list;
	ops.description = fake_description;
	ops.has_configure = fake_has_configure;
	ops.has_about = fake_has_about;
	ops.enabled = fake_enabled;
	ops.set_enabled = fake_set_enabled;
	ops.configure = fake_configure;
	ops.about = fake_about;

	return ops;
}

static GtkWidget *find_widget(GtkWidget *root, GType type)
{
	GtkWidget *child;

	if (G_TYPE_CHECK_INSTANCE_TYPE(root, type))
		return root;
	for (child = gtk_widget_get_first_child(root); child;
	     child = gtk_widget_get_next_sibling(child))
	{
		GtkWidget *found = find_widget(child, type);

		if (found)
			return found;
	}
	return NULL;
}

static GtkWidget *find_button(GtkWidget *root, const char *label)
{
	GtkWidget *child;

	if (GTK_IS_BUTTON(root) && !GTK_IS_CHECK_BUTTON(root) &&
	    g_strcmp0(gtk_button_get_label(GTK_BUTTON(root)), label) == 0)
		return root;
	for (child = gtk_widget_get_first_child(root); child;
	     child = gtk_widget_get_next_sibling(child))
	{
		GtkWidget *found = find_button(child, label);

		if (found)
			return found;
	}
	return NULL;
}

typedef struct {
	GtkWidget *list;
	GtkWidget *dropdown;
	GtkWidget *scroller;
	GtkWidget *configure;
	GtkWidget *about;
	GtkWidget *enable;
} PageWidgets;

static PageWidgets widgets_of(PrefPluginPage *page)
{
	PageWidgets widgets = { 0 };
	GtkWidget *root = prefplugin_page_widget(page);

	widgets.list = find_widget(root, GTK_TYPE_LIST_BOX);
	widgets.dropdown = find_widget(root, GTK_TYPE_DROP_DOWN);
	widgets.scroller = find_widget(root, GTK_TYPE_SCROLLED_WINDOW);
	widgets.configure = find_button(root, "Configure");
	widgets.about = find_button(root, "About");
	widgets.enable = find_widget(root, GTK_TYPE_CHECK_BUTTON);
	return widgets;
}

static gint row_count(GtkWidget *list)
{
	GtkWidget *child;
	gint count = 0;

	for (child = gtk_widget_get_first_child(list); child;
	     child = gtk_widget_get_next_sibling(child))
		count++;
	return count;
}

static const gchar *row_text(GtkWidget *list, gint index)
{
	GtkListBoxRow *row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(list),
							   index);
	GtkWidget *label;

	g_assert_nonnull(row);
	label = gtk_list_box_row_get_child(row);
	g_assert_true(GTK_IS_LABEL(label));
	return gtk_label_get_text(GTK_LABEL(label));
}

static void test_rows_and_markers(void)
{
	PrefPluginOps ops = make_ops(PREF_CONTAINER_LIST, PREF_MARK_ENABLED,
				     TRUE, FALSE);
	PrefPluginPage *page;
	PageWidgets widgets;
	reset_fakes();
	page = prefplugin_page_new(&ops);
	widgets = widgets_of(page);
	g_assert_cmpint(row_count(widgets.list), ==, 3);
	g_assert_cmpstr(row_text(widgets.list, 0), ==, "Alpha   [a.so]");
	g_assert_cmpstr(row_text(widgets.list, 1), ==, "Beta   [b.so] (enabled)");
	g_assert_cmpstr(row_text(widgets.list, 2), ==, "Gamma   [c.so]");

	g_assert_cmpint(prefplugin_page_selected(page), ==, -1);
	g_assert_false(gtk_widget_get_sensitive(widgets.configure));
	g_assert_false(gtk_widget_get_sensitive(widgets.about));
	g_assert_false(gtk_widget_get_sensitive(widgets.enable));
}

static void test_disabled_marker(void)
{
	PrefPluginOps ops = make_ops(PREF_CONTAINER_LIST, PREF_MARK_DISABLED,
				     TRUE, FALSE);
	PrefPluginPage *page;
	PageWidgets widgets;
	reset_fakes();
	page = prefplugin_page_new(&ops);
	widgets = widgets_of(page);
	g_assert_cmpstr(row_text(widgets.list, 0), ==,
			"Alpha   [a.so] (disabled)");
	g_assert_cmpstr(row_text(widgets.list, 1), ==, "Beta   [b.so]");
	g_assert_cmpstr(row_text(widgets.list, 2), ==,
			"Gamma   [c.so] (disabled)");
}

static void test_empty_list_disables_all(void)
{
	PrefPluginOps ops = make_ops(PREF_CONTAINER_LIST, PREF_MARK_ENABLED,
				     TRUE, FALSE);
	PrefPluginPage *page;
	PageWidgets widgets;
	reset_fakes();
	g_list_free(fake_items);
	fake_items = NULL;
	page = prefplugin_page_new(&ops);
	widgets = widgets_of(page);

	g_assert_cmpint(row_count(widgets.list), ==, 0);
	g_assert_false(gtk_widget_get_sensitive(widgets.configure));
	g_assert_false(gtk_widget_get_sensitive(widgets.about));
	g_assert_false(gtk_widget_get_sensitive(widgets.enable));
}

static void test_selection_sensitivity(void)
{
	PrefPluginOps ops = make_ops(PREF_CONTAINER_LIST, PREF_MARK_ENABLED,
				     TRUE, FALSE);
	PrefPluginPage *page = prefplugin_page_new(&ops);
	PageWidgets widgets = widgets_of(page);
	GtkListBox *list = GTK_LIST_BOX(widgets.list);
	reset_fakes();
	prefplugin_page_refresh(page);

	gtk_list_box_select_row(list, gtk_list_box_get_row_at_index(list, 0));
	g_assert_cmpint(prefplugin_page_selected(page), ==, 0);
	g_assert_true(gtk_widget_get_sensitive(widgets.configure));
	g_assert_false(gtk_widget_get_sensitive(widgets.about));
	g_assert_true(gtk_widget_get_sensitive(widgets.enable));
	g_assert_false(gtk_check_button_get_active(GTK_CHECK_BUTTON(widgets.enable)));

	gtk_list_box_select_row(list, gtk_list_box_get_row_at_index(list, 1));
	g_assert_cmpint(prefplugin_page_selected(page), ==, 1);
	g_assert_true(gtk_widget_get_sensitive(widgets.configure));
	g_assert_true(gtk_widget_get_sensitive(widgets.about));
	g_assert_true(gtk_check_button_get_active(GTK_CHECK_BUTTON(widgets.enable)));

	gtk_list_box_select_row(list, gtk_list_box_get_row_at_index(list, 2));
	g_assert_cmpint(prefplugin_page_selected(page), ==, 2);
	g_assert_false(gtk_widget_get_sensitive(widgets.configure));
	g_assert_false(gtk_widget_get_sensitive(widgets.about));
	g_assert_true(gtk_widget_get_sensitive(widgets.enable));
	g_assert_false(gtk_check_button_get_active(GTK_CHECK_BUTTON(widgets.enable)));

	gtk_list_box_unselect_all(list);
	g_assert_cmpint(prefplugin_page_selected(page), ==, -1);
	g_assert_false(gtk_widget_get_sensitive(widgets.configure));
	g_assert_false(gtk_widget_get_sensitive(widgets.about));
	g_assert_false(gtk_widget_get_sensitive(widgets.enable));
}

static void test_dispatch(void)
{
	PrefPluginOps ops = make_ops(PREF_CONTAINER_LIST, PREF_MARK_ENABLED,
				     TRUE, FALSE);
	PrefPluginPage *page = prefplugin_page_new(&ops);
	PageWidgets widgets = widgets_of(page);
	GtkListBox *list = GTK_LIST_BOX(widgets.list);
	GtkListBoxRow *row;
	reset_fakes();
	prefplugin_page_refresh(page);
	row = gtk_list_box_get_row_at_index(list, 1);
	gtk_list_box_select_row(list, row);

	g_signal_emit_by_name(list, "row-activated", row);
	g_assert_cmpint(configure_calls, ==, 1);
	g_assert_cmpint(last_index, ==, 1);

	g_signal_emit_by_name(widgets.configure, "clicked");
	g_assert_cmpint(configure_calls, ==, 2);
	g_assert_cmpint(last_index, ==, 1);

	g_signal_emit_by_name(widgets.about, "clicked");
	g_assert_cmpint(about_calls, ==, 1);
	g_assert_cmpint(last_index, ==, 1);
}

static void test_enable_toggle_and_refresh(void)
{
	PrefPluginOps ops = make_ops(PREF_CONTAINER_LIST, PREF_MARK_ENABLED,
				     TRUE, FALSE);
	PrefPluginPage *page = prefplugin_page_new(&ops);
	PageWidgets widgets = widgets_of(page);
	GtkListBox *list = GTK_LIST_BOX(widgets.list);
	reset_fakes();
	prefplugin_page_refresh(page);
	gtk_list_box_select_row(list, gtk_list_box_get_row_at_index(list, 0));

	gtk_check_button_set_active(GTK_CHECK_BUTTON(widgets.enable), TRUE);
	g_assert_cmpint(set_enabled_calls, ==, 1);
	g_assert_cmpint(last_index, ==, 0);
	g_assert_true(last_enabled);
	g_assert_cmpstr(row_text(widgets.list, 0), ==, "Alpha   [a.so] (enabled)");

	prefplugin_page_refresh(page);
	g_assert_cmpint(set_enabled_calls, ==, 1);
	g_assert_cmpint(prefplugin_page_selected(page), ==, 0);
	g_assert_cmpstr(row_text(widgets.list, 0), ==, "Alpha   [a.so] (enabled)");
}

static void test_refresh_keeps_selection_and_scroll(void)
{
	PrefPluginOps ops = make_ops(PREF_CONTAINER_LIST, PREF_MARK_ENABLED,
				     TRUE, FALSE);
	PrefPluginPage *page = prefplugin_page_new(&ops);
	PageWidgets widgets = widgets_of(page);
	GtkListBox *list = GTK_LIST_BOX(widgets.list);
	GtkAdjustment *adjustment;
	reset_fakes();
	prefplugin_page_refresh(page);
	gtk_list_box_select_row(list, gtk_list_box_get_row_at_index(list, 2));
	adjustment = gtk_scrolled_window_get_vadjustment(
		GTK_SCROLLED_WINDOW(widgets.scroller));
	gtk_adjustment_configure(adjustment, 42, 0, 100, 0, 10, 10);
	gtk_adjustment_set_value(adjustment, 42);

	prefplugin_page_refresh(page);
	g_assert_cmpint(prefplugin_page_selected(page), ==, 2);
	g_assert_cmpfloat(gtk_adjustment_get_value(adjustment), ==, 42);

	gtk_list_box_unselect_all(list);
	prefplugin_page_refresh(page);
	g_assert_cmpint(prefplugin_page_selected(page), ==, -1);
}

static void test_dropdown_defers_commit(void)
{
	PrefPluginOps ops = make_ops(PREF_CONTAINER_DROPDOWN, PREF_MARK_NONE,
				     FALSE, TRUE);
	PrefPluginPage *page;
	PageWidgets widgets;
	reset_fakes();
	current_index = 1;
	ops.current = fake_current;
	ops.commit = fake_commit;
	page = prefplugin_page_new(&ops);
	widgets = widgets_of(page);

	g_assert_nonnull(widgets.dropdown);
	g_assert_null(widgets.enable);
	g_assert_cmpint(gtk_drop_down_get_selected(
		GTK_DROP_DOWN(widgets.dropdown)), ==, 1);
	g_assert_cmpint(prefplugin_page_selected(page), ==, 1);
	g_assert_cmpint(commit_calls, ==, 0);

	gtk_drop_down_set_selected(GTK_DROP_DOWN(widgets.dropdown), 2);
	g_assert_cmpint(prefplugin_page_selected(page), ==, 2);
	g_assert_cmpint(commit_calls, ==, 0);

	prefplugin_page_commit(page);
	g_assert_cmpint(commit_calls, ==, 1);
	g_assert_cmpint(last_index, ==, 2);

	gtk_drop_down_set_selected(GTK_DROP_DOWN(widgets.dropdown),
				   GTK_INVALID_LIST_POSITION);
	g_assert_cmpint(prefplugin_page_selected(page), ==, 2);
	prefplugin_page_commit(page);
	g_assert_cmpint(commit_calls, ==, 2);
	g_assert_cmpint(last_index, ==, 2);
}

static void test_dropdown_empty_and_sensitivity(void)
{
	PrefPluginOps ops = make_ops(PREF_CONTAINER_DROPDOWN, PREF_MARK_NONE,
				     FALSE, TRUE);
	PrefPluginPage *page;
	PageWidgets widgets;
	reset_fakes();
	current_index = 0;
	ops.current = fake_current;
	ops.commit = fake_commit;
	page = prefplugin_page_new(&ops);
	widgets = widgets_of(page);

	g_assert_true(gtk_widget_get_sensitive(widgets.configure));
	g_assert_false(gtk_widget_get_sensitive(widgets.about));

	g_list_free(fake_items);
	fake_items = NULL;
	prefplugin_page_refresh(page);
	g_assert_cmpint(prefplugin_page_selected(page), ==, -1);
	g_assert_false(gtk_widget_get_sensitive(widgets.dropdown));
	g_assert_false(gtk_widget_get_sensitive(widgets.configure));
	g_assert_false(gtk_widget_get_sensitive(widgets.about));
	prefplugin_page_commit(page);
	g_assert_cmpint(commit_calls, ==, 0);
}

static void test_dropdown_missing_current_selects_first(void)
{
	PrefPluginOps ops = make_ops(PREF_CONTAINER_DROPDOWN, PREF_MARK_NONE,
				     FALSE, TRUE);
	PrefPluginPage *page;
	PageWidgets widgets;
	reset_fakes();
	current_index = -1;
	ops.current = fake_current;
	ops.commit = fake_commit;
	page = prefplugin_page_new(&ops);
	widgets = widgets_of(page);

	g_assert_cmpint(gtk_drop_down_get_selected(
		GTK_DROP_DOWN(widgets.dropdown)), ==, 0);
	g_assert_cmpint(prefplugin_page_selected(page), ==, 0);
	g_assert_true(gtk_widget_get_sensitive(widgets.configure));
	g_assert_false(gtk_widget_get_sensitive(widgets.about));
}

static void test_list_page_commit_is_noop(void)
{
	PrefPluginOps ops = make_ops(PREF_CONTAINER_LIST, PREF_MARK_ENABLED,
				     TRUE, FALSE);
	PrefPluginPage *page = prefplugin_page_new(&ops);
	PageWidgets widgets = widgets_of(page);
	GtkListBox *list = GTK_LIST_BOX(widgets.list);
	reset_fakes();
	prefplugin_page_refresh(page);
	gtk_list_box_select_row(list, gtk_list_box_get_row_at_index(list, 0));
	prefplugin_page_commit(page);
	g_assert_cmpint(commit_calls, ==, 0);
}

int main(void)
{
	gtk_init();

	test_rows_and_markers();
	test_disabled_marker();
	test_empty_list_disables_all();
	test_selection_sensitivity();
	test_dispatch();
	test_enable_toggle_and_refresh();
	test_refresh_keeps_selection_and_scroll();
	test_dropdown_defers_commit();
	test_dropdown_empty_and_sensitivity();
	test_dropdown_missing_current_selects_first();
	test_list_page_commit_is_noop();

	g_print("test-prefplugin: OK\n");
	return 0;
}
