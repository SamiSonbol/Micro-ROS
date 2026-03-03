include("$ENV{MICROROS_PATH}/pico_w_libraries/helper_functions.cmake")
add_library_from_libraries_folder(mpu6050_i2c src include "$ENV{MICROROS_PATH}/pico_w_libraries")
target_link_libraries(mpu6050_i2c hardware_i2c_utility)