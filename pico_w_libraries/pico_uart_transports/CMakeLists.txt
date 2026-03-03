#pico_uart_transports library, responsible to add the uart layer to the code so we can transport data through uart(in my case from pico to PC by usb)
include("$ENV{MICROROS_PATH}/pico_w_libraries/helper_functions.cmake")
add_library_from_libraries_folder(pico_uart_transports src include "$ENV{MICROROS_PATH}/pico_w_libraries")
target_link_libraries(pico_uart_transports pico_stdlib micro_ros_raspberrypi_pico)