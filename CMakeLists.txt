cmake_minimum_required(VERSION 3.13)

project(
    "Wolfenstein 3D Classic Redux"
    VERSION 1.3.0
    LANGUAGES C CXX
)

# The part of the Steam Deck installer that finds, copies and backs up the games, see installer/build-helper.sh
option(DECK_HELPER "Build the helper of the Steam Deck installer instead of the game" OFF)

if(NOT WIN32 AND NOT DECK_HELPER)
    message(WARNING "This port is made for Windows, use Intenseflow on other systems.")
endif()

set(PROJECT_LOWERNAME "wolfenstein-3d-classic-redux")

# --- Options ---------------------------------------------------------------

# Name of the executable.
set(BINARY wolf3dport CACHE STRING "Name of the executable")

option(WARNINGS_AS_ERRORS "Treat all compiler warnings as errors" OFF)

# Default to -O2 -g unless a build type or configuration is given.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    add_compile_options(-O2 -g)
endif()

# --- Sources ---------------------------------------------------------------

set(SRCS
    datadir.cpp
    dosimport.cpp
    id_ca.cpp
    id_in.cpp
    id_pm.cpp
    id_sd.cpp
    id_us_1.cpp
    id_vh.cpp
    id_vl.cpp
    layouts_gen.cpp
    opl3/opl3.c
    padglyph.cpp
    automap.cpp
    burger.cpp
    burgerhud.cpp
    macfile.cpp
    macmusic.cpp
    snesfile.cpp
    touch.cpp
    unpack.cpp
    pc98.cpp
    proto92.cpp
    sodbeta.cpp
    rott0993.cpp
    datacheck.cpp
    exesignon.cpp
    finder.cpp
    backup.cpp
    mission.cpp
    padkeys.cpp
    port.cpp
    smooth.cpp
    signon.cpp
    states.cpp
    triad.cpp
    triad_draw.cpp
    triad_menu.cpp
    wl_act1.cpp
    wl_act2.cpp
    wl_agent.cpp
    wl_debug.cpp
    wl_draw.cpp
    wl_game.cpp
    wl_inter.cpp
    wl_main.cpp
    wl_menu.cpp
    wl_play.cpp
    wl_state.cpp
    wl_text.cpp
)

list(TRANSFORM SRCS PREPEND src/)

# --- Target ----------------------------------------------------------------

add_executable(intenseflow ${SRCS})

set_target_properties(intenseflow PROPERTIES
    OUTPUT_NAME ${BINARY}
    C_STANDARD 99
    C_EXTENSIONS ON
)

target_include_directories(intenseflow PRIVATE src src/opl3)

# Names and features for the preprocessor.
target_compile_definitions(intenseflow PRIVATE
    PROJECT_NAME="${PROJECT_NAME}"
    PROJECT_VERSION="${PROJECT_VERSION}"
    PROJECT_STRING="${PROJECT_NAME} ${PROJECT_VERSION}"
    PROJECT_LOWERNAME="${PROJECT_LOWERNAME}"
)

if(DECK_HELPER)
    target_sources(intenseflow PRIVATE src/steamlib.cpp)
    target_compile_definitions(intenseflow PRIVATE DECKHELPER)
    target_link_options(intenseflow PRIVATE -static -s)
endif()

# --- Compiler and linker settings ------------------------------------------

if(MSVC)
    # silence warnings about POSIX functions
    target_compile_options(intenseflow PUBLIC -D_CRT_SECURE_NO_WARNINGS -D_CRT_NONSTDC_NO_WARNINGS)
    # silence unsigned/signed and integer truncation warnings
    target_compile_options(intenseflow PRIVATE /wd4267 /wd4244)
else()
    target_compile_options(intenseflow PRIVATE
        -ffile-prefix-map=${CMAKE_SOURCE_DIR}/=
        -Wall
        -Wpointer-arith
        -Wreturn-type
        -Wwrite-strings
        -Wcast-align
        $<$<COMPILE_LANGUAGE:C>:-Werror-implicit-function-declaration>
        $<$<COMPILE_LANGUAGE:C>:-Wimplicit-int>
        $<$<COMPILE_LANGUAGE:C>:-Wsequence-point>
    )
endif()

if(WARNINGS_AS_ERRORS)
    if(MSVC)
        target_compile_options(intenseflow PRIVATE /WX)
    else()
        target_compile_options(intenseflow PRIVATE -Werror)
    endif()
endif()

if(WIN32)
    target_sources(intenseflow PRIVATE dist/wolf3dport.rc)

    if(MSVC)
        target_link_options(intenseflow PRIVATE
            "/MANIFEST:NO"
            "$<IF:$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>,/SUBSYSTEM:CONSOLE,/SUBSYSTEM:WINDOWS>"
        )
    else()
        target_link_options(intenseflow PRIVATE
            "$<IF:$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>,-mconsole,-mwindows>"
        )
    endif()
endif()

if(MINGW)
    target_link_options(intenseflow PRIVATE -static)
endif()

# --- Dependencies ----------------------------------------------------------

# Uses an installed SDL 3.4 or newer, otherwise downloads and links it statically.
find_package(SDL3 3.4 QUIET CONFIG)
if(NOT SDL3_FOUND)
    include(FetchContent)
    set(SDL_SHARED OFF)
    set(SDL_STATIC ON)
    FetchContent_Declare(SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-3.4.22
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(SDL3)
endif()

target_link_libraries(intenseflow PRIVATE
    $<IF:$<TARGET_EXISTS:SDL3::SDL3>,SDL3::SDL3,SDL3::SDL3-static>
)
