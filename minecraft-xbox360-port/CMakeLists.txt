# triangle: GLSL shaders through xsdk_add_shaders, and a draw (main.c). Build it with xsdk's toolchain file:
#   cmake -S samples/triangle -B build/samples/triangle -G Ninja -DCMAKE_TOOLCHAIN_FILE=<xsdk>/cmake/xsdk.cmake
cmake_minimum_required(VERSION 3.25)
project(minecraft_port_probe C)

option(SAMPLE_BREAK "Break the sample on purpose, so its check fails" OFF)

add_executable(minecraft_port_probe src/main.c)
set_target_properties(minecraft_port_probe PROPERTIES C_STANDARD 17 C_EXTENSIONS ON)
target_compile_options(minecraft_port_probe PRIVATE -Wall -Wextra -Werror)
if(SAMPLE_BREAK)
	target_compile_definitions(minecraft_port_probe PRIVATE SAMPLE_BREAK)
endif()
# Writes triangle_shaders.h, with triangle_vert and triangle_frag.
xsdk_add_shaders(minecraft_port_probe triangle.vert triangle.frag)
xsdk_add_xex(minecraft_port_probe)
