cmake_minimum_required(VERSION 3.25)
project(minecraft_port_probe C)

add_executable(minecraft_port_probe src/main.c)
set_target_properties(minecraft_port_probe PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS ON
)
target_compile_options(minecraft_port_probe PRIVATE -Wall -Wextra -Werror)

# Compile the GLSL shaders for Xenos and generate triangle_shaders.h.
xsdk_add_shaders(minecraft_port_probe triangle.vert triangle.frag)
xsdk_add_xex(minecraft_port_probe)
