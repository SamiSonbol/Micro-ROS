#mpu9250_i2c library, used to initialize and be able to use the mpu9250 9axis imu with the pico and publish the data through microROS
include("$ENV{MICROROS_PATH}/pico_w_libraries/helper_functions.cmake")
add_library_from_libraries_folder(mpu9250_i2c src include "$ENV{MICROROS_PATH}/pico_w_libraries")
target_link_libraries(mpu9250_i2c button lcd1602_i2c serial_communication)