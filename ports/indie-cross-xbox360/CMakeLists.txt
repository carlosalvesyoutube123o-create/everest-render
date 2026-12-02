cmake_minimum_required(VERSION 3.25)
project(indie_cross_xbox360 C)

add_executable(indie_cross_xbox360
    src/main.c
    src/icx360_input.c
    src/icx360_assets.c
    src/icx360_texture.c
    src/icx360_sprite.c
    src/icx360_atlas.c
    src/icx360_rhythm.c
    src/icx360_chart.c
    src/icx360_audio.c
    src/icx360_audio_xsdk.c
    src/icx360_ogg.c
    src/icx360_song.c
    src/icx360_session.c
)

target_include_directories(indie_cross_xbox360 PRIVATE include)
target_link_libraries(indie_cross_xbox360 PRIVATE m)
set_target_properties(indie_cross_xbox360 PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS ON
)

target_compile_options(indie_cross_xbox360 PRIVATE -Wall -Wextra -Werror)

# Compile the textured-quad shaders into Xenos shader containers.
xsdk_add_shaders(indie_cross_xbox360
    shaders/indie_cross_xbox360.vert
    shaders/indie_cross_xbox360.frag
)
xsdk_add_xex(indie_cross_xbox360)

# Keep upstream decoder warnings out of this project's -Werror policy.
set_source_files_properties(src/icx360_ogg.c PROPERTIES COMPILE_OPTIONS "-w")
