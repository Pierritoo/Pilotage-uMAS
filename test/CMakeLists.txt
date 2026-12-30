# Tests unitaires sur PC, sans ESP-IDF :
#   cmake -S test -B build_test && cmake --build build_test && ctest --test-dir build_test
cmake_minimum_required(VERSION 3.16)
project(pilotage_tests C)
include(FetchContent)
FetchContent_Declare(unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG v2.6.1
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(unity)
enable_testing()

set(C ${CMAKE_CURRENT_SOURCE_DIR}/../components)
add_library(app STATIC
    ${C}/params/params.c
    ${C}/safety/safety.c
    ${C}/hal_pwm/hal_pwm_stub.c
    ${C}/hal_adc/hal_adc_stub.c
    ${C}/hal_gpio/hal_gpio_stub.c
    ${C}/sensor_pos/sensor_pos_none.c
    ${C}/motor_ctrl/motor_sm.c
    ${C}/motor_ctrl/motor_ctrl.c
    ${C}/cli/cli_line.c
    ${C}/cli/cli_cmd.c
    ${C}/web/web.c
    fakes.c)
foreach(name params safety hal_pwm hal_adc hal_gpio sensor_pos motor_ctrl cli web)
    target_include_directories(app PUBLIC ${C}/${name}/include)
endforeach()
target_compile_features(app PUBLIC c_std_11)
target_compile_options(app PUBLIC -Wall -Wextra -Werror -Wno-unused-parameter)
target_link_libraries(app PUBLIC m)

foreach(t params safety motor cli web)
    add_executable(test_${t} test_${t}.c)
    target_link_libraries(test_${t} app unity)
    add_test(NAME ${t} COMMAND test_${t})
endforeach()
