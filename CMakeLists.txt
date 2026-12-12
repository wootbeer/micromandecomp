cmake_minimum_required(VERSION 3.16)
project(MicroMan C CXX)

# MicroMan -- the decompiled game, built for today's systems.
#
#   cmake -S . -B build
#   cmake --build build --config Release
#
# SDL2 is used from the system if CMake can find it (vcpkg, a distro package, or -DSDL2_DIR=...).
# Otherwise it is downloaded and built statically, so a plain Windows + Visual Studio setup needs
# nothing extra. The game files are NOT part of the build: players use their own copy of MicroMan
# (put it in a gamefiles folder next to the program, or give its folder on the command line).

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(MICROMAN_FETCH_SDL2 "Download and build SDL2 if it isn't found" ON)
# For a program to hand out: SDL2 built in, whatever the system has (the CI builds do this), so it
# needs nothing installed. The Linux build then only needs the C library; SDL loads X11, Wayland,
# PulseAudio, PipeWire and ALSA itself if they are there.
option(MICROMAN_BUNDLE_SDL2 "Always build SDL2 into the program" OFF)
option(MICROMAN_TESTS "Build the tests (ctest)" OFF)

# Visual Studio: the C run-time linked in, so no Visual C++ Redistributable is needed
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Android: 16 KB memory pages (Android 15 devices can use them; Google Play asks for it)
if(ANDROID)
	set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,-z,max-page-size=16384")
endif()

if(NOT MICROMAN_BUNDLE_SDL2)
	find_package(SDL2 CONFIG QUIET)
endif()
if(NOT SDL2_FOUND AND (MICROMAN_FETCH_SDL2 OR MICROMAN_BUNDLE_SDL2))
	message(STATUS "SDL2 not found, fetching release-2.32.10")
	include(FetchContent)
	if(ANDROID)
		# SDL's Java part loads libSDL2.so and libmain.so
		set(SDL_SHARED ON CACHE BOOL "" FORCE)
		set(SDL_STATIC OFF CACHE BOOL "" FORCE)
	else()
		set(SDL_SHARED OFF CACHE BOOL "" FORCE)
		set(SDL_STATIC ON CACHE BOOL "" FORCE)
	endif()
	set(SDL_TEST OFF CACHE BOOL "" FORCE)
	FetchContent_Declare(SDL2
		GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
		GIT_TAG release-2.32.10
		GIT_SHALLOW TRUE)
	FetchContent_MakeAvailable(SDL2)
endif()

# The WAP engine (segment 1 of MICRO1.EXE and the end of segment 2)
set(WAP_SOURCES
	src/wap/A_pages.c
	src/wap/B_drawpat.c
	src/wap/C_sprites.c
	src/wap/D_drawsprite.c
	src/wap/E_rooms.c
	src/wap/F_tiles.c
	src/wap/sprite_io.c)

# The game (segment 2)
set(GAME_SOURCES
	src/game/G_enemies.c
	src/game/H_wndproc.c
	src/game/I_player.c
	src/game/crt.c
	src/game/data.c
	src/game/state_vars.c)

# Windows 3.1 on SDL2: memory, files, resources, windows, messages, GDI, sound, MIDI
set(SYS_SOURCES
	src/sys/w16_kernel.c
	src/sys/w16_user.c
	src/sys/w16_sound.c
	src/sys/hostfs.c
	src/sys/input.c
	src/sys/state.c
	src/sys/ui.c
	src/sys/platform.c)

# the music: an OPL3 FM chip (ymfm), a MIDI player for it (ymfmidi) and the DMXOPL instrument bank,
# all built in (C++; see licenses/)
add_library(oplmusic STATIC
	src/sys/opl_music.cpp
	src/sys/vendor/ymfm/ymfm_opl.cpp
	src/sys/vendor/ymfm/ymfm_adpcm.cpp
	src/sys/vendor/ymfm/ymfm_pcm.cpp
	src/sys/vendor/ymfmidi/patches.cpp
	src/sys/vendor/ymfmidi/patchnames.cpp
	src/sys/vendor/ymfmidi/player.cpp
	src/sys/vendor/ymfmidi/sequence.cpp
	src/sys/vendor/ymfmidi/sequence_hmi.cpp
	src/sys/vendor/ymfmidi/sequence_hmp.cpp
	src/sys/vendor/ymfmidi/sequence_mid.cpp
	src/sys/vendor/ymfmidi/sequence_mus.cpp
	src/sys/vendor/ymfmidi/sequence_xmi.cpp)
target_include_directories(oplmusic PRIVATE src/sys/vendor/ymfm)
if(MSVC)
	target_compile_options(oplmusic PRIVATE /W1)
	target_compile_definitions(oplmusic PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
	target_compile_options(oplmusic PRIVATE -w)
endif()

if(ANDROID)
	# the game is libmain.so, started by SDL's activity (android/)
	add_library(microman SHARED ${WAP_SOURCES} ${GAME_SOURCES} ${SYS_SOURCES})
	set_target_properties(microman PROPERTIES OUTPUT_NAME main)
else()
	add_executable(microman WIN32 ${WAP_SOURCES} ${GAME_SOURCES} ${SYS_SOURCES})
endif()
target_include_directories(microman PRIVATE src/sys src/wap src/game)
# the port's version, from VERSION (as the Android app's and the release's)
file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/VERSION PORT_VERSION LIMIT_COUNT 1)
target_compile_definitions(microman PRIVATE PORT_VERSION="${PORT_VERSION}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS VERSION)
target_link_libraries(microman PRIVATE oplmusic)

if(MSVC)
	target_compile_options(microman PRIVATE /W3 /wd4244 /wd4245 /wd4305 /wd4996 /wd4267 /wd4201)
	target_compile_definitions(microman PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
	# signed chars and wrapping ints, as on the original compiler
	target_compile_options(microman PRIVATE -fsigned-char -fwrapv -fno-strict-aliasing
		-Wall -Wno-unused-function -Wno-parentheses -Wno-format-truncation)
	if(NOT WIN32)
		target_link_libraries(microman PRIVATE m)
	endif()
endif()

if(MINGW)
	# no MinGW runtime DLLs needed next to the exe
	target_link_options(microman PRIVATE -static-libgcc -static-libstdc++ -static)
elseif(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
	# only needs the system C library, so it runs on other distros and the Steam Deck
	target_link_options(microman PRIVATE -static-libgcc -static-libstdc++)
endif()

if(TARGET SDL2::SDL2main)
	target_link_libraries(microman PRIVATE SDL2::SDL2main)
endif()
if(TARGET SDL2::SDL2-static AND NOT TARGET SDL2::SDL2)
	target_link_libraries(microman PRIVATE SDL2::SDL2-static)
else()
	target_link_libraries(microman PRIVATE SDL2::SDL2)
	if(WIN32)
		add_custom_command(TARGET microman POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different
				$<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:microman>)
	endif()
endif()

if(MICROMAN_TESTS)
	enable_testing()
	add_executable(hostfs_test tests/hostfs_test.c src/sys/hostfs.c)
	target_include_directories(hostfs_test PRIVATE src/sys)
	if(TARGET SDL2::SDL2main)
		target_link_libraries(hostfs_test PRIVATE SDL2::SDL2main)
	endif()
	if(TARGET SDL2::SDL2-static AND NOT TARGET SDL2::SDL2)
		target_link_libraries(hostfs_test PRIVATE SDL2::SDL2-static)
	else()
		target_link_libraries(hostfs_test PRIVATE SDL2::SDL2)
		if(WIN32)
			add_custom_command(TARGET hostfs_test POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
					$<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:hostfs_test>)
		endif()
	endif()
	add_test(NAME hostfs COMMAND hostfs_test)
endif()
