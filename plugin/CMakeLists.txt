cmake_minimum_required(VERSION 3.25)
project(recorder_plugin C)

add_library(recorder_plugin_obj OBJECT plugin.c)
set_target_properties(recorder_plugin_obj PROPERTIES C_STANDARD 17 C_EXTENSIONS ON)
target_compile_options(recorder_plugin_obj PRIVATE -Wall -Wextra)
xsdk_add_plugin(recorder_plugin_obj BASE 0x91440000)
