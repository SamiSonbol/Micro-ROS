#This CMakeLists file is made for Raspberry Pi Pico W, but with little changes it can also be used for the Pi Pico.

#initialization==============================================================
cmake_minimum_required(VERSION 3.18)
project(multiple_sensor_publisher C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_C_FLAGS  "${CMAKE_C_FLAGS} -ffunction-sections -fdata-sections")
set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} -ffunction-sections -fdata-sections")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")#for executables (.exe)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")#for static libraries (.lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")#for shared libraries (.dll or .so)

set(MICRO_ROS_LIBRARY_PATH $ENV{MICRO_ROS_PICO_SDK_PATH}/libmicroros)

set(PICO_BOARD pico_w CACHE STRING "Board type")
set(PICO_CYW43_ARCH_THREADSAFE_BACKGROUND 1)
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

set(LIBRARIES_PATH "$ENV{MICROROS_PATH}/pico_w_libraries")
include("${LIBRARIES_PATH}/helper_functions.cmake")
set(DEPENDENCY_BUILDS_DIRECTORY "${CMAKE_BINARY_DIR}/deps")

pico_sdk_init()

#keep these at 0
add_compile_definitions(PICO_UART_ENABLE_CRLF_SUPPORT=0)
add_compile_definitions(PICO_STDIO_ENABLE_CRLF_SUPPORT=0)
add_compile_definitions(PICO_STDIO_DEFAULT_CRLF=0)
#======================================================================================================
#creating the executable and linking it with pico_stdlib and micro-ros========

add_executable(${PROJECT_NAME}
    src/main.cpp
)

#configuring Pico W, VIMP: HAS TO BE CALLED DIRECTLY AFTER EXECUTABLE CREATION AND BEFORE LINKING LIBRARIES!!!!
pico_enable_stdio_usb(${PROJECT_NAME} 1)
pico_enable_stdio_uart(${PROJECT_NAME} 0)

#microROS library, its very important to keep this library name as is, since all other libraries that will be added and also dependant on Micro-ROS, will look for this exact name.
add_imported_static_library_from_explicit_paths(micro_ros_raspberrypi_pico "${MICRO_ROS_LIBRARY_PATH}/libmicroros.a" "${MICRO_ROS_LIBRARY_PATH}/include")

#pico_uart_transports library, responsible to add the uart layer to the code so we can transport data through uart(in my case from pico to PC by usb)
add_subdirectory("${LIBRARIES_PATH}/pico_uart_transports" "${DEPENDENCY_BUILDS_DIRECTORY}/pico_uart_transports")

#pico_udp_transports library, responsible to add the udp layer to the code so we can transport data through udp (in my case from pico to PC by wifi)
add_subdirectory("${LIBRARIES_PATH}/pico_w_udp_transports" "${DEPENDENCY_BUILDS_DIRECTORY}/pico_w_udp_transports")

target_include_directories(${PROJECT_NAME} PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_link_libraries(${PROJECT_NAME}
    pico_uart_transports
    pico_w_udp_transports
    micro_ros_raspberrypi_pico
    pico_stdlib
)
#==============================================================================================================================
#linking extra libraries(mostly my own code that I organize as libraries)======================================================

#micro_ros_utility (responsible for providing easier functions and variables that are basically wrappers for microROS)
add_subdirectory("${LIBRARIES_PATH}/micro_ros_utility" "${DEPENDENCY_BUILDS_DIRECTORY}/micro_ros_utility")

#hardware_i2c_utility (responsible for providing easier functions and variables that are basically wrappers for hardware_i2c built in pico-sdk library)
#add_subdirectory("${LIBRARIES_PATH}/hardware_i2c_utility" "${DEPENDENCY_BUILDS_DIRECTORY}/hardware_i2c_utility")

#hardware_uart_utility (responsible for providing easier functions and variables that are basically wrappers for hardware_uart built in pico-sdk library)
#add_subdirectory("${LIBRARIES_PATH}/hardware_uart_utility" "${DEPENDENCY_BUILDS_DIRECTORY}/hardware_uart_utility")

add_subdirectory("${LIBRARIES_PATH}/serial_communication" "${DEPENDENCY_BUILDS_DIRECTORY}/serial_communication")

#wifi_chip_controller library, responsible to control the wifi chip and its LED
add_subdirectory("${LIBRARIES_PATH}/wifi_chip_controller" "${DEPENDENCY_BUILDS_DIRECTORY}/wifi_chip_controller")

#lcd1602_i2c library, used to initialize and be able to display messages on the LCD 1602 screen with pico
add_subdirectory("${LIBRARIES_PATH}/lcd1602_i2c" "${DEPENDENCY_BUILDS_DIRECTORY}/lcd1602_i2c")

#mpu9250_i2c library, used to initialize and be able to use the mpu9250 9axis imu with the pico and publish the data through microROS
add_subdirectory("${LIBRARIES_PATH}/mpu9250_i2c" "${DEPENDENCY_BUILDS_DIRECTORY}/mpu9250_i2c")

#ublox_neo_m8n_uart library, used to initialize and be able to use the Ublox-NEO-M8N gnss module and read its readings through uart connection
add_subdirectory("${LIBRARIES_PATH}/ublox_neo_m8n_uart" "${DEPENDENCY_BUILDS_DIRECTORY}/ublox_neo_m8n_uart")

#button library, used to easily create and read if a simple tactile button is being pressed or not
add_subdirectory("${LIBRARIES_PATH}/button" "${DEPENDENCY_BUILDS_DIRECTORY}/button")

#math library, used to solve our linear algebra
add_subdirectory("${LIBRARIES_PATH}/math" "${DEPENDENCY_BUILDS_DIRECTORY}/math")

#linking the needed created libraries
target_link_libraries(${PROJECT_NAME}
    math
    button
    ublox_neo_m8n_uart
    mpu9250_i2c
    lcd1602_i2c
    wifi_chip_controller
    serial_communication
    micro_ros_utility
)
#==============================================================================
#generate UF2=================================================================
set_target_properties(${PROJECT_NAME} PROPERTIES SUFFIX ".elf")
pico_add_extra_outputs(${PROJECT_NAME})

#by default, the .uf2 file generated will be in the same directory as CMAKE_ARCHIVE_OUTPUT_DIRECTORY, which is with
#the compiled libraries. In order to make our directories more organized, it makes more sense to have the .uf2 file
#be in the same directory as our CMAKE_RUNTIME_OUTPUT_DIRECTORY (.bin and .elf files and so on). Hence, we simply 
#tell cmake to move our generated .uf2 file from build/lib to build/bin. This function is thus optional and doesnt
#affect anything more than asthetics and the organizing of a single yet very important file.
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E rename
        "${CMAKE_CURRENT_BINARY_DIR}/lib/${PROJECT_NAME}.uf2"
        "${CMAKE_BINARY_DIR}/bin/${PROJECT_NAME}.uf2"
)