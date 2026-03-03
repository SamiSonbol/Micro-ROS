#hardware_i2c_utility (responsible for providing easier functions and variables that are basically wrappers for hardware_i2c built in pico-sdk library)
include("$ENV{MICROROS_PATH}/pico_w_libraries/helper_functions.cmake")
add_library_from_libraries_folder(hardware_i2c_utility src include "$ENV{MICROROS_PATH}/pico_w_libraries")
target_link_libraries(hardware_i2c_utility hardware_i2c pico_stdlib)