#wifi_chip_controller library, responsible to control the wifi chip and its LED
include("$ENV{MICROROS_PATH}/pico_w_libraries/helper_functions.cmake")
add_library_from_libraries_folder(wifi_chip_controller src include "$ENV{MICROROS_PATH}/pico_w_libraries")
target_link_libraries(wifi_chip_controller pico_cyw43_arch_lwip_threadsafe_background pico_stdlib)