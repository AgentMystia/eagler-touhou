# Keep the pinned plugin compatible with the system WPE WebKit.
include(CheckCXXSymbolExists)
include(CMakePushCheckState)

function(launcher_align_wpe_settings_compat)
  set(_plugin flutter_inappwebview_linux_plugin)
  if(NOT TARGET ${_plugin})
    message(FATAL_ERROR "The launcher requires the Linux InAppWebView plugin")
  endif()
  get_target_property(_upstream ${_plugin} SOURCE_DIR)
  file(STRINGS "${_upstream}/../pubspec.yaml" _version REGEX "^version:")
  if(NOT _version STREQUAL "version: 0.1.0-beta.1")
    message(FATAL_ERROR "Review the WPE settings compat shim before changing its pinned version")
  endif()

  # Use the same pkg-config module as the plugin, including its FDO builds.
  get_directory_property(_webkit DIRECTORY "${_upstream}" DEFINITION WPE_WEBKIT_MODULE_NAME)
  pkg_check_modules(LAUNCHER_WPE REQUIRED IMPORTED_TARGET "${_webkit}")
  cmake_push_check_state(RESET)
  set(CMAKE_REQUIRED_LIBRARIES PkgConfig::LAUNCHER_WPE)
  unset(LAUNCHER_WPE_HAS_THEME_COLOR CACHE)
  check_cxx_symbol_exists(webkit_web_view_get_theme_color "wpe/webkit.h"
    LAUNCHER_WPE_HAS_THEME_COLOR)
  cmake_pop_check_state()
  if(NOT LAUNCHER_WPE_HAS_THEME_COLOR)
    target_compile_definitions(${_plugin} PRIVATE LAUNCHER_WPE_NO_THEME_COLOR=1)
  endif()
  target_compile_options(${_plugin} PRIVATE
    "-include${CMAKE_CURRENT_LIST_DIR}/wpe_settings_compat.h")

  # The pinned plugin forwards GError::code without its domain. In particular
  # G_RESOLVER_ERROR_NOT_FOUND (0) cannot be decoded by WebResourceError.
  # Substitute only the load-failure conversion, leaving the Pub cache intact.
  set(_view "in_app_webview/in_app_webview.cc")
  get_target_property(_sources ${_plugin} SOURCES)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_upstream}/${_view}")
  file(READ "${_upstream}/${_view}" _original)
  string(REPLACE "error ? static_cast<int64_t>(error->code) : -1"
    "launcher_wpe_load_error(error)" _patched "${_original}")
  if(NOT _view IN_LIST _sources OR _patched STREQUAL _original)
    message(FATAL_ERROR "Review the pinned WPE load-error conversion")
  endif()
  set(_output "${CMAKE_CURRENT_BINARY_DIR}/wpe_load.cc")
  if(EXISTS "${_output}")
    file(READ "${_output}" _previous)
  endif()
  if(NOT _previous STREQUAL _patched)
    file(WRITE "${_output}" "${_patched}")
  endif()
  list(REMOVE_ITEM _sources "${_view}")
  set_property(TARGET ${_plugin} PROPERTY SOURCES "${_sources};${_output}")
  target_include_directories(${_plugin} PRIVATE "${_upstream}/in_app_webview")
endfunction()

launcher_align_wpe_settings_compat()
