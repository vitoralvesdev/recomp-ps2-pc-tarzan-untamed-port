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
# VU1: o nucleo do recompilador do Skate (tools/vu-aot) no lugar do interpretador do upstream. Os microprogramas
# gerados em src/generated-vu rodam como C++; os que faltam continuam interpretados.
get_target_property(runtime_sources ps2_runtime SOURCES)
# Controles: src/host/pc_pad.cpp substitui o backend de pad do upstream.
list(FILTER runtime_sources EXCLUDE REGEX "(^|/)ps2_(vu1_core|vu1_upper|vu1_lower|pad)[.]cpp$")
set_property(TARGET ps2_runtime PROPERTY SOURCES "${runtime_sources}")
set(vu_dir "${CMAKE_CURRENT_SOURCE_DIR}/tools/vu-aot")
file(GLOB vu_generated CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/generated-vu/*.cpp")
target_sources(ps2_runtime PRIVATE "${vu_dir}/ps2_vu1_core.cpp" ${vu_generated})
target_include_directories(ps2_runtime PRIVATE "${vu_dir}")
target_sources(ps2_runtime PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/host/pc_pad.cpp")
set_source_files_properties(src/host/pc_pad.cpp TARGET_DIRECTORY ps2_runtime
 PROPERTIES SKIP_PRECOMPILE_HEADERS ON SKIP_UNITY_BUILD_INCLUSION ON)
if(vu_generated)
 target_compile_definitions(ps2EntryRunner PRIVATE TARZAN_VU_GENERATED)
 if(MSVC)
  set_source_files_properties(${vu_generated} TARGET_DIRECTORY ps2_runtime
   PROPERTIES COMPILE_OPTIONS "$<$<CONFIG:Release>:/Ob3>")
 endif()
endif()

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

# RetroAchievements (rcheevos v12.5.0, MIT, em vendor/rcheevos), como no port do Skate. Fora do PCH e do unity
# build: incluem <windows.h> e nao podem mudar os lotes do codigo do jogo.
set(rc_dir "${CMAKE_CURRENT_SOURCE_DIR}/vendor/rcheevos")
file(GLOB rc_sources "${rc_dir}/src/*.c" "${rc_dir}/src/rapi/*.c" "${rc_dir}/src/rcheevos/*.c" "${rc_dir}/src/rhash/*.c")
list(FILTER rc_sources EXCLUDE REGEX "/(rc_libretro|rc_client_raintegration)[.]c$")
add_library(TarzanRcheevos STATIC ${rc_sources})
target_include_directories(TarzanRcheevos PUBLIC "${rc_dir}/include" PRIVATE "${rc_dir}/src")
target_compile_definitions(TarzanRcheevos PRIVATE _CRT_SECURE_NO_WARNINGS)
set(cheevos_sources src/platform/windows/retroachievements.cpp src/host/retroachievements_overlay.cpp)
# Traducao: so biblioteca padrao, fora do PCH e do unity build.
target_sources(ps2EntryRunner PRIVATE src/host/language.cpp)
set_source_files_properties(src/host/language.cpp TARGET_DIRECTORY ps2EntryRunner PROPERTIES SKIP_PRECOMPILE_HEADERS ON SKIP_UNITY_BUILD_INCLUSION ON)
target_sources(ps2EntryRunner PRIVATE ${cheevos_sources})
set_source_files_properties(${cheevos_sources} TARGET_DIRECTORY ps2EntryRunner PROPERTIES SKIP_PRECOMPILE_HEADERS ON SKIP_UNITY_BUILD_INCLUSION ON)
target_link_libraries(ps2EntryRunner PRIVATE TarzanRcheevos winhttp bcrypt)

if(MSVC)
 # Otimizacao entre arquivos no runtime e no renderizador, como no port do Skate. O codigo EE recompilado fica de
 # fora para o link nao crescer demais.
 set_target_properties(ps2_runtime TarzanNativeGpu PROPERTIES INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
 # Incremental: o link so refaz a geracao de codigo das funcoes que mudaram.
 target_link_options(ps2EntryRunner PRIVATE "$<$<CONFIG:Release>:/LTCG:incremental>")
 target_compile_options(ps2EntryRunner PRIVATE /bigobj)
 target_link_options(ps2EntryRunner PRIVATE /STACK:8388608)
endif()
