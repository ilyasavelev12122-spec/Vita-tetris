cmake_minimum_required(VERSION 3.10)
project(tetris)

# Подключаем модули VitaSDK
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3 -fno-builtin")
add_executable(tetris main.c)
target_link_libraries(tetris vita2d SceCtrl SceKernel SceRtc SceDisplay SceSysmodule)

vita_create_vpk(tetris.vpk VITA_TETRIS tetris)
