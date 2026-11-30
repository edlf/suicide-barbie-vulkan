# The asset tools, all written to bin/tools in the build, where BarbieData/exportTools.bat finds them.
# ImportScene and ConvertFbx need the Autodesk FBX SDK 2020.3, installed separately; without it they are skipped.

set(TOOLS_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/tools)

function(make_tool target)
  # C++17 for std::filesystem; the shared code still uses std::auto_ptr, which MSVC hides from C++17 unless asked
  set_target_properties(${target} PROPERTIES CXX_STANDARD 17 RUNTIME_OUTPUT_DIRECTORY ${TOOLS_OUTPUT_DIRECTORY}
    RUNTIME_OUTPUT_DIRECTORY_DEBUG ${TOOLS_OUTPUT_DIRECTORY} RUNTIME_OUTPUT_DIRECTORY_RELEASE ${TOOLS_OUTPUT_DIRECTORY})
  if(MSVC)
    target_compile_definitions(${target} PRIVATE _HAS_AUTO_PTR_ETC=1)
  else()
    target_compile_options(${target} PRIVATE -Wno-deprecated-declarations)
  endif()
endfunction()

add_executable(CompressIntroAnim CompressIntroAnim/CompressIntroAnim.cpp)
make_tool(CompressIntroAnim)

add_executable(ConvertPspMesh ConvertPspMesh/ConvertPspMesh.cpp)
target_link_libraries(ConvertPspMesh PRIVATE mutalisk_data)
make_tool(ConvertPspMesh)

# the FBX SDK

if(DEFINED ENV{FBX_SDK_DIR})
  set(FBX_SDK_DIR $ENV{FBX_SDK_DIR})
elseif(WIN32)
  set(FBX_SDK_DIR "$ENV{ProgramW6432}/Autodesk/FBX/FBX SDK/2020.3.11")
else()
  set(FBX_SDK_DIR /usr/local/fbxsdk)
endif()

if(NOT EXISTS ${FBX_SDK_DIR}/include/fbxsdk.h)
  message(WARNING "The Autodesk FBX SDK 2020.3 was not found in '${FBX_SDK_DIR}', ImportScene and ConvertFbx are not built. "
    "Install it, or set FBX_SDK_DIR to its folder. Only exporting the assets needs it.")
  return()
endif()

# used as a shared library, so its own zlib does not clash with the one of the demo
add_library(fbxsdk SHARED IMPORTED)
target_include_directories(fbxsdk INTERFACE ${FBX_SDK_DIR}/include)
target_compile_definitions(fbxsdk INTERFACE FBXSDK_SHARED)
if(WIN32)
  foreach(config debug release)
    string(TOUPPER ${config} CONFIG)
    set_target_properties(fbxsdk PROPERTIES
      IMPORTED_IMPLIB_${CONFIG} ${FBX_SDK_DIR}/lib/x64/${config}/libfbxsdk.lib
      IMPORTED_LOCATION_${CONFIG} ${FBX_SDK_DIR}/lib/x64/${config}/libfbxsdk.dll)
  endforeach()
else()
  set_target_properties(fbxsdk PROPERTIES IMPORTED_LOCATION ${FBX_SDK_DIR}/lib/release/libfbxsdk.so)
  target_link_libraries(fbxsdk INTERFACE dl pthread xml2)
endif()
set_target_properties(fbxsdk PROPERTIES MAP_IMPORTED_CONFIG_RELWITHDEBINFO RELEASE MAP_IMPORTED_CONFIG_MINSIZEREL RELEASE)

function(link_fbx_sdk target)
  target_link_libraries(${target} PRIVATE fbxsdk)
  if(WIN32)
    add_custom_command(TARGET ${target} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:fbxsdk> ${TOOLS_OUTPUT_DIRECTORY})
  endif()
endfunction()

file(GLOB IMPORT_SCENE_SOURCES ImportScene/*.cpp)
add_executable(ImportScene ${IMPORT_SCENE_SOURCES})
target_link_libraries(ImportScene PRIVATE mutalisk_effects stb)
link_fbx_sdk(ImportScene)
make_tool(ImportScene)

add_executable(ConvertFbx ConvertFbx/main.cpp)
link_fbx_sdk(ConvertFbx)
make_tool(ConvertFbx)
