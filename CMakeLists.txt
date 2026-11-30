cmake_minimum_required(VERSION 3.24)
project(SuicideBarbie LANGUAGES C CXX)

# the code still uses std::auto_ptr, which C++17 removed
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(MSVC)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX)
  add_compile_options(/W3 /MP)
endif()

# dependencies

include(FetchContent)
FetchContent_Declare(SDL3
  URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-3.4.20.tar.gz
  URL_HASH SHA256=f3bb06f55bed9557227a700af2ea62e49497ebdf58037732a731a5fb3ef8581f)
FetchContent_Declare(stb
  GIT_REPOSITORY https://github.com/nothings/stb.git
  GIT_TAG 6b5799bae8a1fe3792691ef4b72ae26434c3e799)
FetchContent_Declare(imgui
  URL https://github.com/ocornut/imgui/archive/refs/tags/v1.91.9.tar.gz
  URL_HASH SHA256=3872a5f90df78fced023c1945f4466b654fd74573370b77b17742149763a7a7c)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
# only the window, events and audio are used; SDL's own 2D renderer and GPU API are not needed
foreach(unused SDL_RENDER SDL_GPU SDL_CAMERA SDL_JOYSTICK SDL_HAPTIC SDL_SENSOR SDL_POWER SDL_DIALOG SDL_TRAY SDL_X11_XTEST)
  set(${unused} OFF CACHE BOOL "" FORCE)
endforeach()
FetchContent_MakeAvailable(SDL3 stb imgui)

add_library(stb INTERFACE)
target_include_directories(stb INTERFACE ${stb_SOURCE_DIR})
# the Ogg Vorbis decoder for the music
add_library(stb_vorbis STATIC ${stb_SOURCE_DIR}/stb_vorbis.c)
target_compile_options(stb_vorbis PRIVATE $<IF:$<C_COMPILER_ID:MSVC>,/W0,-w>)
target_link_libraries(stb_vorbis PUBLIC stb)

find_package(Vulkan REQUIRED COMPONENTS glslc)

# Dear ImGui with its SDL3 and Vulkan backends, for the debug overlay (F12)
add_library(imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp)
target_include_directories(imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC SDL3::SDL3 Vulkan::Vulkan)

# zlib 1.1 and Lua 5.5, part of the repository

file(GLOB ZLIB_SOURCES zlib/*.c)
list(FILTER ZLIB_SOURCES EXCLUDE REGEX "maketree\\.c$")
add_library(zlib STATIC ${ZLIB_SOURCES})
target_include_directories(zlib PUBLIC zlib)
set_target_properties(zlib PROPERTIES C_STANDARD 90)

file(GLOB LUA_SOURCES ThirdParty/lua-5.5.1/src/*.c)
add_library(lua STATIC ${LUA_SOURCES})
target_include_directories(lua PUBLIC ThirdParty/lua-5.5.1/src)
if(UNIX)
  target_compile_definitions(lua PRIVATE LUA_USE_POSIX)
  target_link_libraries(lua PUBLIC m)
endif()
# third-party code, kept as released
foreach(library zlib lua)
  target_compile_options(${library} PRIVATE $<IF:$<C_COMPILER_ID:MSVC>,/W0,-w>)
endforeach()

# the scene data: maths, animation, the mutalisk formats and the Lua properties

file(GLOB MUTALISK_DATA_SOURCES Base/Math/*.cpp Modules/mutant/*.cpp Modules/mutalisk/*.cpp Modules/lua/*.cpp)
add_library(mutalisk_data STATIC ${MUTALISK_DATA_SOURCES})
target_include_directories(mutalisk_data PUBLIC ${CMAKE_SOURCE_DIR})
target_link_libraries(mutalisk_data PUBLIC zlib lua)

# the shaders, compiled to SPIR-V and installed in a shaders folder next to the demo

file(GLOB SHADER_SOURCES Shaders/*.vert Shaders/*.frag)
file(GLOB SHADER_INCLUDES Shaders/*.glsl)
set(SHADER_BINARIES)
foreach(shader ${SHADER_SOURCES})
  get_filename_component(name ${shader} NAME)
  set(binary ${CMAKE_BINARY_DIR}/shaders/${name}.spv)
  add_custom_command(OUTPUT ${binary}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/shaders
    COMMAND Vulkan::glslc --target-env=vulkan1.3 -Werror ${shader} -o ${binary}
    DEPENDS ${shader} ${SHADER_INCLUDES}
    COMMENT "Compiling ${name}")
  list(APPEND SHADER_BINARIES ${binary})
endforeach()
add_custom_target(shaders DEPENDS ${SHADER_BINARIES} SOURCES ${SHADER_SOURCES} ${SHADER_INCLUDES})

# the demo

# the effect library: what the materials of a scene ask for, shared with the exporter, which needs only the Vulkan headers
file(GLOB MUTALISK_EFFECTS_SOURCES Modules/effects/*.cpp)
add_library(mutalisk_effects STATIC ${MUTALISK_EFFECTS_SOURCES} Modules/vulkan/DrawState.cpp)
target_link_libraries(mutalisk_effects PUBLIC mutalisk_data Vulkan::Headers)

file(GLOB MUTALISK_VULKAN_SOURCES Modules/vulkan/*.cpp)
list(REMOVE_ITEM MUTALISK_VULKAN_SOURCES ${CMAKE_SOURCE_DIR}/Modules/vulkan/DrawState.cpp)
file(GLOB MUTALISK_PLAYER_SOURCES Modules/player/*.cpp)
file(GLOB DEBUG_OVERLAY_SOURCES Modules/debug/*.cpp)
add_executable(SuicideBarbie main.cpp TestDemo.cpp Intro.cpp Blinky.cpp ${MUTALISK_PLAYER_SOURCES} ${MUTALISK_VULKAN_SOURCES}
  ${DEBUG_OVERLAY_SOURCES})
target_link_libraries(SuicideBarbie PRIVATE mutalisk_effects SDL3::SDL3 Vulkan::Vulkan stb stb_vorbis imgui)
add_dependencies(SuicideBarbie shaders)
add_custom_command(TARGET SuicideBarbie POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_BINARY_DIR}/shaders $<TARGET_FILE_DIR:SuicideBarbie>/shaders)
# Debug builds keep a console, where the log and the Vulkan validation messages go
set_target_properties(SuicideBarbie PROPERTIES WIN32_EXECUTABLE $<NOT:$<CONFIG:Debug>>)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT SuicideBarbie)
set_target_properties(SuicideBarbie PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/BarbieData)

# the asset tools
add_subdirectory(Tools)

# The package (dist.ps1): the demo, its shaders and the data it loads share one folder, so it runs from there.
# Of BarbieData only the exported scenes, the intro images and animation and the music are needed; the music goes in as Ogg only.
install(TARGETS SuicideBarbie RUNTIME DESTINATION .)
install(DIRECTORY ${CMAKE_BINARY_DIR}/shaders/ DESTINATION shaders FILES_MATCHING PATTERN "*.spv")
install(DIRECTORY BarbieData/ DESTINATION .
  FILES_MATCHING
    REGEX "/vulkan/[^/]+$"
    REGEX "/intro/[^/]+\\.(tga|bin)$"
    REGEX "/music/[^/]+\\.ogg$"
  REGEX "/intro/logo$" EXCLUDE)

set(CPACK_PACKAGE_NAME SuicideBarbie)
set(CPACK_PACKAGE_FILE_NAME SuicideBarbie-${CMAKE_SYSTEM_NAME})
if(WIN32)
  set(CPACK_GENERATOR ZIP)
else()
  set(CPACK_GENERATOR TGZ)
endif()
include(CPack)
