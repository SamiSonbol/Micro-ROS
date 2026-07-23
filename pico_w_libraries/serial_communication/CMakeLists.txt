#serial_communication (responsible for providing easier functions and variables that are basically wrappers for hardware_uart and hardware_i2c built in pico-sdk library)
include("$ENV{MICROROS_PATH}/pico_w_libraries/helper_functions.cmake")
add_library_from_libraries_folder(serial_communication src include "$ENV{MICROROS_PATH}/pico_w_libraries")
target_link_libraries(serial_communication hardware_i2c hardware_uart pico_stdlib)
