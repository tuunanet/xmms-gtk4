#include "prefplugin.h"
#include "i18n.h"

struct PrefPluginPage {
	const PrefPluginOps *ops;
	GtkWidget *frame;
	GtkWidget *scroller;
	GtkWidget *list;
	GtkWidget *dropdown;
	GtkWidget *configure;
	GtkWidget *about;
	GtkWidget *enable;
	gint selected;
	gboolean updating;
};

static void pack_start(GtkWidget *box, GtkWidget *child, gboolean expand, gint padding)
{
	gtk_box_append(GTK_BOX(box), child);
	if (expand)
	{
		gtk_widget_set_hexpand(child, TRUE);
		gtk_widget_set_vexpand(child, TRUE);
	}
	if (padding)
	{
		gtk_widget_set_margin_start(child, padding);
		gtk_widget_set_margin_end(child, padding);
		gtk_widget_set_margin_top(child, padding);
		gtk_widget_set_margin_bottom(child, padding);
	}
}

static gpointer selected_plugin(PrefPluginPage *page)
{
	if (page->selected < 0)
		return NULL;
	return g_list_nth_data(page->ops->list(), page->selected);
}

static void set_enable_active(PrefPluginPage *page, gboolean active)
{
	gboolean updating = page->updating;

	if (!page->enable)
		return;
	page->updating = TRUE;
	gtk_check_button_set_active(GTK_CHECK_BUTTON(page->enable), active);
	page->updating = updating;
}

static void update_sensitivity(PrefPluginPage *page)
{
	gpointer plugin = selected_plugin(page);
	const PrefPluginOps *ops = page->ops;

	gtk_widget_set_sensitive(page->configure,
				 plugin != NULL && ops->has_configure(plugin));
	gtk_widget_set_sensitive(page->about,
				 plugin != NULL && ops->has_about(plugin));
	if (page->enable)
	{
		gtk_widget_set_sensitive(page->enable, plugin != NULL);
		if (plugin)
			set_enable_active(page, ops->enabled(page->selected));
	}
	if (page->dropdown)
		gtk_widget_set_sensitive(page->dropdown, ops->list() != NULL);
}

static void configure_clicked(GtkButton *button, gpointer data)
{
	PrefPluginPage *page = data;

	(void) button;
	if (page->selected >= 0)
		page->ops->configure(page->selected);
}

static void about_clicked(GtkButton *button, gpointer data)
{
	PrefPluginPage *page = data;

	(void) button;
	if (page->selected >= 0)
		page->ops->about(page->selected);
}

static void row_activated(GtkListBox *list, GtkListBoxRow *row, gpointer data)
{
	PrefPluginPage *page = data;

	(void) list;
	(void) row;
	if (page->selected >= 0)
		page->ops->configure(page->selected);
}

static void enable_toggled(GtkCheckButton *button, gpointer data)
{
	PrefPluginPage *page = data;

	if (page->updating || page->selected < 0)
		return;
	page->ops->set_enabled(page->selected,
			       gtk_check_button_get_active(button));
	prefplugin_page_refresh(page);
}

static gchar *item_label(PrefPluginPage *page, gpointer plugin, gint index)
{
	const PrefPluginOps *ops = page->ops;
	const char *marker = NULL;
	gchar *description;
	gchar *marked;

	if (ops->marker == PREF_MARK_ENABLED && ops->enabled(index))
		marker = _(" (enabled)");
	else if (ops->marker == PREF_MARK_DISABLED && !ops->enabled(index))
		marker = _(" (disabled)");

	description = ops->description(plugin);
	if (!marker)
		return description;
	marked = g_strconcat(description, marker, NULL);
	g_free(description);
	return marked;
}

static void list_row_selected(GtkListBox *list, gpointer data)
{
	PrefPluginPage *page = data;
	GtkListBoxRow *row = gtk_list_box_get_selected_row(list);

	if (row)
		page->selected = gtk_list_box_row_get_index(row);
	else
		page->selected = -1;
	update_sensitivity(page);
}

static void clear_rows(GtkListBox *list)
{
	GtkListBoxRow *row;

	while ((row = gtk_list_box_get_row_at_index(list, 0)) != NULL)
		gtk_list_box_remove(list, GTK_WIDGET(row));
}

static void append_row(GtkListBox *list, const gchar *text)
{
	GtkWidget *row = gtk_list_box_row_new();
	GtkWidget *label = gtk_label_new(text);

	gtk_label_set_xalign(GTK_LABEL(label), 0.0);
	gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), label);
	gtk_list_box_append(list, row);
}

static void refresh_list(PrefPluginPage *page)
{
	GtkAdjustment *adjustment;
	gdouble position;
	gint selected = page->selected;
	gint count = 0;
	GList *node;

	adjustment = gtk_scrolled_window_get_vadjustment
		(GTK_SCROLLED_WINDOW(page->scroller));
	position = gtk_adjustment_get_value(adjustment);

	page->updating = TRUE;
	clear_rows(GTK_LIST_BOX(page->list));
	for (node = page->ops->list(); node; node = node->next)
	{
		gchar *text = item_label(page, node->data, count);

		append_row(GTK_LIST_BOX(page->list), text);
		g_free(text);
		count++;
	}

	page->selected = (selected >= 0 && selected < count) ? selected : -1;
	if (page->selected >= 0)
		gtk_list_box_select_row(GTK_LIST_BOX(page->list),
			gtk_list_box_get_row_at_index(GTK_LIST_BOX(page->list),
						      page->selected));
	gtk_adjustment_set_value(adjustment, position);
	page->updating = FALSE;
}

static void dropdown_changed(GObject *object, GParamSpec *pspec, gpointer data)
{
	PrefPluginPage *page = data;
	guint selected;

	(void) pspec;
	if (page->updating)
		return;
	selected = gtk_drop_down_get_selected(GTK_DROP_DOWN(object));
	page->selected = (selected == GTK_INVALID_LIST_POSITION) ? -1 : (gint) selected;
	update_sensitivity(page);
}

static void refresh_dropdown(PrefPluginPage *page)
{
	const PrefPluginOps *ops = page->ops;
	GtkStringList *model;
	GList *node;
	gint count = 0;
	gint selected;

	selected = page->selected;
	if (selected < 0 && ops->current)
		selected = ops->current();

	page->updating = TRUE;
	model = gtk_string_list_new(NULL);
	for (node = ops->list(); node; node = node->next)
	{
		gchar *text = item_label(page, node->data, count);

		gtk_string_list_append(model, text);
		g_free(text);
		count++;
	}
	gtk_drop_down_set_model(GTK_DROP_DOWN(page->dropdown),
				G_LIST_MODEL(model));
	g_object_unref(model);

	if (selected < 0 || selected >= count)
	{
		gtk_drop_down_set_selected(GTK_DROP_DOWN(page->dropdown),
					   count > 0 ? 0 : GTK_INVALID_LIST_POSITION);
		page->selected = count > 0 ? 0 : -1;
	}
	else
	{
		gtk_drop_down_set_selected(GTK_DROP_DOWN(page->dropdown),
					   selected);
		page->selected = selected;
	}
	page->updating = FALSE;
}

void prefplugin_page_refresh(PrefPluginPage *page)
{
	if (page->list)
		refresh_list(page);
	else
		refresh_dropdown(page);
	update_sensitivity(page);
}

PrefPluginPage *prefplugin_page_new(const PrefPluginOps *ops)
{
	PrefPluginPage *page = g_new0(PrefPluginPage, 1);
	GtkWidget *vbox;
	GtkWidget *row;
	GtkWidget *buttons;

	page->ops = ops;
	page->selected = -1;
	page->frame = gtk_frame_new(_(ops->frame_title));
	vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, ops->list_spacing);
	gtk_widget_set_margin_start(vbox, 5);
	gtk_widget_set_margin_end(vbox, 5);
	gtk_widget_set_margin_top(vbox, 5);
	gtk_widget_set_margin_bottom(vbox, 5);
	gtk_frame_set_child(GTK_FRAME(page->frame), vbox);

	if (ops->container == PREF_CONTAINER_LIST)
	{
		page->list = gtk_list_box_new();
		gtk_list_box_set_selection_mode(GTK_LIST_BOX(page->list),
						GTK_SELECTION_SINGLE);
		gtk_list_box_set_activate_on_single_click
			(GTK_LIST_BOX(page->list), FALSE);
		g_signal_connect(page->list, "selected-rows-changed",
				 G_CALLBACK(list_row_selected), page);
		g_signal_connect(page->list, "row-activated",
				 G_CALLBACK(row_activated), page);
		page->scroller = gtk_scrolled_window_new();
		gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(page->scroller),
					       GTK_POLICY_AUTOMATIC,
					       GTK_POLICY_ALWAYS);
		gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(page->scroller),
					      page->list);
		gtk_widget_set_size_request(page->scroller, -1,
					    ops->list_height);
		pack_start(vbox, page->scroller, TRUE, 5);
	}
	else
	{
		page->dropdown = gtk_drop_down_new(NULL, NULL);
		g_signal_connect(page->dropdown, "notify::selected",
				 G_CALLBACK(dropdown_changed), page);
		pack_start(vbox, page->dropdown, TRUE, 0);
	}

	row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
	pack_start(vbox, row, FALSE, 5);
	buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
	gtk_box_set_homogeneous(GTK_BOX(buttons), TRUE);
	gtk_widget_set_halign(buttons, GTK_ALIGN_START);
	pack_start(row, buttons, TRUE, 0);

	page->configure = gtk_button_new_with_label(_("Configure"));
	g_signal_connect(page->configure, "clicked",
			 G_CALLBACK(configure_clicked), page);
	pack_start(buttons, page->configure, TRUE, 0);
	page->about = gtk_button_new_with_label(_("About"));
	g_signal_connect(page->about, "clicked", G_CALLBACK(about_clicked), page);
	pack_start(buttons, page->about, TRUE, 0);

	if (ops->has_enable)
	{
		page->enable = gtk_check_button_new_with_label(_("Enable plugin"));
		g_signal_connect(page->enable, "toggled",
				 G_CALLBACK(enable_toggled), page);
		pack_start(row, page->enable, FALSE, 10);
	}

	prefplugin_page_refresh(page);
	return page;
}

GtkWidget *prefplugin_page_widget(PrefPluginPage *page)
{
	return page->frame;
}

void prefplugin_page_commit(PrefPluginPage *page)
{
	if (!page->ops->deferred_commit || page->selected < 0)
		return;
	page->ops->commit(page->selected);
}

gint prefplugin_page_selected(PrefPluginPage *page)
{
	return page->selected;
}
