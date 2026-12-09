cmake_minimum_required(VERSION 3.25)
project(recorder C)

add_executable(recorder main.c)
set_target_properties(recorder PROPERTIES C_STANDARD 17 C_EXTENSIONS ON)
target_compile_options(recorder PRIVATE -Wall -Wextra)
xsdk_add_xex(recorder)
