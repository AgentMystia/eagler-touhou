// WPE WebKit 2.54 renamed WPE_SETTING_DISABLE_ANIMATIONS to
// WPE_SETTING_REDUCED_MOTION. flutter_inappwebview_linux 0.1.0-beta.1 still
// uses the old name; map it for system headers that only expose the new one.
#pragma once

#include <wpe/webkit.h>

// WPE forwards GLib failures as well as WebKit errors. Only WebKit codes
// have the meaning expected by the Dart side of the Linux plugin.
static inline int launcher_wpe_load_error(const GError* error) {
  if (!error) return WEBKIT_NETWORK_ERROR_FAILED;
  if (g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
    return WEBKIT_NETWORK_ERROR_CANCELLED;
  if (error->domain == G_RESOLVER_ERROR || error->domain == G_IO_ERROR)
    return WEBKIT_NETWORK_ERROR_TRANSPORT;
  return error->code;
}

#ifdef LAUNCHER_WPE_NO_THEME_COLOR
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
