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
endfunction()

launcher_align_wpe_settings_compat()
