#pico_udp_transports library, responsible to add the udp layer to the code so we can transport data through udp (in my case from pico to PC by wifi)
include("$ENV{MICROROS_PATH}/pico_w_libraries/helper_functions.cmake")
add_library_from_libraries_folder(pico_w_udp_transports src include "$ENV{MICROROS_PATH}/pico_w_libraries")
target_link_libraries(pico_w_udp_transports pico_cyw43_arch_lwip_threadsafe_background pico_stdlib micro_ros_raspberrypi_pico)