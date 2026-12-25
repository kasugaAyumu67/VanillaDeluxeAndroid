cmake_minimum_required(VERSION 3.16)
project(replumbed LANGUAGES C CXX ASM)

# The version shown in the log and, later, the launcher and the updater.
set(NSMB_VERSION "0.0.1")
# A letter for each playtest build between releases (shown in the window title), so a new one is easy to tell apart.
set(NSMB_PLAYTEST "")

if(MINGW)
    enable_language(RC)
elseif(NOT (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64"))
    message(FATAL_ERROR "Windows (MSYS2's UCRT64 gcc) or Linux, on an x86-64 processor.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

# The melonDS core is the hardware: its own frontend, JIT, GDB stub and OpenGL
# renderer are not built.
set(BUILD_QT_SDL OFF CACHE BOOL "" FORCE)
set(ENABLE_OGLRENDERER OFF CACHE BOOL "" FORCE)
set(ENABLE_JIT OFF CACHE BOOL "" FORCE)
set(ENABLE_GDBSTUB OFF CACHE BOOL "" FORCE)
set(ENABLE_LTO_RELEASE OFF CACHE BOOL "" FORCE)
set(NSMB_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
# No folder names of this computer in the program.
add_compile_options(-ffile-prefix-map=${NSMB_ROOT}=.)
add_subdirectory(pc/melonDS EXCLUDE_FROM_ALL)

# (Linux: SDL2 and zstd can be built into the program, from their sources)
set(NSMB_SDL2_SOURCE "" CACHE PATH "SDL2's source folder")
set(NSMB_ZSTD_SOURCE "" CACHE PATH "zstd's source folder")
if(NSMB_SDL2_SOURCE)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST OFF CACHE BOOL "" FORCE)
    add_subdirectory(${NSMB_SDL2_SOURCE} ${CMAKE_CURRENT_BINARY_DIR}/sdl2 EXCLUDE_FROM_ALL)
    if(NOT TARGET SDL2::SDL2)
        add_library(SDL2::SDL2 ALIAS SDL2-static)
    endif()
else()
    find_package(SDL2 REQUIRED)
endif()
find_package(ZLIB REQUIRED)
if(NSMB_ZSTD_SOURCE)                                        # (texture packs)
    file(GLOB ZSTD_FILES ${NSMB_ZSTD_SOURCE}/lib/common/*.c ${NSMB_ZSTD_SOURCE}/lib/compress/*.c ${NSMB_ZSTD_SOURCE}/lib/decompress/*.c)
    add_library(zstd-static STATIC ${ZSTD_FILES})
    target_compile_definitions(zstd-static PRIVATE ZSTD_DISABLE_ASM)
    target_include_directories(zstd-static PUBLIC ${NSMB_ZSTD_SOURCE}/lib)
    set(ZSTD_LIBRARY zstd-static)
else()
    find_library(ZSTD_LIBRARY NAMES libzstd.a zstd REQUIRED)
endif()
find_package(Threads REQUIRED)
if(WIN32)
    find_package(OpenGL REQUIRED)
endif()

# The build's commit and date, for the log.
find_package(Git QUIET)
set(NSMB_BUILD_COMMIT "unknown")
if(GIT_FOUND)
    execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
                    OUTPUT_VARIABLE NSMB_BUILD_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(NOT NSMB_BUILD_COMMIT)
        set(NSMB_BUILD_COMMIT "unknown")
    endif()
endif()
string(TIMESTAMP NSMB_BUILD_DATE "%Y-%m-%d" UTC)
configure_file(pc/runtime/build_info.h.in ${CMAKE_CURRENT_BINARY_DIR}/build_info.h @ONLY)

# Dear ImGui (MIT, pc/third_party/imgui): the launcher and the in-game menu.
add_library(imgui STATIC
    pc/third_party/imgui/imgui.cpp
    pc/third_party/imgui/imgui_draw.cpp
    pc/third_party/imgui/imgui_tables.cpp
    pc/third_party/imgui/imgui_widgets.cpp
    pc/third_party/imgui/backends/imgui_impl_sdl2.cpp
    pc/third_party/imgui/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui PUBLIC pc/third_party/imgui)
target_link_libraries(imgui PUBLIC SDL2::SDL2)

# rcheevos (MIT, pc/third_party/rcheevos): what is said to RetroAchievements' site and what it answers. QR codes (MIT).
add_library(rcheevos STATIC
    pc/third_party/rcheevos/src/api/rc_api_common.c
    pc/third_party/rcheevos/src/api/rc_api_runtime.c
    pc/third_party/rcheevos/src/api/rc_api_user.c
    pc/third_party/rcheevos/src/runtime/rc_format.c
    pc/third_party/rcheevos/src/runtime/rc_typed_value.c
    pc/third_party/rcheevos/src/util/md5.c
    pc/third_party/rcheevos/src/util/rc_compat.c
    pc/third_party/rcheevos/src/util/rc_util.c)
target_include_directories(rcheevos PUBLIC pc/third_party/rcheevos/include)
add_library(qrcodegen STATIC pc/third_party/qrcodegen/qrcodegen.c)
target_include_directories(qrcodegen PUBLIC pc/third_party/qrcodegen)

# The game itself: decomp/src and pc/game, compiled for this computer by tools/pc/build.py. It goes into the program as it is.
# (It is the same for Windows and Linux: NSMB_GAME_PROGRAM takes one that is there already, so that both have the same and their
# save states fit each other.)
set(NSMB_GAME_PROGRAM "" CACHE FILEPATH "A game.elf made by tools/pc/build.py")
if(NSMB_GAME_PROGRAM)
    set(GAME_PROGRAM ${NSMB_GAME_PROGRAM})
    add_custom_target(game-program)
else()
    set(GAME_PROGRAM ${CMAKE_CURRENT_BINARY_DIR}/game.elf)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_custom_target(game-program ALL
        COMMAND ${Python3_EXECUTABLE} ${NSMB_ROOT}/tools/pc/build.py -o ${GAME_PROGRAM}
        BYPRODUCTS ${GAME_PROGRAM} ${GAME_PROGRAM}.fits
        WORKING_DIRECTORY ${NSMB_ROOT} USES_TERMINAL)
endif()

# Runs the game without a window (for work on pc/host and pc/game).
add_executable(boot-test EXCLUDE_FROM_ALL pc/host/boot_test.cpp pc/host/game_host.cpp pc/frontend/platform.cpp)
target_include_directories(boot-test PRIVATE pc/melonDS/src pc/frontend pc/host)
target_link_libraries(boot-test PRIVATE core ZLIB::ZLIB Threads::Threads)
target_link_options(boot-test PRIVATE -static-libgcc -static-libstdc++)

# The game's program as an object file. (ccache doesn't notice when the program inside it changes, so not with that.)
add_library(game-program-object OBJECT pc/host/game_program.S)
add_dependencies(game-program-object game-program)
set_property(TARGET game-program-object PROPERTY RULE_LAUNCH_COMPILE "")
set_source_files_properties(pc/host/game_program.S PROPERTIES
    COMPILE_DEFINITIONS "NSMB_GAME_ELF=\"${GAME_PROGRAM}\";NSMB_GAME_FITS=\"${GAME_PROGRAM}.fits\""
    OBJECT_DEPENDS "${GAME_PROGRAM};${GAME_PROGRAM}.fits")

# The program's icon and Inter, for its screens.
set_source_files_properties(pc/frontend/look_files.S PROPERTIES
    COMPILE_OPTIONS "-Wa,-I${NSMB_ROOT}/pc"
    OBJECT_DEPENDS "${NSMB_ROOT}/pc/icon/icon.png")
set_source_files_properties(pc/icon/icon.rc PROPERTIES OBJECT_DEPENDS "${NSMB_ROOT}/pc/icon/icon.ico;${NSMB_ROOT}/pc/icon/program.manifest")
if(WIN32)
    set(PROGRAM_ICON pc/icon/icon.rc)
endif()

# The whole program.
add_executable(replumbed
    pc/frontend/main.cpp
    pc/frontend/platform.cpp
    pc/frontend/ui.cpp
    pc/frontend/look.cpp
    pc/frontend/look_files.S
    ${PROGRAM_ICON}
    pc/frontend/hotkeys.cpp
    pc/frontend/controls.cpp
    pc/frontend/hd.cpp
    pc/frontend/update.cpp
    pc/frontend/discord.cpp
    pc/frontend/character.cpp
    pc/frontend/savestate.cpp
    pc/frontend/rewind.cpp
    pc/net/frames.cpp
    pc/net/lan.cpp
    pc/net/link.cpp
    pc/net/online.cpp
    pc/net/netrelay.cpp
    pc/achievements/achievements.cpp
    pc/achievements/retro.cpp
    pc/achievements/phone.cpp
    pc/achievements/http.cpp
    pc/host/game_host.cpp
    pc/runtime/crash.cpp
    pc/runtime/in_memory.cpp
    pc/runtime/log.c
    pc/screen/widescreen.cpp
    pc/screen/state.cpp
    pc/screen/title.cpp
    pc/screen/files.cpp
    pc/screen/minigames.cpp
    pc/screen/level.cpp
    pc/screen/bottom.cpp
    pc/screen/hud.cpp
    pc/render/capture.cpp
    pc/render/gl_renderer.cpp
    pc/render/gl3d.cpp
    pc/render/scene3d.cpp
    pc/render/overlay.cpp
    pc/render/hdtex.cpp
    pc/render/models.cpp
    pc/render/scenery.cpp
    pc/melonDS/src/OpenGLSupport.cpp
    pc/melonDS/src/frontend/glad/glad.c)
target_include_directories(replumbed PRIVATE pc/melonDS/src pc/frontend pc/net pc/achievements pc/host pc/runtime pc/render pc/screen pc/icon
                           ${NSMB_ROOT}/decomp/include ${CMAKE_CURRENT_BINARY_DIR})
# melonDS's GL code includes its GL loader through this (PlatformOGL.h).
target_compile_definitions(replumbed PRIVATE "MELONDS_GL_HEADER=\"frontend/glad/glad.h\"")
if(TARGET SDL2::SDL2main)
    target_link_libraries(replumbed PRIVATE SDL2::SDL2main)
endif()
if(WIN32)       # (shell32: opening the user folder; winhttp, ws2_32, iphlpapi: RetroAchievements)
    set(SYSTEM_LIBRARIES OpenGL::GL shell32 winhttp ws2_32 iphlpapi)
    set(NET_SYSTEM_LIBRARIES ws2_32 iphlpapi bcrypt crypt32)
else()
    set(SYSTEM_LIBRARIES ${CMAKE_DL_LIBS})
endif()
target_link_libraries(replumbed PRIVATE game-program-object core imgui rcheevos qrcodegen SDL2::SDL2 ZLIB::ZLIB ${ZSTD_LIBRARY} Threads::Threads ${SYSTEM_LIBRARIES})
# Online play: WebRTC's libraries (tools/pc/build_netdeps.sh). Without them only the local network is there.
set(NSMB_NETDEPS "${NSMB_ROOT}/build/netdeps-win" CACHE PATH "What tools/pc/build_netdeps.sh has built")
if(EXISTS "${NSMB_NETDEPS}/lib/libdatachannel.a")
    set_source_files_properties(pc/net/netrelay.cpp PROPERTIES COMPILE_DEFINITIONS "NET_WEBRTC;RTC_STATIC" INCLUDE_DIRECTORIES "${NSMB_NETDEPS}/include")
    set(NET_LIBRARIES)
    foreach(name datachannel juice usrsctp mbedtls mbedx509 mbedcrypto)
        list(APPEND NET_LIBRARIES "${NSMB_NETDEPS}/lib/lib${name}.a")
    endforeach()
    target_link_libraries(replumbed PRIVATE ${NET_LIBRARIES} ${NET_SYSTEM_LIBRARIES})
    message(STATUS "online play: yes")
else()
    message(STATUS "online play: no (tools/pc/build_netdeps.sh has not been run)")
endif()
# A window program: no console opens with it (the log is user/logs; from a console, main() sends what it prints there).
set_target_properties(replumbed PROPERTIES WIN32_EXECUTABLE TRUE)
target_link_options(replumbed PRIVATE -static-libgcc -static-libstdc++)
