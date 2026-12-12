#ifndef PREFPLUGIN_H
#define PREFPLUGIN_H

#include <gtk/gtk.h>

typedef enum {
	PREF_PLUGIN_INPUT,
	PREF_PLUGIN_OUTPUT,
	PREF_PLUGIN_GENERAL,
	PREF_PLUGIN_VIS,
	PREF_PLUGIN_EFFECT
} PrefPluginKind;

typedef enum {
	PREF_CONTAINER_LIST,
	PREF_CONTAINER_DROPDOWN
} PrefPluginContainer;

typedef enum {
	PREF_MARK_NONE,
	PREF_MARK_ENABLED,
	PREF_MARK_DISABLED
} PrefPluginMarker;

typedef struct {
	const char *frame_title;
	gint list_spacing;
	gint list_height;
	PrefPluginContainer container;
	PrefPluginMarker marker;
	gboolean has_enable;
	gboolean deferred_commit;
	GList *(*list)(void);
	gchar *(*description)(gpointer plugin);
	gboolean (*has_configure)(gpointer plugin);
	gboolean (*has_about)(gpointer plugin);
	gboolean (*enabled)(gint index);
	void (*set_enabled)(gint index, gboolean on);
	void (*configure)(gint index);
	void (*about)(gint index);
	gint (*current)(void);
	void (*commit)(gint index);
} PrefPluginOps;

typedef struct PrefPluginPage PrefPluginPage;

const PrefPluginOps *prefplugin_ops(PrefPluginKind kind);
PrefPluginPage *prefplugin_page_new(const PrefPluginOps *ops);
GtkWidget *prefplugin_page_widget(PrefPluginPage *page);
void prefplugin_page_refresh(PrefPluginPage *page);
void prefplugin_page_commit(PrefPluginPage *page);
gint prefplugin_page_selected(PrefPluginPage *page);

#endif
