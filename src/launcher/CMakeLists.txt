if(NOT WIN32)
    return()
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
enable_language(RC)

add_executable(TarzanUntamedLauncher WIN32
    main.cpp app.cpp ui.cpp launcher.rc
    retroachievements.cpp retroachievements_dialog.cpp common.cpp config.cpp install.cpp iso.cpp json.cpp layout.cpp log.cpp package.cpp process.cpp update.cpp validate.cpp)
target_compile_features(TarzanUntamedLauncher PRIVATE cxx_std_20)
target_compile_definitions(TarzanUntamedLauncher PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
if(MSVC)
    target_compile_options(TarzanUntamedLauncher PRIVATE /utf-8)
    # O .rc ja embute o launcher.manifest.
    target_link_options(TarzanUntamedLauncher PRIVATE /MANIFEST:NO)
endif()
target_link_libraries(TarzanUntamedLauncher PRIVATE
    bcrypt winhttp shlwapi comctl32 comdlg32 gdiplus ole32 shell32 user32 gdi32 uxtheme advapi32)
set_target_properties(TarzanUntamedLauncher PROPERTIES OUTPUT_NAME "Tarzan Untamed"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}")
