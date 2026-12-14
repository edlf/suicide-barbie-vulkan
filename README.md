###  Suicide Barbie by The Black Lotus
####      Vulkan port, built with CMake

The demo rendered with Vulkan 1.3, using SDL3 for the window, input and audio and GLSL shaders.
It runs from start to end with the intro, music and effects ported from the PSP release, and like the PSP release it closes
by itself once the music has faded out (at 557 s). Any key skips the intro.
Windows is the platform it is built and tested on; Linux support is in progress.


#### Requirements
* CMake 3.24 or newer and a C++17 compiler (Visual Studio 2022 on Windows; the one that comes with Visual Studio works)
* The [Vulkan SDK](https://vulkan.lunarg.com/) 1.3 or newer, for the headers, the loader and `glslc`, which compiles the shaders during the build
* A GPU and driver with Vulkan 1.3 and `VK_KHR_push_descriptor`
* SDL3, stb and Dear ImGui are downloaded by CMake when it configures the project (`FetchContent`), so the first configure needs an internet connection
* zlib is in `zlib`, and Lua 5.5.1, used by the player and the exporter for the `.props` files, in `ThirdParty`
* Only for exporting the assets: the [Autodesk FBX SDK 2020.3](https://aps.autodesk.com/developer/overview/fbx-sdk) (under Autodesk's own licence, so it is not included), installed in its default folder or pointed to by `FBX_SDK_DIR`. Without it `ImportScene` and `ConvertFbx` are skipped with a warning and the demo still builds


#### Building and running
```
cmake -S . -B build/cmake -G "Visual Studio 17 2022" -A x64
cmake --build build/cmake --config Release
```
or `powershell -ExecutionPolicy Bypass -File build.ps1` (`-Configuration Debug` for another configuration, `-Package` to also write
`build\package\SuicideBarbie-Windows.zip`), which finds CMake on the PATH or in Visual Studio 2022 and checks for the Vulkan SDK first.
* The demo is written to `build/cmake/bin/<configuration>/SuicideBarbie.exe`, with its shaders in the `shaders` folder next to it
* It runs from the `BarbieData` folder: start it there, or from Visual Studio, where the debugger's working directory is already set to it
* Debug builds open a console and turn on the Vulkan validation layers when they are installed

On Linux, `./build.sh` configures and builds in `build/linux-release` (`./build.sh Debug` in `build/linux-debug`; `--package` also writes
`build/package/SuicideBarbie-Linux.tar.gz`). It uses the system CMake and Vulkan SDK when they are recent enough, and otherwise downloads
a pinned, checksum-verified CMake 3.31 and LunarG Vulkan SDK into `build/deps`, so no root access is needed. A C++ compiler and the
X11/Wayland and audio development headers SDL3 builds against must be installed (the list is at the top of the script).
Run the demo from `BarbieData`: `cd BarbieData && ../build/linux-release/bin/SuicideBarbie`.


#### Packaging
`powershell -ExecutionPolicy Bypass -File dist.ps1` builds the demo in Release and packs it into `build\package\SuicideBarbie-Windows.zip`:
the executable, its shaders, and of `BarbieData` only what the demo loads (the `vulkan` export folders, the intro and the music, as Ogg Vorbis only; the demo plays `music/suicidebarbie.ogg`, or the WAV when there is no Ogg file).
Everything shares one folder, so the demo starts by opening `SuicideBarbie.exe`. The install rules at the end of `CMakeLists.txt`
decide what goes in; on Linux CPack makes a `.tar.gz` from the same rules.


#### Keys
| Key | Action |
| --- | --- |
| Space | pause and resume |
| Left / Right | seek one second back or forward, a hundredth of a second with Alt |
| Up / Down | play faster or slower |
| R | restart from the beginning |
| F11, Alt+Enter | switch between fullscreen, which the demo starts in, and a window |
| F12 | show or hide the overlay (Dear ImGui): the frame time and memory meter, and a playback window to pause, step, seek, change the speed, jump to a scene and loop it |
| Esc | quit |

#### Textures
As in the PSP release, the scenes' textures are loaded and freed while the demo plays, at the release's load points
(`TestDemo.cpp`): each loads the textures of the scenes to come and frees those of the scenes past. The files are read on a
thread of their own and the textures made at the start of a frame (`Modules/player/vkTextureStreamer.cpp`); after a seek the
load points up to the new time are played again, so the textures are those of playing up to it. At most about 38 MB of
textures are on the GPU at once, against 148 MB for all of them. `SuicideBarbie --preload-textures` loads every texture
before the demo starts instead.

#### Recording a video
`SuicideBarbie --record suicidebarbie.mp4` renders the demo, without the intro, into an H.264 video with the music as its
soundtrack, at 60 frames a second unless `--record-fps 120` asks for another rate. It needs `ffmpeg` on the PATH. The demo advances by exactly one video frame per drawn
frame, so the video is smooth however slow the GPU is. The frames come from the off-screen render target, so the video
can be larger than the display: `--record-size 3840x2176` sets its size (even numbers, by default 1920x1088, 4 times
the PSP's 480x272). Keep the PSP's aspect ratio, which the scenes were framed for. While recording, the window shows a scaled
preview, every texture is loaded before the demo starts, and Esc stops the recording and keeps what was recorded.


#### Exporting the assets
The exported data is committed, so this is only needed after changing a scene (`.fbx`, `.props` or textures) or the intro frames.
* `Tools/ImportScene` is the exporter of the original repository ported to the FBX SDK 2020.3, using stb for the textures: `ImportScene <scene.fbx>` writes the scene to the `vulkan` folder next to it
* The FBX files of `bull1` and `bull2` (the two scenes of the gun firing) are the final versions, from which polygons the cameras do not show were removed for speed after the first PSP release candidate (RC1). From other angles, such as the overlay's playback controls allow, the gaps show: half of the inside of the silencer, parts of the pistol and of the bullets. The demo uses the more complete RC1 meshes instead, kept in the `psp` folder of those scenes; `Tools/ConvertPspMesh` converts them to the player's format, and their `goVulkan.bat` runs it (through `BarbieData\convertPspMeshes.bat`) after `ImportScene`
* `Tools/CompressIntroAnim` packs the intro logo frames (`BarbieData/intro/logo`) into `loop128.bin` and `loop16.bin`
* The build writes the tools to `build/cmake/bin/tools`, where `BarbieData\exportTools.bat` finds them; set `MUTALISK_TOOLS` to use them from another folder
* `BarbieData\goVulkan.bat` exports every scene and the intro, `BarbieData\buildSceneVulkan.bat beer\beer1` a single folder, and each folder's `goVulkan.bat` works on its own too
* The exporter writes a log next to each scene (`<scene>.fbx.out`); the scripts stop with an error when a scene file is not produced
* Compared with the committed data, a fresh export differs in: rotation keys where the old FBX SDK computed slightly inaccurate quaternions, the normals of the three meshes whose FBX files have none (`GlassWindow`, and `polySurface1` and `polySurface2` of `mix2`), and light and material fields the old exporter left uninitialised


#### Opening the scenes in Blender
The scenes are FBX 6.1, which Blender does not import. `Tools/ConvertFbx` rewrites them as binary FBX 7.4 with the FBX SDK, changing nothing else.
* `BarbieData\convertFbx.bat` writes `<scene>.fbx74.fbx` next to every scene
* `BarbieData\checkFbxRoundTrip.ps1` exports every scene from the original and from the FBX 7.4 file, in a copy of `BarbieData`, and fails if any exported file differs: `powershell -ExecutionPolicy Bypass -File BarbieData\checkFbxRoundTrip.ps1`
* The `.props` files stay as they are: Blender does not see the shader, blend and wrap settings they hold
* Only the exporter in `Tools/ImportScene` reads FBX 7.4; the original `ImportScene.exe` of 2006 does not


Check the original prod at: [theblacklotus/suicide-barbie](https://github.com/theblacklotus/suicide-barbie)

####  License

The source code found in this repository is licensed under the [MIT license](LICENSE) (*except where other licenses apply*).
The source assets (*textures, meshes, etc, found under [BarbieData](BarbieData)*) are Copyright © 2020 The Black Lotus and licensed under a [CC BY-SA 4.0 license](https://creativecommons.org/licenses/by-sa/4.0/).
