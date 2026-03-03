#ublox_neo_m8n_uart library, used to initialize and be able to use the Ublox-NEO-M8N gnss module and read its readings through uart connection
include("$ENV{MICROROS_PATH}/pico_w_libraries/helper_functions.cmake")
add_library_from_libraries_folder(ublox_neo_m8n_uart src include "$ENV{MICROROS_PATH}/pico_w_libraries")
target_link_libraries(ublox_neo_m8n_uart hardware_uart_utility)