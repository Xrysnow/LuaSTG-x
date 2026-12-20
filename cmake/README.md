# CMake structure

The top-level `CMakeLists.txt` keeps project initialization, application target
creation, and the order of the configuration steps. These modules are included
in the top-level directory scope; their source and binary directory context is
unchanged by the file layout.

1. `MSVCDebugInfo.cmake` runs before `project()` to select embedded MSVC debug
   information for compiler initialization.
2. `Options.cmake` declares application options, sets the internal `CC_USE_GFX`
   CMake variable to ON, and migrates the legacy Lua binding diagnostics option.
3. `CocosSetup.cmake` maps application options to cocos settings and includes
   `CocosBuildSet.cmake` for platform detection, Apple build defaults, and Lua
   binding diagnostics. It then builds cocos and its extensions and applies
   project-specific dependency target fixes.
4. `Sources.cmake` collects resources, headers, sources, and platform entry
   points. It runs after cocos so FairyGUI bindings follow the actual target.
5. The top-level file creates the application, links Lua and cocos extensions,
   and sets the output and resource synchronization targets.
6. `Modules.cmake` adds application modules and their dependencies, including
   module-specific deployment such as Apple FFmpeg embedding.
7. `AppPlatform.cmake` configures application bundles, Windows DLL copying, and
   Linux resource and runtime deployment after the module link graph is complete.

The renderer always uses gfx. `CC_USE_GFX` remains a CMake variable for
compatibility. There is no public renderer-selection option.

# FairyGUI

FairyGUI is enabled by default. Disable it with either
`-DLSTGX_NO_FAIRY_GUI=ON` or `-DCC_ENABLE_EXT_FAIRYGUI=OFF`.
It is enabled only when the engine option is ON and the disable override is OFF.
The library, Lua binding sources, and Lua registration follow the same state.
Without FairyGUI, the bundled main scene uses the existing ImGui launcher.

`LSTGX_NO_FAIRY_GUI` temporarily overrides the engine option without overwriting
its cached value. Switching it back to OFF restores that preference; if
`CC_ENABLE_EXT_FAIRYGUI` was explicitly OFF, also set it to ON to enable FairyGUI.
Reconfigure the same build directory after changing either option.

# Linux runtime deployment

On native Linux, linking also creates a movable runtime directory at
`<build>/deploy/LuaSTG-x/<config>/` containing the executable, its non-system
shared libraries, `src/`, and `res/`. An empty build type omits `<config>`.

Refresh it after changing resources or prebuilt libraries:

```sh
cmake --build <build> --target deploy-LuaSTG-x
```

For multi-config generators, select the configuration:

```sh
cmake --build <build> --target deploy-LuaSTG-x --config Release
```

Copy the whole deployment directory; `bin/` remains the development output.
Deployment requires `objdump` and enabled RPATH. The destination still needs
compatible Linux system libraries. Libraries under `/lib`, `/lib32`, `/lib64`,
`/usr/lib`, `/usr/lib32`, and `/usr/lib64`, and plugins loaded only through
`dlopen`, are not bundled.

Refresh updates/adds files without removing old files. Use a fresh build directory
when a distribution must exclude obsolete resources or dependencies.

## Linux AppImage packaging

Configure a native Linux build from the LuaSTG-x source root and build the
packaging target. `CC_BUILD_APPIMAGE` is enabled by default:

```sh
cmake -S . -B build-appimage -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-appimage --target appimage-LuaSTG-x
```

On x86_64 the resulting image is `build-appimage/packages/Release/LuaSTG-x-x86_64.AppImage`.
See [packaging tools and configuration](../frameworks/cocos-x/cmake/README.md#linux-appimage-packaging).
With video enabled, make the prebuilt FFmpeg library's dependencies available
when linking and packaging. The AppImage starts with a writable working directory
at `$XDG_CONFIG_HOME/LuaSTG-x`, falling back to `$HOME/.config/LuaSTG-x`.
Use that directory's `mod/` for user-installed MODs.

# Video textures

LuaSTG-x builds video textures and registers the Lua `video` module by default.
Use `-DCC_ENABLE_VIDEO_TEXTURE=OFF` to disable both and skip linking FFmpeg.
This replaces the inverse `LSTGX_NO_VIDEO` option. Android Gradle builds accept
the same setting as `-PCC_ENABLE_VIDEO_TEXTURE=OFF`.

## Apple FFmpeg

Apple builds use the expanded avbuild FFmpeg 9.0 lite package at
`frameworks/cocos-x/external/ffmpeg-prebuilt/apple/`: `FFmpeg.xcframework` and its
matching `include/` directory. CMake uses these files directly, without extracting or
copying the package during configuration. The original archive is retained in
`_misc/_external/ffmpeg-9.0/`.

Preserve the macOS framework's relative symbolic links (`Versions/Current`,
`FFmpeg`, and `Resources`). On Windows, enable Developer Mode and Git's
`core.symlinks=true` in the repository containing the package. Directory links
must be created as directory symbolic links, and native Windows link targets
must use backslashes; Git normalizes them to forward slashes for other platforms.
The package's `.gitattributes` disables line-ending conversion inside the
XCFramework so that signed files retain their original bytes.

CMake 3.28 or newer links the XCFramework through `ext_ffmpeg` and selects the
platform slice. The package includes macOS arm64/x86_64, iOS arm64, and iOS
simulator arm64/x86_64 slices; other engine dependencies may restrict which
architectures the complete application can build.
The arm64 slices require macOS 11 or newer and iOS 14 or newer for the simulator;
the iOS device slice has a lower deployment minimum.

Use the Xcode generator (`-G Xcode`) for automatic framework embedding and
code signing with the application's signing settings. Other generators copy
the selected framework into the app's `Frameworks` directory after linking;
signing the completed app remains a separate deployment step.
Apple prebuilt libraries are maintained only in `apple/`.

## Physics dependencies

2D and 3D physics are enabled by default. Use `CC_USE_PHYSICS_2D=OFF` to
disable 2D. The app builds 3D physics exclusively from the bundled
`frameworks/cocos-x/external/PhysX-Cross` submodule for its target architecture
and configuration. Use `CC_ENABLE_PHYSX=OFF` to skip that build and 3D physics.
See the [cocos-x build guide](../frameworks/cocos-x/cmake/README.md).
