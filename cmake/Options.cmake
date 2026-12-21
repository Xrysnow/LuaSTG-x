# Application options and Lua binding diagnostics.

option(LSTGX_NO_LIVE2D    "No live2d module"     OFF)
option(CC_ENABLE_VIDEO_TEXTURE "Build FFmpeg video textures" ON)
option(LSTGX_NO_YUESCRIPT "No Yuescript module"   ON)
option(LSTGX_NO_FAIRY_GUI "No FairyGUI module"   OFF)

# Cubism Core 5-r.5 records these minimum OS versions in both architectures.
# Resolve the deployment target before cocos and its dependencies pick defaults.
if(APPLE AND NOT LSTGX_NO_LIVE2D AND CMAKE_SYSTEM_NAME MATCHES "^(Darwin|iOS)$")
    if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
        set(_cubism_minimum 26.2)
        set(_deployment_attribute CMAKE_XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET)
    else()
        set(_cubism_minimum 15.7)
        set(_deployment_attribute CMAKE_XCODE_ATTRIBUTE_MACOSX_DEPLOYMENT_TARGET)
    endif()
    if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
        if(XCODE AND ${_deployment_attribute})
            set(CMAKE_OSX_DEPLOYMENT_TARGET "${${_deployment_attribute}}")
        else()
            set(CMAKE_OSX_DEPLOYMENT_TARGET "${_cubism_minimum}")
        endif()
    endif()
    if(CMAKE_OSX_DEPLOYMENT_TARGET VERSION_LESS _cubism_minimum OR
       (XCODE AND DEFINED ${_deployment_attribute} AND ${_deployment_attribute} VERSION_LESS _cubism_minimum))
        message(FATAL_ERROR "Cubism Core 5-r.5 requires a deployment target of ${_cubism_minimum} "
            "or later for ${CMAKE_SYSTEM_NAME}. Raise CMAKE_OSX_DEPLOYMENT_TARGET and any Xcode "
            "override, or configure with -DLSTGX_NO_LIVE2D=ON.")
    endif()
    unset(_deployment_attribute)
    unset(_cubism_minimum)
endif()

# Discard retired ANGLE switches from existing build directories.
unset(LSTGX_USE_ANGLE CACHE)
unset(LSTGX_USE_ANGLE)
unset(CC_USE_ANGLE CACHE)
unset(CC_USE_ANGLE)

if(DEFINED LSTGX_NO_VIDEO)
    message(WARNING "LSTGX_NO_VIDEO is no longer used. Set CC_ENABLE_VIDEO_TEXTURE=ON or OFF.")
    unset(LSTGX_NO_VIDEO CACHE)
    unset(LSTGX_NO_VIDEO)
endif()

# Keep the internal CMake variable for compatibility.
set(CC_USE_GFX ON)

# Preserve an explicitly selected policy when upgrading the local cache.
if(DEFINED LSTGX_LUA_BINDING_CHECKS)
    if(NOT DEFINED CC_LUA_BINDING_CHECKS)
        set(CC_LUA_BINDING_CHECKS "${LSTGX_LUA_BINDING_CHECKS}" CACHE STRING "Lua binding diagnostics: AUTO, ON or OFF")
    endif()
    unset(LSTGX_LUA_BINDING_CHECKS CACHE)
    unset(LSTGX_LUA_BINDING_CHECKS)
endif()

message("LSTGX_NO_LIVE2D: ${LSTGX_NO_LIVE2D}")
message("CC_ENABLE_VIDEO_TEXTURE: ${CC_ENABLE_VIDEO_TEXTURE}")
message("LSTGX_NO_YUESCRIPT: ${LSTGX_NO_YUESCRIPT}")
message("LSTGX_NO_FAIRY_GUI: ${LSTGX_NO_FAIRY_GUI}")
