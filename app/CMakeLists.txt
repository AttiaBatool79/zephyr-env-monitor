cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(env_monitor)

target_sources(app PRIVATE
src/main.c
src/sim_sensor.c
src/moving_avg.c
src/alarm.c
)
