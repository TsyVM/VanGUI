# VanGUIConfig.cmake — the prebuilt VanGUI 2.0 package.
#
#   list(APPEND CMAKE_PREFIX_PATH "path/to/VanGUI/cmake")
#   find_package(VanGUI REQUIRED)
#   target_link_libraries(my_app PRIVATE VanGUI::vangui)
#
# One library holds the core and every module. No configuration macros.
# Backends are source: add backends/<name> to your include path and
# #include the backend files in your program.

cmake_minimum_required(VERSION 3.28)

get_filename_component(_VG_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(_VG_INCLUDE "${_VG_ROOT}/include")
if(NOT EXISTS "${_VG_INCLUDE}/vangui/vangui.h")
    message(FATAL_ERROR "VanGUI: headers not found at ${_VG_INCLUDE}. Is the package layout intact?")
endif()

if(ANDROID)
    set(_VG_RELEASE "${_VG_ROOT}/lib/android-${ANDROID_ABI}/libvangui.a")
    set(_VG_DEBUG   "${_VG_RELEASE}")
elseif(WIN32 AND MSVC)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(_VG_ARCH "win-x64")
    else()
        set(_VG_ARCH "win-x86")
    endif()
    set(_VG_RELEASE "${_VG_ROOT}/lib/${_VG_ARCH}/Release/vangui.lib")
    set(_VG_DEBUG   "${_VG_ROOT}/lib/${_VG_ARCH}/Debug/vangui.lib")
else()
    message(FATAL_ERROR "VanGUI: this package has libraries for Windows (MSVC) and Android only. Build VanGUI from source for other platforms.")
endif()
if(NOT EXISTS "${_VG_RELEASE}")
    message(FATAL_ERROR "VanGUI: ${_VG_RELEASE} is not in this package.")
endif()

if(NOT TARGET VanGUI::vangui)
    add_library(VanGUI::vangui STATIC IMPORTED)
    set_target_properties(VanGUI::vangui PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${_VG_INCLUDE}"
        INTERFACE_COMPILE_FEATURES    "cxx_std_23"
        IMPORTED_CONFIGURATIONS       "RELEASE;DEBUG"
        IMPORTED_LOCATION             "${_VG_RELEASE}"
        IMPORTED_LOCATION_RELEASE     "${_VG_RELEASE}"
        IMPORTED_LOCATION_DEBUG       "${_VG_DEBUG}"
        MAP_IMPORTED_CONFIG_MINSIZEREL     "RELEASE"
        MAP_IMPORTED_CONFIG_RELWITHDEBINFO "RELEASE")
    if(MSVC)
        # The headers' comments are UTF-8; without /utf-8 some code pages warn (C4819).
        set_property(TARGET VanGUI::vangui APPEND PROPERTY INTERFACE_COMPILE_OPTIONS "/utf-8")
    endif()
endif()

set(VanGUI_BACKENDS_DIR "${_VG_ROOT}/backends")
set(VanGUI_FOUND TRUE)
