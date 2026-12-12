srcdir ?= .
top_srcdir ?= ..
top_builddir ?= $(top_srcdir)

CPPFLAGS += -I$(top_builddir) -I$(top_builddir)/xmms -I$(top_srcdir) -I$(top_srcdir)/libxmms -I$(top_srcdir)/xmms
override CFLAGS += $(shell pkg-config --cflags gtk4)
LDLIBS += $(shell pkg-config --libs gtk4)

.PHONY: check clean test-bare-launch test-c-lint test-comment-guard test-file-length-guard test-intl-generated-sources test-package-recipes test-plugin-linkage test-release-tools test-eq-presets-isolation test-eq-preset-incomplete test-vis-redraw

check: test-bare-launch test-xentry test-util-header test-output-core test-output-drain test-output-convert test-filebrowser test-font-load test-equalizer-presets test-eq-preset-incomplete test-equalizer-window test-eq-state test-prefplugin test-eq-presets-isolation test-bitmap-font test-playlist-font-scale test-popup-position test-popup-interaction test-save-dialog test-menu-popup test-keyboard-shortcuts test-pluginenum test-outputplugin test-output-pacing test-alsa-volume test-mpg123-file-duration test-mpg123-fileinfo test-mpg123-stream-position test-hidpi-scale test-hidpi-startup test-dock-resnap test-playlist-wheel test-skinnedwin-layout test-app-icon test-golden-parity test-charset-repair test-playlist-model test-text-filter test-ctrlproto test-vis-redraw test-c-lint test-comment-guard test-file-length-guard test-intl-generated-sources test-package-recipes test-plugin-linkage test-release-tools
	./test-xentry
	./test-util-header
	./test-output-core
	./test-output-drain
	./test-output-convert
	./test-filebrowser
	./test-font-load
	./test-equalizer-presets
	./test-eq-preset-incomplete
	./test-equalizer-window
	./test-eq-state
	./test-prefplugin
	./test-bitmap-font
	./test-playlist-font-scale
	./test-popup-position
	./test-popup-interaction
	./test-save-dialog
	./test-menu-popup
	./test-keyboard-shortcuts
	./test-pluginenum
	./test-outputplugin
	@if [ -f "$(top_builddir)/Output/alsa/.libs/libALSA.so" ]; then \
		./test-output-pacing "$(top_builddir)/Output/alsa/.libs/libALSA.so"; \
	else \
		echo "test-output-pacing: SKIP (ALSA output plugin not built)"; \
	fi
	./test-alsa-volume
	./test-mpg123-file-duration
	./test-mpg123-fileinfo
	./test-mpg123-stream-position
	./test-hidpi-scale
	./test-hidpi-startup
	./test-dock-resnap
	./test-playlist-wheel
	./test-skinnedwin-layout
	./test-app-icon
	./test-golden-parity
	./test-charset-repair
	./test-playlist-model
	./test-text-filter
	./test-ctrlproto
	./test-vis-redraw

test-xentry: $(srcdir)/test-xentry.c $(top_srcdir)/libxmms/xentry.c $(top_srcdir)/libxmms/xentry.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-xentry.c $(top_srcdir)/libxmms/xentry.c $(LDLIBS)

# Header self-containment: xmms/util.h compiles as the first include
# of an otherwise empty translation unit (xmms-gtk4-mnl, edj's
# follow-up). A broken util.h fails this build, not just the tests
# that include it after other headers.
test-util-header: $(srcdir)/test-util-header.c $(top_srcdir)/xmms/util.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-util-header.c $(LDLIBS)

test-filebrowser: $(srcdir)/test-filebrowser.c $(top_srcdir)/xmms/util_filebrowser.c $(top_srcdir)/xmms/util_addurl.c $(top_srcdir)/xmms/util_filebrowser.h $(top_srcdir)/xmms/util_addurl.h $(top_srcdir)/xmms/util.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-filebrowser.c $(top_srcdir)/xmms/util_filebrowser.c $(top_srcdir)/xmms/util_addurl.c $(LDLIBS)

test-font-load: $(srcdir)/test-font-load.c $(top_srcdir)/xmms/util_font.c $(top_srcdir)/xmms/util_font.h $(top_srcdir)/xmms/util.h $(top_srcdir)/xmms/bitmapfont.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-font-load.c $(top_srcdir)/xmms/util_font.c $(top_srcdir)/xmms/bitmapfont.c $(LDLIBS) -lX11 -lz -lm

test-equalizer-presets: $(srcdir)/test-equalizer-presets.c $(top_srcdir)/xmms/eq_presets.c $(top_srcdir)/xmms/eq_presets.h $(top_srcdir)/libxmms/configfile.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-equalizer-presets.c $(top_srcdir)/xmms/eq_presets.c $(top_srcdir)/libxmms/configfile.c $(LDLIBS)

test-eq-preset-incomplete: $(srcdir)/test-eq-preset-incomplete.c $(top_srcdir)/xmms/eq_presets.c $(top_srcdir)/xmms/eq_presets.h $(top_srcdir)/libxmms/configfile.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-eq-preset-incomplete.c $(top_srcdir)/xmms/eq_presets.c $(top_srcdir)/libxmms/configfile.c $(LDLIBS)

test-equalizer-window: override CFLAGS += -ffunction-sections -fdata-sections
test-equalizer-window: LDFLAGS += -Wl,--gc-sections
test-equalizer-window: $(srcdir)/test-equalizer-window.c $(top_srcdir)/xmms/equalizer_window.c $(top_srcdir)/xmms/equalizer_internal.h $(top_srcdir)/xmms/eq_slider.c $(top_srcdir)/xmms/eq_state.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-equalizer-window.c $(top_srcdir)/xmms/eq_slider.c $(top_srcdir)/xmms/eq_state.c $(LDLIBS) -lm -lX11

test-eq-state: $(srcdir)/test-eq-state.c $(top_srcdir)/xmms/eq_state.c $(top_srcdir)/xmms/eq_state.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-eq-state.c $(top_srcdir)/xmms/eq_state.c $(LDLIBS) -lm

test-prefplugin: $(srcdir)/test-prefplugin.c $(top_srcdir)/xmms/prefplugin.c $(top_srcdir)/xmms/prefplugin.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-prefplugin.c $(top_srcdir)/xmms/prefplugin.c $(LDLIBS)

test-eq-presets-isolation:
	@! grep -Eq '#include.*(<gtk|<gdk|<cairo|X11/|"xmms\.h"|"widget\.h"|"eq_slider\.h")' $(top_srcdir)/xmms/eq_presets.c $(top_srcdir)/xmms/eq_presets.h
	$(CC) -I$(top_srcdir) -I$(top_srcdir)/libxmms $$(pkg-config --cflags glib-2.0) -fsyntax-only $(top_srcdir)/xmms/eq_presets.c

test-bitmap-font: $(srcdir)/test-bitmap-font.c $(top_srcdir)/xmms/bitmapfont.c $(top_srcdir)/xmms/bitmapfont.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-bitmap-font.c $(top_srcdir)/xmms/bitmapfont.c $(LDLIBS) -lz -lm -lX11

# Pins the playlist_list.c:553 scale ladder (xmms-gtk4-trq). Blocked on
# the same shared headers as test-font-load until xmms-gtk4-nt4
# lands: util.h's GtkItemFactory prototypes and main.h's GtkItemFactory.
# util.h's GtkSignalFunc/GtkFileSelection and util.c's dialog code went
# away with xmms-gtk4-s9m.
test-playlist-font-scale: override CFLAGS += -ffunction-sections -fdata-sections
test-playlist-font-scale: LDFLAGS += -Wl,--gc-sections
test-playlist-font-scale: $(srcdir)/test-playlist-font-scale.c $(top_srcdir)/xmms/playlist_list.c $(top_srcdir)/xmms/playlist.c $(top_srcdir)/xmms/playlist_load.c $(top_srcdir)/xmms/playlist_sort.c $(top_srcdir)/xmms/playlist_playback.c $(top_srcdir)/xmms/playlist_api.c $(top_srcdir)/xmms/util_font.c $(top_srcdir)/xmms/util_text.c $(top_srcdir)/xmms/bitmapfont.c $(top_srcdir)/libxmms/charset.c $(top_srcdir)/xmms/util_config.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-playlist-font-scale.c $(top_srcdir)/xmms/playlist_list.c $(top_srcdir)/xmms/playlist.c $(top_srcdir)/xmms/playlist_load.c $(top_srcdir)/xmms/playlist_sort.c $(top_srcdir)/xmms/playlist_playback.c $(top_srcdir)/xmms/playlist_api.c $(top_srcdir)/xmms/util_font.c $(top_srcdir)/xmms/util_text.c $(top_srcdir)/xmms/bitmapfont.c $(top_srcdir)/libxmms/charset.c $(top_srcdir)/xmms/util_config.c $(LDLIBS) -lz -lm -lX11

test-hidpi-scale: $(srcdir)/test-hidpi-scale.c $(top_srcdir)/xmms/util_scale.c $(top_srcdir)/xmms/util_scale.h $(top_srcdir)/xmms/util.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-hidpi-scale.c $(top_srcdir)/xmms/util_scale.c $(LDLIBS) -lX11

test-hidpi-startup: override CFLAGS += -DXMMS_BINARY=\"$(top_builddir)/xmms/xmms\"
test-hidpi-startup: $(srcdir)/test-hidpi-startup.c $(srcdir)/test-spawn-common.c $(srcdir)/test-spawn-common.h $(srcdir)/test-x11-capture.c $(srcdir)/test-x11-capture.h $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-hidpi-startup.c $(srcdir)/test-spawn-common.c $(srcdir)/test-x11-capture.c $(LDLIBS) -lX11 -lXtst

test-skinnedwin-layout: override CFLAGS += -DXMMS_BINARY=\"$(top_builddir)/xmms/xmms\"
test-skinnedwin-layout: $(srcdir)/test-skinnedwin-layout.c $(srcdir)/test-spawn-common.c $(srcdir)/test-spawn-common.h $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-skinnedwin-layout.c $(srcdir)/test-spawn-common.c $(LDLIBS) -lX11 -lXtst

test-dock-resnap: override CFLAGS += -DXMMS_BINARY=\"$(top_builddir)/xmms/xmms\"
test-dock-resnap: $(srcdir)/test-dock-resnap.c $(srcdir)/test-spawn-common.c $(srcdir)/test-spawn-common.h $(srcdir)/test-x11-capture.c $(srcdir)/test-x11-capture.h $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-dock-resnap.c $(srcdir)/test-spawn-common.c $(srcdir)/test-x11-capture.c $(LDLIBS) -lX11 -lXtst

test-playlist-wheel: override CFLAGS += -DXMMS_BINARY=\"$(top_builddir)/xmms/xmms\"
test-playlist-wheel: $(srcdir)/test-playlist-wheel.c $(srcdir)/test-spawn-common.c $(srcdir)/test-spawn-common.h $(srcdir)/test-x11-capture.c $(srcdir)/test-x11-capture.h $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-playlist-wheel.c $(srcdir)/test-spawn-common.c $(srcdir)/test-x11-capture.c $(LDLIBS) -lX11 -lXtst

test-app-icon: override CFLAGS += -DXMMS_BINARY=\"$(top_builddir)/xmms/xmms\"
test-app-icon: $(srcdir)/test-app-icon.c $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-app-icon.c $(LDLIBS) -lX11

test-golden-parity: override CFLAGS += -DXMMS_BINARY=\"$(top_builddir)/xmms/xmms\" -DGOLDEN_BASELINE_DIR=\"$(srcdir)/baselines\"
test-golden-parity: $(srcdir)/test-golden-parity.c $(srcdir)/test-golden-capture.c $(srcdir)/test-golden-capture.h $(srcdir)/test-spawn-common.c $(srcdir)/test-spawn-common.h $(srcdir)/test-x11-capture.c $(srcdir)/test-x11-capture.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-golden-parity.c $(srcdir)/test-golden-capture.c $(srcdir)/test-spawn-common.c $(srcdir)/test-x11-capture.c $(LDLIBS) -lX11 -lXtst

test-charset-repair: $(srcdir)/test-charset-repair.c $(top_srcdir)/libxmms/charset.c $(top_srcdir)/libxmms/charset.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-charset-repair.c $(top_srcdir)/libxmms/charset.c $(LDLIBS)

test-ctrlproto: override CPPFLAGS += -DHAVE_CONFIG_H
test-ctrlproto: $(srcdir)/test-ctrlproto.c $(top_srcdir)/libxmms/ctrlproto.c $(top_srcdir)/libxmms/ctrlproto.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-ctrlproto.c $(top_srcdir)/libxmms/ctrlproto.c $(LDLIBS)

test-vis-redraw: override CFLAGS += -ffunction-sections -fdata-sections
test-vis-redraw: LDFLAGS += -Wl,--gc-sections
test-vis-redraw: $(srcdir)/test-vis-redraw.c $(top_srcdir)/xmms/vis.c $(top_srcdir)/xmms/svis.c $(top_srcdir)/xmms/widget.c $(top_srcdir)/xmms/vis.h $(top_srcdir)/xmms/svis.h $(top_srcdir)/xmms/widget.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-vis-redraw.c $(top_srcdir)/xmms/vis.c $(top_srcdir)/xmms/svis.c $(top_srcdir)/xmms/widget.c $(LDLIBS) -lX11 -lm -lpthread

# The playlist model is linkable without the GTK window code; this pins
# M3U/PLS save and load, sorting, selection, and queue helpers.
test-playlist-model: override CFLAGS += -ffunction-sections -fdata-sections
test-playlist-model: LDFLAGS += -Wl,--gc-sections
test-playlist-model: $(srcdir)/test-playlist-model.c $(top_srcdir)/xmms/playlist.c $(top_srcdir)/xmms/playlist_load.c $(top_srcdir)/xmms/playlist_sort.c $(top_srcdir)/xmms/playlist_playback.c $(top_srcdir)/xmms/playlist_api.c $(top_srcdir)/libxmms/charset.c $(top_srcdir)/xmms/util_config.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-playlist-model.c $(top_srcdir)/xmms/playlist.c $(top_srcdir)/xmms/playlist_load.c $(top_srcdir)/xmms/playlist_sort.c $(top_srcdir)/xmms/playlist_playback.c $(top_srcdir)/xmms/playlist_api.c $(top_srcdir)/libxmms/charset.c $(top_srcdir)/xmms/util_config.c $(LDLIBS)

test-text-filter: $(srcdir)/test-text-filter.c $(top_srcdir)/xmms/util_text.c $(top_srcdir)/xmms/util_text.h $(top_srcdir)/xmms/util.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-text-filter.c $(top_srcdir)/xmms/util_text.c $(LDLIBS)

# widget.c joins because util_menu_popup() calls
# widget_surface_root_origin(); the placement probe itself goes
# through Xlib directly.
test-popup-position: $(srcdir)/test-popup-position.c $(srcdir)/mini-wm.c $(srcdir)/mini-wm.h $(top_srcdir)/xmms/util_menu.c $(top_srcdir)/xmms/util_menu.h $(top_srcdir)/xmms/util.h $(top_srcdir)/xmms/widget.c $(top_srcdir)/xmms/widget.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-popup-position.c $(srcdir)/mini-wm.c $(top_srcdir)/xmms/util_menu.c $(top_srcdir)/xmms/widget.c $(LDLIBS) -lX11

# Popup interaction (xmms-gtk4-q3i): drives the real xmms binary under a
# mini window manager with XTest, so pointer tracking and selection are
# exercised the way a desktop session runs them.
mini-wm: override CPPFLAGS += -DMINI_WM_STANDALONE
mini-wm: $(srcdir)/mini-wm.c $(srcdir)/mini-wm.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/mini-wm.c -lX11

test-popup-interaction: override CFLAGS += -ffunction-sections -fdata-sections
test-popup-interaction: LDFLAGS += -Wl,--gc-sections
test-popup-interaction: $(srcdir)/test-popup-interaction.c $(srcdir)/test-spawn-common.c $(srcdir)/test-spawn-common.h $(srcdir)/test-x11-capture.c $(srcdir)/test-x11-capture.h mini-wm $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-popup-interaction.c $(srcdir)/test-spawn-common.c $(srcdir)/test-x11-capture.c $(LDLIBS) -lX11 -lXtst

# Save dialog (playlistwin.c save flow): SAVE popup item opens one file
# dialog; cancelling it must not abort the player.
test-save-dialog: override CFLAGS += -ffunction-sections -fdata-sections
test-save-dialog: LDFLAGS += -Wl,--gc-sections
test-save-dialog: $(srcdir)/test-save-dialog.c $(srcdir)/test-spawn-common.c $(srcdir)/test-spawn-common.h mini-wm $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-save-dialog.c $(srcdir)/test-spawn-common.c $(LDLIBS) -lX11 -lXtst

# Menu popups (xmms-gtk4-nt4): util_menu_popup() against a real X
# server. Blocked on the same shared headers as test-filebrowser until
# xmms-gtk4-s9m lands (util.h's GtkSignalFunc/GtkFileSelection).
test-menu-popup: $(srcdir)/test-menu-popup.c $(top_srcdir)/xmms/util_menu.c $(top_srcdir)/xmms/util_menu.h $(top_srcdir)/xmms/util.h $(top_srcdir)/xmms/widget.c $(top_srcdir)/xmms/widget.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-menu-popup.c $(top_srcdir)/xmms/util_menu.c $(top_srcdir)/xmms/widget.c $(LDLIBS) -lX11

test-keyboard-shortcuts: override CFLAGS += -DXMMS_BINARY=\"$(top_builddir)/xmms/xmms\"
test-keyboard-shortcuts: $(srcdir)/test-keyboard-shortcuts.c $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-keyboard-shortcuts.c $(LDLIBS) -lX11 -lXtst

test-pluginenum: override CFLAGS += -ffunction-sections -fdata-sections -DBUILD_PLUGIN_DIR=\"$(CURDIR)/test-plugins\" -DPLUGIN_DIR=\"/nonexistent\" -DPLUGINSUBS='"Output","Input"'
test-pluginenum: LDFLAGS += -Wl,--gc-sections
test-pluginenum: $(srcdir)/test-pluginenum.c $(top_srcdir)/xmms/pluginenum.c $(top_srcdir)/xmms/pluginenum.h test-plugins/Input/fixture/.libs/libfixture-input.so test-plugins/Output/fixture/.libs/libfixture-output.so
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-pluginenum.c $(top_srcdir)/xmms/pluginenum.c $(LDLIBS) -ldl

test-plugins/Input/fixture/.libs/libfixture-input.so: $(srcdir)/fixture-input-plugin.c
	mkdir -p test-plugins/Input/fixture/.libs
	$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC -shared -o $@ $<

test-plugins/Output/fixture/.libs/libfixture-output.so: $(srcdir)/fixture-output-plugin.c
	mkdir -p test-plugins/Output/fixture/.libs
	$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC -shared -o $@ $<

test-outputplugin: override CFLAGS += -DBUILD_PLUGIN_DIR=\"$(CURDIR)/test-outputplugin-plugins\" -DPLUGIN_DIR=\"/nonexistent\"
test-outputplugin: $(srcdir)/test-outputplugin.c $(top_srcdir)/xmms/outputplugin.c $(top_srcdir)/xmms/outputplugin.h test-outputplugin-plugins/Output/alsa/.libs/libALSA.so
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-outputplugin.c $(top_srcdir)/xmms/outputplugin.c $(LDLIBS)

test-output-core: override CFLAGS += -ffunction-sections -fdata-sections -I$(top_srcdir)/Output/core
test-output-core: LDFLAGS += -Wl,--gc-sections
test-output-core: $(srcdir)/test-output-core.c $(top_srcdir)/Output/core/output_core.c $(top_srcdir)/Output/core/output_convert.c $(top_srcdir)/Output/core/output_pump.c $(top_srcdir)/Output/core/output_core.h $(top_srcdir)/Output/core/output_core_internal.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-output-core.c $(top_srcdir)/Output/core/output_core.c $(top_srcdir)/Output/core/output_convert.c $(top_srcdir)/Output/core/output_pump.c $(LDLIBS) -lpthread

test-output-drain: override CFLAGS += -ffunction-sections -fdata-sections -I$(top_srcdir)/Output/core
test-output-drain: LDFLAGS += -Wl,--gc-sections
test-output-drain: $(srcdir)/test-output-drain.c $(top_srcdir)/Output/core/output_core.c $(top_srcdir)/Output/core/output_convert.c $(top_srcdir)/Output/core/output_pump.c $(top_srcdir)/Output/core/output_core.h $(top_srcdir)/Output/core/output_core_internal.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-output-drain.c $(top_srcdir)/Output/core/output_core.c $(top_srcdir)/Output/core/output_convert.c $(top_srcdir)/Output/core/output_pump.c $(LDLIBS) -lpthread

test-output-convert: override CFLAGS += -ffunction-sections -fdata-sections -I$(top_srcdir)/Output/core
test-output-convert: LDFLAGS += -Wl,--gc-sections
test-output-convert: $(srcdir)/test-output-convert.c $(top_srcdir)/Output/core/output_core.c $(top_srcdir)/Output/core/output_convert.c $(top_srcdir)/Output/core/output_pump.c $(top_srcdir)/Output/core/output_core.h $(top_srcdir)/Output/core/output_core_internal.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-output-convert.c $(top_srcdir)/Output/core/output_core.c $(top_srcdir)/Output/core/output_convert.c $(top_srcdir)/Output/core/output_pump.c $(LDLIBS) -lpthread

test-output-pacing: LDFLAGS += -Wl,--export-dynamic -Wl,--no-as-needed -Wl,-rpath,$(top_builddir)/libxmms/.libs
test-output-pacing: $(srcdir)/test-output-pacing.c $(top_srcdir)/xmms/plugin.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-output-pacing.c $(LDLIBS) -L$(top_builddir)/libxmms/.libs -lxmms $(wildcard $(top_builddir)/intl/libintl.a) -ldl

test-outputplugin-plugins/Output/alsa/.libs/libALSA.so:
	mkdir -p test-outputplugin-plugins/Output/alsa/.libs
	touch $@

test-alsa-volume: override CFLAGS += -ffunction-sections -fdata-sections $(shell pkg-config --cflags alsa)
test-alsa-volume: LDFLAGS += -Wl,--gc-sections
test-alsa-volume: $(srcdir)/test-alsa-volume.c $(top_srcdir)/Output/alsa/mixer.c $(top_srcdir)/Output/alsa/mixer.h $(top_srcdir)/Output/alsa/alsa.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-alsa-volume.c $(top_srcdir)/Output/alsa/mixer.c $(LDLIBS) $(shell pkg-config --libs alsa) -lm -lpthread

test-mpg123-file-duration: override CFLAGS += -ffunction-sections -fdata-sections
test-mpg123-file-duration: LDFLAGS += -Wl,--gc-sections
test-mpg123-file-duration: $(srcdir)/test-mpg123-file-duration.c $(top_srcdir)/Input/mpg123/mpg123.c $(top_srcdir)/Input/mpg123/mpg123.h $(top_srcdir)/Input/mpg123/common.c $(top_srcdir)/Input/mpg123/dxhead.c $(top_srcdir)/Input/mpg123/dxhead.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-mpg123-file-duration.c $(top_srcdir)/Input/mpg123/mpg123.c $(top_srcdir)/Input/mpg123/common.c $(top_srcdir)/Input/mpg123/dxhead.c $(LDLIBS) -lm -lpthread

test-mpg123-fileinfo: override CFLAGS += -ffunction-sections -fdata-sections
test-mpg123-fileinfo: LDFLAGS += -Wl,--gc-sections
test-mpg123-fileinfo: $(srcdir)/test-mpg123-fileinfo.c $(top_srcdir)/Input/mpg123/fileinfo.c $(top_srcdir)/Input/mpg123/id3v2-write.c $(top_srcdir)/Input/mpg123/id3v2-write.h $(top_srcdir)/Input/mpg123/mpg123.c $(top_srcdir)/Input/mpg123/mpg123.h $(top_srcdir)/Input/mpg123/id3.c $(top_srcdir)/Input/mpg123/id3.h $(top_srcdir)/Input/mpg123/id3_frame.c $(top_srcdir)/Input/mpg123/id3_frame_content.c $(top_srcdir)/Input/mpg123/id3_frame_text.c $(top_srcdir)/Input/mpg123/id3_frame_url.c $(top_srcdir)/Input/mpg123/id3_tag.c $(top_srcdir)/Input/mpg123/unicode.c $(top_srcdir)/libxmms/charset.c $(top_srcdir)/xmms/util_dialog.c $(top_srcdir)/xmms/util_dialog.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-mpg123-fileinfo.c $(top_srcdir)/Input/mpg123/id3v2-write.c $(top_srcdir)/Input/mpg123/mpg123.c $(top_srcdir)/Input/mpg123/id3.c $(top_srcdir)/Input/mpg123/id3_frame.c $(top_srcdir)/Input/mpg123/id3_frame_content.c $(top_srcdir)/Input/mpg123/id3_frame_text.c $(top_srcdir)/Input/mpg123/id3_frame_url.c $(top_srcdir)/Input/mpg123/id3_tag.c $(top_srcdir)/Input/mpg123/unicode.c $(top_srcdir)/libxmms/charset.c $(top_srcdir)/xmms/util_dialog.c $(LDLIBS) -lz -lm -lpthread -lX11

test-mpg123-stream-position: $(srcdir)/test-mpg123-stream-position.c $(top_srcdir)/Input/mpg123/stream-position.c $(top_srcdir)/Input/mpg123/stream-position.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-mpg123-stream-position.c $(top_srcdir)/Input/mpg123/stream-position.c $(LDLIBS)

test-bare-launch:
	$(srcdir)/test-bare-launch.sh $(top_builddir)

test-c-lint:
	$(srcdir)/test-c-lint.sh $(top_srcdir)

test-comment-guard:
	$(srcdir)/test-comment-guard.sh $(top_srcdir)

test-file-length-guard:
	$(srcdir)/test-file-length-guard.sh $(top_srcdir)

test-intl-generated-sources:
	$(srcdir)/test-intl-generated-sources.sh $(top_srcdir)

test-package-recipes:
	$(srcdir)/test-package-recipes.sh $(top_srcdir)

test-plugin-linkage:
	$(srcdir)/test-plugin-linkage.sh $(top_builddir)

test-release-tools:
	$(srcdir)/test-release-tools.sh $(top_srcdir)

clean:
	rm -rf test-xentry test-util-header test-output-core test-output-drain test-output-convert test-filebrowser test-font-load test-equalizer-presets test-eq-preset-incomplete test-equalizer-window test-eq-state test-prefplugin test-bitmap-font test-playlist-font-scale test-popup-position test-popup-interaction test-save-dialog mini-wm test-menu-popup test-keyboard-shortcuts test-pluginenum test-outputplugin test-output-pacing test-alsa-volume test-mpg123-file-duration test-mpg123-fileinfo test-mpg123-stream-position test-hidpi-scale test-hidpi-startup test-dock-resnap test-playlist-wheel test-skinnedwin-layout test-app-icon test-golden-parity test-charset-repair test-playlist-model test-text-filter test-ctrlproto test-vis-redraw test-plugins test-outputplugin-plugins
