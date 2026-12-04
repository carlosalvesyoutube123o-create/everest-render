cmake_minimum_required(VERSION 3.25)
project(indie_cross_xbox360 C)

set(ICX360_CHARACTER_LIBRARY "shared" CACHE STRING "Logical asset library for the character atlas")
set(ICX360_CHARACTER_XML "images/characters/BoyFriend_DA.xml" CACHE STRING "Sparrow XML path relative to character library")
set(ICX360_CHARACTER_TEXTURE "images/characters/BoyFriend_DA.icxrgba" CACHE STRING "Converted ICXR texture path relative to character library")
set(ICX360_CHARACTER_ANIMATION "BF idle dance instance " CACHE STRING "Initial character animation prefix")
set(ICX360_PLAYER_BFWINTER_XML "images/characters/BoyFriend_Assets_CHRISTMAS_VARIANT.xml" CACHE STRING "Winter Boyfriend Sparrow XML")
set(ICX360_PLAYER_BFWINTER_TEXTURE "images/characters/BoyFriend_Assets_CHRISTMAS_VARIANT.icxrgba" CACHE STRING "Winter Boyfriend ICXR texture")
set(ICX360_PLAYER_BFSANS_XML "images/characters/BoyFriend_SansWT.xml" CACHE STRING "Sans-week Boyfriend Sparrow XML")
set(ICX360_PLAYER_BFSANS_TEXTURE "images/characters/BoyFriend_SansWT.icxrgba" CACHE STRING "Sans-week Boyfriend ICXR texture")
set(ICX360_PLAYER_BFNIGHTMARE_XML "images/characters/BoyFriend_NM.xml" CACHE STRING "Nightmare Boyfriend Sparrow XML")
set(ICX360_PLAYER_BFNIGHTMARE_TEXTURE "images/characters/BoyFriend_NM.icxrgba" CACHE STRING "Nightmare Boyfriend ICXR texture")
set(ICX360_CHARACTER_LEFT_ANIMATION "BF NOTE LEFT instance " CACHE STRING "character left lane animation prefix")
set(ICX360_CHARACTER_DOWN_ANIMATION "BF NOTE DOWN instance " CACHE STRING "character down lane animation prefix")
set(ICX360_CHARACTER_UP_ANIMATION "BF NOTE UP instance " CACHE STRING "character up lane animation prefix")
set(ICX360_CHARACTER_RIGHT_ANIMATION "BF NOTE RIGHT instance " CACHE STRING "character right lane animation prefix")
set(ICX360_CHARACTER_ALT_LEFT_ANIMATION "singLEFT-alt" CACHE STRING "character_alt left lane animation prefix")
set(ICX360_CHARACTER_ALT_DOWN_ANIMATION "singDOWN-alt" CACHE STRING "character_alt down lane animation prefix")
set(ICX360_CHARACTER_ALT_UP_ANIMATION "singUP-alt" CACHE STRING "character_alt up lane animation prefix")
set(ICX360_CHARACTER_ALT_RIGHT_ANIMATION "singRIGHT-alt" CACHE STRING "character_alt right lane animation prefix")
set(ICX360_OPPONENT_LEFT_ANIMATION "singLEFT" CACHE STRING "opponent left lane animation prefix")
set(ICX360_OPPONENT_DOWN_ANIMATION "singDOWN" CACHE STRING "opponent down lane animation prefix")
set(ICX360_OPPONENT_UP_ANIMATION "singUP" CACHE STRING "opponent up lane animation prefix")
set(ICX360_OPPONENT_RIGHT_ANIMATION "singRIGHT" CACHE STRING "opponent right lane animation prefix")
set(ICX360_PLAYER3_LEFT_ANIMATION "singLEFT" CACHE STRING "player3 left lane animation prefix")
set(ICX360_PLAYER3_DOWN_ANIMATION "singDOWN" CACHE STRING "player3 down lane animation prefix")
set(ICX360_PLAYER3_UP_ANIMATION "singUP" CACHE STRING "player3 up lane animation prefix")
set(ICX360_PLAYER3_RIGHT_ANIMATION "singRIGHT" CACHE STRING "player3 right lane animation prefix")
set(ICX360_OPPONENT_XML "" CACHE STRING "Opponent Sparrow XML path relative to character library")
set(ICX360_OPPONENT_TEXTURE "" CACHE STRING "Opponent converted ICXR texture path")
set(ICX360_OPPONENT_ANIMATION "idle" CACHE STRING "Opponent idle animation prefix")
set(ICX360_PLAYER3_XML "" CACHE STRING "Third-character Sparrow XML path")
set(ICX360_PLAYER3_TEXTURE "" CACHE STRING "Third-character converted ICXR texture path")
set(ICX360_PLAYER3_ANIMATION "idle" CACHE STRING "Third-character idle animation prefix")
set(ICX360_CHART_LIBRARY "preload" CACHE STRING "Logical asset library for the chart")
set(ICX360_CHART_PATH "" CACHE STRING "Chart JSON path relative to its library assets")
set(ICX360_AUDIO_LIBRARY "songs" CACHE STRING "Logical asset library for song audio")
set(ICX360_INST_PATH "" CACHE STRING "Instrumental OGG path relative to its library assets")
set(ICX360_VOICES_PATH "" CACHE STRING "Optional vocals OGG path relative to its library assets")
set(ICX360_CATALOG_LIBRARY "preload" CACHE STRING "Logical library for song catalog manifest")
set(ICX360_CATALOG_PATH "data/icx360_catalog.txt" CACHE STRING "Song catalog manifest path relative to its library assets")

add_executable(indie_cross_xbox360
    src/main.c
    src/icx360_input.c
    src/icx360_assets.c
    src/icx360_texture.c
    src/icx360_sprite.c
    src/icx360_hud.c
    src/icx360_catalog.c
    src/icx360_character.c
    src/icx360_atlas.c
    src/icx360_rhythm.c
    src/icx360_chart.c
    src/icx360_timeline.c
    src/icx360_camera.c
    src/icx360_battle.c
    src/icx360_dodge.c
    src/icx360_save.c
    src/icx360_script.c
    src/icx360_scripts_data.c
    src/icx360_audio.c
    src/icx360_audio_xsdk.c
    src/icx360_ogg.c
    src/icx360_song.c
    src/icx360_session.c
)

target_include_directories(indie_cross_xbox360 PRIVATE include)
target_compile_definitions(indie_cross_xbox360 PRIVATE
    ICX360_CHARACTER_LIBRARY="${ICX360_CHARACTER_LIBRARY}"
    ICX360_CHARACTER_XML="${ICX360_CHARACTER_XML}"
    ICX360_CHARACTER_TEXTURE="${ICX360_CHARACTER_TEXTURE}"
    ICX360_CHARACTER_ANIMATION="${ICX360_CHARACTER_ANIMATION}"
    ICX360_PLAYER_BFWINTER_XML="${ICX360_PLAYER_BFWINTER_XML}"
    ICX360_PLAYER_BFWINTER_TEXTURE="${ICX360_PLAYER_BFWINTER_TEXTURE}"
    ICX360_PLAYER_BFSANS_XML="${ICX360_PLAYER_BFSANS_XML}"
    ICX360_PLAYER_BFSANS_TEXTURE="${ICX360_PLAYER_BFSANS_TEXTURE}"
    ICX360_PLAYER_BFNIGHTMARE_XML="${ICX360_PLAYER_BFNIGHTMARE_XML}"
    ICX360_PLAYER_BFNIGHTMARE_TEXTURE="${ICX360_PLAYER_BFNIGHTMARE_TEXTURE}"
    ICX360_CHARACTER_LEFT_ANIMATION="${ICX360_CHARACTER_LEFT_ANIMATION}"
    ICX360_CHARACTER_DOWN_ANIMATION="${ICX360_CHARACTER_DOWN_ANIMATION}"
    ICX360_CHARACTER_UP_ANIMATION="${ICX360_CHARACTER_UP_ANIMATION}"
    ICX360_CHARACTER_RIGHT_ANIMATION="${ICX360_CHARACTER_RIGHT_ANIMATION}"
    ICX360_CHARACTER_ALT_LEFT_ANIMATION="${ICX360_CHARACTER_ALT_LEFT_ANIMATION}"
    ICX360_CHARACTER_ALT_DOWN_ANIMATION="${ICX360_CHARACTER_ALT_DOWN_ANIMATION}"
    ICX360_CHARACTER_ALT_UP_ANIMATION="${ICX360_CHARACTER_ALT_UP_ANIMATION}"
    ICX360_CHARACTER_ALT_RIGHT_ANIMATION="${ICX360_CHARACTER_ALT_RIGHT_ANIMATION}"
    ICX360_OPPONENT_LEFT_ANIMATION="${ICX360_OPPONENT_LEFT_ANIMATION}"
    ICX360_OPPONENT_DOWN_ANIMATION="${ICX360_OPPONENT_DOWN_ANIMATION}"
    ICX360_OPPONENT_UP_ANIMATION="${ICX360_OPPONENT_UP_ANIMATION}"
    ICX360_OPPONENT_RIGHT_ANIMATION="${ICX360_OPPONENT_RIGHT_ANIMATION}"
    ICX360_PLAYER3_LEFT_ANIMATION="${ICX360_PLAYER3_LEFT_ANIMATION}"
    ICX360_PLAYER3_DOWN_ANIMATION="${ICX360_PLAYER3_DOWN_ANIMATION}"
    ICX360_PLAYER3_UP_ANIMATION="${ICX360_PLAYER3_UP_ANIMATION}"
    ICX360_PLAYER3_RIGHT_ANIMATION="${ICX360_PLAYER3_RIGHT_ANIMATION}"
    ICX360_OPPONENT_XML="${ICX360_OPPONENT_XML}"
    ICX360_OPPONENT_TEXTURE="${ICX360_OPPONENT_TEXTURE}"
    ICX360_OPPONENT_ANIMATION="${ICX360_OPPONENT_ANIMATION}"
    ICX360_PLAYER3_XML="${ICX360_PLAYER3_XML}"
    ICX360_PLAYER3_TEXTURE="${ICX360_PLAYER3_TEXTURE}"
    ICX360_PLAYER3_ANIMATION="${ICX360_PLAYER3_ANIMATION}"
    ICX360_CHART_LIBRARY="${ICX360_CHART_LIBRARY}"
    ICX360_CHART_PATH="${ICX360_CHART_PATH}"
    ICX360_AUDIO_LIBRARY="${ICX360_AUDIO_LIBRARY}"
    ICX360_INST_PATH="${ICX360_INST_PATH}"
    ICX360_VOICES_PATH="${ICX360_VOICES_PATH}"
    ICX360_CATALOG_LIBRARY="${ICX360_CATALOG_LIBRARY}"
    ICX360_CATALOG_PATH="${ICX360_CATALOG_PATH}"
)
target_link_libraries(indie_cross_xbox360 PRIVATE m)
set_target_properties(indie_cross_xbox360 PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS ON
)

target_compile_options(indie_cross_xbox360 PRIVATE -Wall -Wextra -Werror)

xsdk_add_shaders(indie_cross_xbox360
    shaders/indie_cross_xbox360.vert
    shaders/indie_cross_xbox360.frag
)
xsdk_add_xex(indie_cross_xbox360)

set_source_files_properties(src/icx360_ogg.c PROPERTIES COMPILE_OPTIONS "-w")
