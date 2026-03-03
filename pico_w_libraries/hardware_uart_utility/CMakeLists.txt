#hardware_uart_utility (responsible for providing easier functions and variables that are basically wrappers for hardware_uart built in pico-sdk library)
include("$ENV{MICROROS_PATH}/pico_w_libraries/helper_functions.cmake")
add_library_from_libraries_folder(hardware_uart_utility src include "$ENV{MICROROS_PATH}/pico_w_libraries")
target_link_libraries(hardware_uart_utility hardware_uart pico_stdlib)