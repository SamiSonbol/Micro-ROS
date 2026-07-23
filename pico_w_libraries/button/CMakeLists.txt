#hardware_i2c_utility (responsible for providing easier functions and variables that are basically wrappers for hardware_i2c built in pico-sdk library)
include("$ENV{MICROROS_PATH}/pico_w_libraries/helper_functions.cmake")
add_library_from_libraries_folder(button src include "$ENV{MICROROS_PATH}/pico_w_libraries")
target_link_libraries(button pico_stdlib)
