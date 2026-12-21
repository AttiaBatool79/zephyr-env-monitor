cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(envmon_unit_tests)

# Test the app's plain-C modules directly
set(APP_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../../app/src)
target_include_directories(app PRIVATE ${APP_SRC})

target_sources(app PRIVATE
src/test_moving_avg.c
src/test_alarm.c
${APP_SRC}/moving_avg.c
${APP_SRC}/alarm.c
)
