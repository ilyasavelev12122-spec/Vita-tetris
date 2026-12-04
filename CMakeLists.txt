cmake_minimum_required(VERSION 3.10)
project(tetris)

# Указываем, где искать компилятор и библиотеки VitaSDK
set(VITASDK $ENV{VITASDK})
if(NOT VITASDK)
    set(VITASDK "/usr/local/vitasdk")
endif()

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_C_COMPILER "${VITASDK}/bin/arm-vita-eabi-gcc")
set(CMAKE_CXX_COMPILER "${VITASDK}/bin/arm-vita-eabi-g++")

# Подключаем модуль vita.cmake для сборки vpk
include("${VITASDK}/share/vita.cmake" REQUIRED)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3 -fno-builtin")
add_executable(tetris main.c)
target_link_libraries(tetris vita2d SceCtrl SceKernel SceRtc SceDisplay SceSysmodule)

vita_create_vpk(tetris.vpk VITA_TETRIS tetris)
