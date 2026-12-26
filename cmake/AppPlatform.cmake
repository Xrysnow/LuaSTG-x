# Configure application packaging and runtime deployment after linking modules.

if(APPLE)
    set_target_properties(${APP_NAME} PROPERTIES RESOURCE "${APP_UI_RES}")
    if(MACOSX)
        if(CC_ENABLE_WEBVIEW)
            get_target_property(_cocos_build_dir cocos2d BINARY_DIR)
            set(_webview_license "${_cocos_build_dir}/webview/LICENSE")
            cocos_mark_resources(BASEDIR "${_cocos_build_dir}" FILES "${_webview_license}")
            target_sources(${APP_NAME} PRIVATE "${_webview_license}")
        endif()
        set_target_properties(${APP_NAME} PROPERTIES
            MACOSX_BUNDLE_INFO_PLIST "${RUNTIME_SRC_ROOT}/proj.ios_mac/mac/Info.plist"
            # Run the built bundle with its embedded frameworks, including
            # when it is moved away from the build tree or video is disabled.
            BUILD_WITH_INSTALL_RPATH TRUE
            INSTALL_RPATH "@executable_path/../Frameworks"
            INSTALL_RPATH_USE_LINK_PATH FALSE
        )
        # The legacy Intel LuaJIT layout produces an invalid low-address arm64
        # executable. Keep the platform's normal image/pagezero layout on arm64.
        if(CMAKE_OSX_ARCHITECTURES STREQUAL "x86_64"
           OR (NOT CMAKE_OSX_ARCHITECTURES AND CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64"))
            set_target_properties(${APP_NAME} PROPERTIES
                LINK_FLAGS "-pagezero_size 10000 -image_base 100000000"
            )
        endif()
    elseif(IOS)
        if(NOT MACOSX_BUNDLE_GUI_IDENTIFIER)
            set(MACOSX_BUNDLE_GUI_IDENTIFIER "com.xrysnow.lstgx")
        endif()
        # Xcode uses the caller's signing settings for the app and embedded frameworks.
        set(LSTGX_IOS_INFO_PLIST "${RUNTIME_SRC_ROOT}/proj.ios_mac/ios/Info.plist")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${LSTGX_IOS_INFO_PLIST}")
        set_target_properties(${APP_NAME} PROPERTIES
            MACOSX_BUNDLE_INFO_PLIST "${LSTGX_IOS_INFO_PLIST}"
            MACOSX_BUNDLE_GUI_IDENTIFIER "${MACOSX_BUNDLE_GUI_IDENTIFIER}"
            XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${MACOSX_BUNDLE_GUI_IDENTIFIER}"
            BUILD_WITH_INSTALL_RPATH TRUE
            INSTALL_RPATH "@executable_path/Frameworks"
            INSTALL_RPATH_USE_LINK_PATH FALSE
        )
        if(NOT DEFINED CMAKE_XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY)
            set_target_properties(${APP_NAME} PROPERTIES XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2")
        endif()
        if(XCODE)
            set_xcode_property(${APP_NAME} ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon")
        else()
            # Makefiles and Ninja copy RESOURCE entries verbatim. Compile the
            # launch screen and icons before the caller signs the bundle.
            if(CMAKE_OSX_SYSROOT MATCHES "[Ss]imulator")
                set(_ios_sdk iphonesimulator)
            else()
                set(_ios_sdk iphoneos)
            endif()
            set(_storyboard "${LSTGX_IOS_UI_DIR}/LaunchScreen.storyboard")
            set(_catalog "${LSTGX_IOS_UI_DIR}/Images.xcassets")
            file(GLOB_RECURSE _icons CONFIGURE_DEPENDS "${_catalog}/*")
            set_property(TARGET ${APP_NAME} APPEND PROPERTY LINK_DEPENDS
                "${_storyboard}" "${LSTGX_IOS_INFO_PLIST}" ${_icons})
            # Always merge into a fresh plist. A previous link may have left
            # CFBundleIcons in the bundle, and PlistBuddy skips duplicate keys.
            block()
                set(MACOSX_BUNDLE_EXECUTABLE_NAME "${APP_NAME}")
                configure_file("${LSTGX_IOS_INFO_PLIST}" "iOS-Info.plist")
            endblock()
            set(_app_icons "AppIcon-$<CONFIG>.plist")
            set(_bundle "$<TARGET_BUNDLE_DIR:${APP_NAME}>")
            set(_ui_args --target-device iphone --target-device ipad
                --minimum-deployment-target "${CMAKE_OSX_DEPLOYMENT_TARGET}")
            add_custom_command(TARGET ${APP_NAME} POST_BUILD
                COMMAND xcrun --sdk ${_ios_sdk} ibtool ${_ui_args}
                    --compile "${_bundle}/LaunchScreen.storyboardc" "${_storyboard}"
                COMMAND xcrun --sdk ${_ios_sdk} actool ${_ui_args} --platform ${_ios_sdk}
                    --app-icon AppIcon --output-partial-info-plist "${_app_icons}"
                    --compile "${_bundle}" "${_catalog}"
                COMMAND /usr/libexec/PlistBuddy -c "Merge iOS-Info.plist" "${_app_icons}"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_app_icons}" "${_bundle}/Info.plist"
                VERBATIM
            )
        endif()
    endif()
    if(MACOSX OR IOS)
        get_target_property(LSTGX_OPENAL_FRAMEWORK OpenAL FRAMEWORK)
        if(LSTGX_OPENAL_FRAMEWORK)
            if(XCODE)
                set_property(TARGET ${APP_NAME} APPEND PROPERTY XCODE_EMBED_FRAMEWORKS OpenAL)
                set_target_properties(${APP_NAME} PROPERTIES
                    XCODE_EMBED_FRAMEWORKS_CODE_SIGN_ON_COPY ON
                    XCODE_EMBED_FRAMEWORKS_REMOVE_HEADERS_ON_COPY ON
                )
            else()
                add_custom_command(TARGET ${APP_NAME} POST_BUILD
                    COMMAND /usr/bin/ditto "$<TARGET_BUNDLE_DIR:OpenAL>"
                        "$<TARGET_BUNDLE_CONTENT_DIR:${APP_NAME}>/Frameworks/soft_oal.framework"
                    VERBATIM
                )
            endif()
        endif()
    endif()
elseif(WINDOWS)
    cocos_copy_target_dll(${APP_NAME})
    if(MSVC)
        target_compile_options(${APP_NAME} PUBLIC /Z7)
        target_compile_options(${APP_NAME} PUBLIC /wd4244) # disable warning 4244
        set_property(TARGET ${APP_NAME} APPEND_STRING PROPERTY LINK_FLAGS " /SAFESEH:NO")
    endif()
    if(WIN64)
        set(PVR_ROOT ${COCOS_ROOT_PATH}/external/PVRVFrame/prebuilt/win64)
    else()
        set(PVR_ROOT ${COCOS_ROOT_PATH}/external/PVRVFrame/prebuilt/win32)
    endif()
    function(copy_custom_file target file)
        get_filename_component(file_name ${file} NAME)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${file} "$<TARGET_FILE_DIR:${APP_NAME}>/${file_name}"
        )
    endfunction()
    copy_custom_file(${APP_NAME} ${PVR_ROOT}/libEGL.dll)
    copy_custom_file(${APP_NAME} ${PVR_ROOT}/libGLES_CM.dll)
    copy_custom_file(${APP_NAME} ${PVR_ROOT}/libGLESv2.dll)
elseif(LINUX)
    include("${CMAKE_CURRENT_LIST_DIR}/LinuxRuntime.cmake")
    lstgx_deploy_linux_runtime(${APP_NAME}
        RESOURCE_DIRS "${res_res_folders}" "${res_src_folders}")
    if(CC_BUILD_APPIMAGE AND COMMAND cocos_add_appimage)
        cocos_add_appimage(${APP_NAME}
            DESKTOP_FILE "${RUNTIME_SRC_ROOT}/proj.linux/com.xrysnow.lstgx.desktop"
            ICON_FILE "${RUNTIME_SRC_ROOT}/proj.android/app/res/mipmap-xxxhdpi/ic_launcher.png"
            APP_RUN "${RUNTIME_SRC_ROOT}/proj.linux/AppRun.in"
            RESOURCE_DIRS ${res_res_folders} ${res_src_folders})
    endif()
endif()
# copy resource on linux next to the executable, matching FileUtilsLinux's root
if(LINUX)
    # Use the output directory set by setup_cocos_app_config. TARGET_FILE_DIR
    # would create a dependency cycle with SYNC_RESOURCE under CMP0112 OLD.
    get_target_property(APP_RES_DIR ${APP_NAME} RUNTIME_OUTPUT_DIRECTORY)
    if(CMAKE_CONFIGURATION_TYPES)
        string(APPEND APP_RES_DIR "/$<CONFIG>")
    endif()
    add_custom_command(TARGET SYNC_RESOURCE-${APP_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${res_res_folders}" "${APP_RES_DIR}/res"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${res_src_folders}" "${APP_RES_DIR}/src"
        VERBATIM
    )
endif()
