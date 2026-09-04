#pragma once

#include <iostream>
#include <stdlib.h>
#include <cstdlib>

#include <hardware/i2c.h>
#include <pico/stdlib.h>
#include <pico/binary_info.h>


class I2C_Controller {

    private:
    i2c_inst_t* peripheral_instance;
    uint8_t GPIO_SDA_pin;
    uint8_t GPIO_SCL_pin;
    
    public:
    void write_blocking(const uint8_t& target_device_address, const uint8_t* buffer_containing_register_address_and_data, const size_t& n_bytes_to_write_from_buffer, const bool& stop_after_operation = true) const;
    void read_blocking(const uint8_t& target_device_address, const uint8_t* register_address, uint8_t* buffer_to_store_read_data, const size_t& n_bytes_to_read) const;

    uint8_t get_GPIO_SDA_pin() const;
    uint8_t get_GPIO_SCL_pin() const;

    void destroy_self();
    void reinitialize(i2c_inst_t* peripheral_instance, const uint& baudrate);

    //the peripheral_instance parameter should be the predefined macro from pico-sdk *i2c0* or *i2c1*
    I2C_Controller(i2c_inst_t* peripheral_instance, const uint8_t& GPIO_SDA_pin, const uint8_t& GPIO_SCL_pin, const uint& baudrate);
    ~I2C_Controller();

};