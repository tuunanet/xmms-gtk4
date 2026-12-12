#include "xmms.h"
#include "prefplugin.h"

static const char *module_basename(const char *path)
{
	const char *slash;

	if (!path)
		return "";
	slash = strrchr(path, '/');
	return slash ? slash + 1 : path;
}

static gchar *module_description(const char *description, const char *filename)
{
	return g_strdup_printf("%s   [%s]", description ? description : "",
			       module_basename(filename));
}

static gchar *input_description(gpointer plugin)
{
	InputPlugin *ip = plugin;

	return module_description(ip->description, ip->filename);
}

static gboolean input_has_configure(gpointer plugin)
{
	return ((InputPlugin *) plugin)->configure != NULL;
}

static gboolean input_has_about(gpointer plugin)
{
	return ((InputPlugin *) plugin)->about != NULL;
}

static gboolean input_enabled(gint index)
{
	InputPlugin *ip = g_list_nth_data(get_input_list(), index);

	return ip != NULL && !g_list_find(disabled_iplugins, ip);
}

static void input_set_enabled(gint index, gboolean enabled)
{
	InputPlugin *ip = g_list_nth_data(get_input_list(), index);

	if (!ip)
		return;
	if (!enabled)
		disabled_iplugins = g_list_append(disabled_iplugins, ip);
	else if (g_list_find(disabled_iplugins, ip))
		disabled_iplugins = g_list_remove(disabled_iplugins, ip);
}

static gchar *general_description(gpointer plugin)
{
	GeneralPlugin *gp = plugin;

	return module_description(gp->description, gp->filename);
}

static gboolean general_has_configure(gpointer plugin)
{
	return ((GeneralPlugin *) plugin)->configure != NULL;
}

static gboolean general_has_about(gpointer plugin)
{
	return ((GeneralPlugin *) plugin)->about != NULL;
}

static gchar *vis_description(gpointer plugin)
{
	VisPlugin *vp = plugin;

	return module_description(vp->description, vp->filename);
}

static gboolean vis_has_configure(gpointer plugin)
{
	return ((VisPlugin *) plugin)->configure != NULL;
}

static gboolean vis_has_about(gpointer plugin)
{
	return ((VisPlugin *) plugin)->about != NULL;
}

static gchar *effect_description(gpointer plugin)
{
	EffectPlugin *ep = plugin;

	return module_description(ep->description, ep->filename);
}

static gboolean effect_has_configure(gpointer plugin)
{
	return ((EffectPlugin *) plugin)->configure != NULL;
}

static gboolean effect_has_about(gpointer plugin)
{
	return ((EffectPlugin *) plugin)->about != NULL;
}

static gchar *output_description(gpointer plugin)
{
	OutputPlugin *op = plugin;

	return module_description(op->description, op->filename);
}

static gboolean output_has_configure(gpointer plugin)
{
	return ((OutputPlugin *) plugin)->configure != NULL;
}

static gboolean output_has_about(gpointer plugin)
{
	return ((OutputPlugin *) plugin)->about != NULL;
}

static gint output_current(void)
{
	return g_list_index(get_output_list(), get_current_output_plugin());
}

static const PrefPluginOps input_ops = {
	.frame_title = N_("Input Plugins"),
	.list_spacing = 5,
	.list_height = 80,
	.container = PREF_CONTAINER_LIST,
	.marker = PREF_MARK_DISABLED,
	.has_enable = TRUE,
	.list = get_input_list,
	.description = input_description,
	.has_configure = input_has_configure,
	.has_about = input_has_about,
	.enabled = input_enabled,
	.set_enabled = input_set_enabled,
	.configure = input_configure,
	.about = input_about,
};

static const PrefPluginOps output_ops = {
	.frame_title = N_("Output Plugin"),
	.list_spacing = 10,
	.container = PREF_CONTAINER_DROPDOWN,
	.marker = PREF_MARK_NONE,
	.deferred_commit = TRUE,
	.list = get_output_list,
	.description = output_description,
	.has_configure = output_has_configure,
	.has_about = output_has_about,
	.configure = output_configure,
	.about = output_about,
	.current = output_current,
	.commit = set_current_output_plugin,
};

static const PrefPluginOps general_ops = {
	.frame_title = N_("General Plugins"),
	.list_spacing = 10,
	.container = PREF_CONTAINER_LIST,
	.marker = PREF_MARK_ENABLED,
	.has_enable = TRUE,
	.list = get_general_list,
	.description = general_description,
	.has_configure = general_has_configure,
	.has_about = general_has_about,
	.enabled = general_enabled,
	.set_enabled = enable_general_plugin,
	.configure = general_configure,
	.about = general_about,
};

static const PrefPluginOps vis_ops = {
	.frame_title = N_("Visualization Plugins"),
	.list_spacing = 10,
	.container = PREF_CONTAINER_LIST,
	.marker = PREF_MARK_ENABLED,
	.has_enable = TRUE,
	.list = get_vis_list,
	.description = vis_description,
	.has_configure = vis_has_configure,
	.has_about = vis_has_about,
	.enabled = vis_enabled,
	.set_enabled = enable_vis_plugin,
	.configure = vis_configure,
	.about = vis_about,
};

static const PrefPluginOps effect_ops = {
	.frame_title = N_("Effects Plugins"),
	.list_spacing = 10,
	.container = PREF_CONTAINER_LIST,
	.marker = PREF_MARK_ENABLED,
	.has_enable = TRUE,
	.list = get_effect_list,
	.description = effect_description,
	.has_configure = effect_has_configure,
	.has_about = effect_has_about,
	.enabled = effect_enabled,
	.set_enabled = enable_effect_plugin,
	.configure = effect_configure,
	.about = effect_about,
};

const PrefPluginOps *prefplugin_ops(PrefPluginKind kind)
{
	switch (kind)
	{
	case PREF_PLUGIN_INPUT:
		return &input_ops;
	case PREF_PLUGIN_OUTPUT:
		return &output_ops;
	case PREF_PLUGIN_GENERAL:
		return &general_ops;
	case PREF_PLUGIN_VIS:
		return &vis_ops;
	case PREF_PLUGIN_EFFECT:
		return &effect_ops;
	default:
		return NULL;
	}
}
