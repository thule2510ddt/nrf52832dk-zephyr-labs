# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.20.0)

include(${CMAKE_CURRENT_LIST_DIR}/../zephyr_env.cmake)

find_package(Zephyr REQUIRED HINTS ${ZEPHYR_BASE})
project(timer_counter)

target_sources(app PRIVATE src/main.c)
