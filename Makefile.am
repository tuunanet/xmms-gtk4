AUTOMAKE_OPTIONS = foreign

SUBDIRS = intl libxmms xmms Output Input Effect General Visualization wmxmms po

bin_SCRIPTS = xmms-config

EXTRA_DIST = \
	.editorconfig \
	.gitattributes \
	.gitignore \
	.github/dependabot.yml \
	.github/ISSUE_TEMPLATE/bug_report.yml \
	.github/ISSUE_TEMPLATE/config.yml \
	.github/ISSUE_TEMPLATE/feature_request.yml \
	.github/pull_request_template.md \
	.github/workflows/pages.yml \
	.github/workflows/release-linux-packages.yml \
	CHANGELOG.md \
	CODE_OF_CONDUCT.md \
	CONTRIBUTING.md \
	CONTRIBUTORS.md \
	README.md \
	SECURITY.md \
	docs/architecture/build-and-test.md \
	docs/images/README.md \
	docs/images/xmms.png \
	docs/manual.md \
	docs/releases.md \
	docs/smoke-checklist.md \
	mkinstalldirs \
	packaging/debian/control \
	packaging/debian/xmms.lintian-overrides \
	packaging/debian/copyright \
	packaging/debian/libxmms-dev.install \
	packaging/debian/rules \
	packaging/debian/source/format \
	packaging/debian/xmms.docs \
	packaging/debian/xmms.install \
	packaging/icons/hicolor/16x16/apps/xmms.png \
	packaging/icons/hicolor/22x22/apps/xmms.png \
	packaging/icons/hicolor/24x24/apps/xmms.png \
	packaging/icons/hicolor/32x32/apps/xmms.png \
	packaging/icons/hicolor/36x36/apps/xmms.png \
	packaging/icons/hicolor/48x48/apps/xmms.png \
	packaging/icons/hicolor/64x64/apps/xmms.png \
	packaging/icons/hicolor/72x72/apps/xmms.png \
	packaging/icons/hicolor/96x96/apps/xmms.png \
	packaging/icons/hicolor/128x128/apps/xmms.png \
	packaging/icons/hicolor/192x192/apps/xmms.png \
	packaging/icons/hicolor/256x256/apps/xmms.png \
	packaging/icons/hicolor/512x512/apps/xmms.png \
	packaging/xmms.desktop \
	site/assets/style.css \
	site/index.html \
	tests/Makefile \
	tests/fixture-input-plugin.c \
	tests/fixture-output-plugin.c \
	tests/test-app-icon.c \
	tests/test-alsa-volume.c \
	tests/test-bitmap-font.c \
	tests/test-charset-repair.c \
	tests/test-ctrlproto.c \
	tests/test-vis-redraw.c \
	tests/test-playlist-model.c \
	tests/test-equalizer-presets.c \
	tests/test-eq-preset-incomplete.c \
	tests/test-equalizer-window.c \
	tests/test-eq-state.c \
	tests/test-filebrowser.c \
	tests/test-font-load.c \
	tests/test-golden-parity.c \
	tests/baselines/equalizer-1x-normal.png \
	tests/baselines/equalizer-1x-windowshaded.png \
	tests/baselines/equalizer-2x-normal.png \
	tests/baselines/equalizer-2x-windowshaded.png \
	tests/baselines/equalizer-3x-normal.png \
	tests/baselines/equalizer-3x-windowshaded.png \
	tests/baselines/main-1x-normal.png \
	tests/baselines/main-1x-windowshaded.png \
	tests/baselines/main-2x-normal.png \
	tests/baselines/main-2x-windowshaded.png \
	tests/baselines/main-3x-normal.png \
	tests/baselines/main-3x-windowshaded.png \
	tests/baselines/playlist-1x-normal.png \
	tests/baselines/playlist-1x-windowshaded.png \
	tests/baselines/playlist-2x-normal.png \
	tests/baselines/playlist-2x-windowshaded.png \
	tests/baselines/playlist-3x-normal.png \
	tests/baselines/playlist-3x-windowshaded.png \
	tests/test-hidpi-scale.c \
	tests/test-hidpi-startup.c \
	tests/test-dock-resnap.c \
	tests/test-playlist-wheel.c \
	tests/test-skinnedwin-layout.c \
	tests/test-c-lint.sh \
	tests/test-comment-guard.sh \
	tests/test-file-length-guard.sh \
	tests/test-intl-generated-sources.sh \
	tests/test-keyboard-shortcuts.c \
	tests/test-menu-popup.c \
	tests/test-mpg123-file-duration.c \
	tests/test-mpg123-fileinfo.c \
	tests/test-mpg123-stream-position.c \
	tests/test-outputplugin.c \
	tests/test-output-pacing.c \
	tests/test-output-core.c \
	tests/test-output-drain.c \
	tests/test-output-convert.c \
	tests/test-bare-launch.sh \
	tests/test-package-recipes.sh \
	tests/test-plugin-linkage.sh \
	tests/test-pluginenum.c \
	tests/test-playlist-font-scale.c \
	tests/test-popup-position.c \
	tests/test-popup-interaction.c \
	tests/test-prefplugin.c \
	tests/test-save-dialog.c \
	tests/mini-wm.c \
	tests/mini-wm.h \
	tests/test-spawn-common.c \
	tests/test-spawn-common.h \
	tests/test-golden-capture.c \
	tests/test-golden-capture.h \
	tests/test-x11-capture.c \
	tests/test-x11-capture.h \
	tests/test-release-tools.sh \
	tests/test-text-filter.c \
	tests/test-util-header.c \
	tests/test-xentry.c \
	tools/build-deb.sh \
	tools/build-site.sh \
	tools/check-release-version.sh \
	tools/cppcheck-suppressions.txt \
	tools/check-comment-ratio.py \
	tools/check-file-length.py \
	tools/file-length-baseline.txt \
	tools/run-c-lint.sh \
	tools/extract-release-notes.sh \
	tools/generate-app-icon.py \
	xmms.m4

m4datadir = $(datadir)/aclocal
m4data_DATA = xmms.m4

man_MANS = xmms.1 wmxmms.1

.PHONY: deb lint

lint:
	$(SHELL) '$(top_srcdir)/tools/run-c-lint.sh'

deb:
	@archive='$(DEB_SOURCE_ARCHIVE)'; \
	if test -z "$$archive"; then \
		$(MAKE) dist-gzip; \
		archive='$(top_builddir)/$(PACKAGE)-$(VERSION).tar.gz'; \
	fi; \
	$(SHELL) '$(top_srcdir)/tools/build-deb.sh' '$(VERSION)' \
		"$$archive" '$(DEB_OUTPUT_DIR)' '$(top_srcdir)/packaging'

DEB_OUTPUT_DIR = $(top_builddir)/deb-artifacts

check-local:
	$(mkdir_p) tests
	@top_srcdir=`cd $(top_srcdir) && pwd`; top_builddir=`pwd`; \
	$(MAKE) -C tests -f "$$top_srcdir/tests/Makefile" \
		srcdir="$$top_srcdir/tests" top_srcdir="$$top_srcdir" \
		top_builddir="$$top_builddir" check

clean-local:
	@if test -d tests; then \
		top_srcdir=`cd $(top_srcdir) && pwd`; \
		$(MAKE) -C tests -f "$$top_srcdir/tests/Makefile" \
			srcdir="$$top_srcdir/tests" top_srcdir="$$top_srcdir" clean; \
	fi
