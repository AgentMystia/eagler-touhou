// WPE WebKit 2.54 renamed WPE_SETTING_DISABLE_ANIMATIONS to
// WPE_SETTING_REDUCED_MOTION. flutter_inappwebview_linux 0.1.0-beta.1 still
// uses the old name; map it for system headers that only expose the new one.
#pragma once

#ifdef LAUNCHER_WPE_NO_THEME_COLOR
#include <wpe/webkit.h>
// Older WPE releases cannot report a page's optional meta theme color.
// Return the plugin's normal "no color" result without reading the output.
static inline gboolean launcher_no_theme_color(WebKitWebView*, WebKitColor*) {
  return FALSE;
}
#define webkit_web_view_get_theme_color launcher_no_theme_color
#endif

#ifndef WPE_SETTING_DISABLE_ANIMATIONS
// Same string as WPE_SETTING_REDUCED_MOTION in WPE WebKit 2.54+.
#define WPE_SETTING_DISABLE_ANIMATIONS "/wpe-platform/reduced-motion"
#endif
