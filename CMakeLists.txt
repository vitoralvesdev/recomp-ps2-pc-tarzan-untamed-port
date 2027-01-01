cmake_minimum_required(VERSION 3.21)
project(TarzanUntamedPort LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Somente o launcher: compila de um clone limpo, sem disco nem codigo gerado.
option(TARZAN_BUILD_LAUNCHER_ONLY "Build only the Windows launcher" OFF)
add_subdirectory(src/launcher)
if(TARZAN_BUILD_LAUNCHER_ONLY)
 return()
endif()

set(PS2X_BUILD_RECOMP OFF CACHE BOOL "" FORCE)
set(PS2X_BUILD_ANALYZER OFF CACHE BOOL "" FORCE)
set(PS2X_BUILD_RUNTIME ON CACHE BOOL "" FORCE)
set(PS2X_BUILD_TEST OFF CACHE BOOL "" FORCE)
set(PS2X_BUILD_STUDIO OFF CACHE BOOL "" FORCE)
set(PS2X_ENABLE_DEBUG_UI OFF CACHE BOOL "" FORCE)
set(PS2X_ENABLE_AGRESSIVE_LOGS OFF CACHE BOOL "" FORCE)
set(PS2X_RUNNER_UNITY_BUILD_BATCH_SIZE 64 CACHE STRING "" FORCE)

set(TARZAN_PS2RECOMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tools/PS2Recomp" CACHE PATH "PS2Recomp source checkout")
set(TARZAN_GENERATED_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/generated-ghidra")
if(NOT EXISTS "${TARZAN_GENERATED_DIR}/ps2_recompiled_functions.h")
 message(FATAL_ERROR "Missing recompiled game code. Run scripts/Recompilar.ps1 with your own disc first.")
endif()

add_subdirectory("${TARZAN_PS2RECOMP_DIR}" upstream)

# The host entry point and the generated game code replace the placeholders of the upstream runner.
get_target_property(runner_sources ps2EntryRunner SOURCES)
list(FILTER runner_sources EXCLUDE REGEX "register_functions[.]cpp$|/src/main[.]cpp$")
set_property(TARGET ps2EntryRunner PROPERTY SOURCES "${runner_sources}")
file(GLOB guest_sources CONFIGURE_DEPENDS "${TARZAN_GENERATED_DIR}/*.cpp")
target_sources(ps2EntryRunner PRIVATE src/host/main.cpp src/host/port_setup.cpp src/host/perf_log.cpp src/platform/windows/renderer.cpp
 ${guest_sources})
target_include_directories(ps2EntryRunner BEFORE PRIVATE "${TARZAN_GENERATED_DIR}")
set_target_properties(ps2EntryRunner PROPERTIES OUTPUT_NAME TarzanUntamedRuntime
 RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/runtime"
 RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/runtime")
# Renderizador de GPU (OpenGL 4.6) do port do Skate.
set(gpu_dir "${CMAKE_CURRENT_SOURCE_DIR}/native/original/graphics/gpu")
add_library(TarzanNativeGpu STATIC
 "${gpu_dir}/gs_hw_backend.cpp"
 "${gpu_dir}/gs_gl.cpp"
 "${gpu_dir}/gs_texture_store.cpp"
 "${gpu_dir}/gs_swizzle.cpp"
 "${gpu_dir}/native_gpu_worker.cpp")
target_link_libraries(TarzanNativeGpu PRIVATE ps2_runtime opengl32)
target_compile_definitions(TarzanNativeGpu PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_include_directories(ps2EntryRunner PRIVATE "${gpu_dir}" src/host)
target_link_libraries(ps2EntryRunner PRIVATE TarzanNativeGpu)

if(MSVC)
 target_compile_options(ps2EntryRunner PRIVATE /bigobj)
 target_link_options(ps2EntryRunner PRIVATE /STACK:8388608)
endif()
