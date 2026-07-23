#lcd1602_i2c library, used to initialize and be able to display messages on the LCD 1602 screen with pico
include("$ENV{MICROROS_PATH}/pico_w_libraries/helper_functions.cmake")
add_library_from_libraries_folder(lcd1602_i2c src include "$ENV{MICROROS_PATH}/pico_w_libraries")
target_link_libraries(lcd1602_i2c serial_communication)