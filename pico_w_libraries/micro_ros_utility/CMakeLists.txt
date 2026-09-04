#micro_ros_utility (responsible for providing easier functions and variables that are basically wrappers for microROS)
include("$ENV{MICROROS_PATH}/pico_w_libraries/helper_functions.cmake")
add_library_from_libraries_folder(micro_ros_utility src include "$ENV{MICROROS_PATH}/pico_w_libraries")
target_link_libraries(micro_ros_utility micro_ros_raspberrypi_pico pico_stdlib)