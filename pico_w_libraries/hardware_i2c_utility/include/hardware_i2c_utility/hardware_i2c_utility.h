#pragma once

#include <iostream>
#include <stdlib.h>
#include <cstdlib>

#include <hardware/i2c.h>
#include <pico/stdlib.h>
#include <pico/binary_info.h>

namespace hardware_i2c_utility {

    class i2c_Controller {

        private:

        i2c_inst_t* i2c_port;

        uint GPIO_SDA_pin;
        uint GPIO_SCL_pin;

        public:

        //the i2c_port parameter should be the predefined macro from pico-sdk *i2c0* or *i2c1*
        i2c_Controller(i2c_inst_t* i2c_port, const uint& GPIO_SDA_pin, const uint& GPIO_SCL_pin, const uint& baudrate);

        void write(const uint8_t& target_device_address, const uint8_t* buffer_containing_registery_address_and_data, const size_t& n_bytes_to_write_from_buffer, const bool& stop_after_operation = true);
        void read(const uint8_t& target_device_address, const uint8_t* buffer_containing_registery_address, uint8_t* buffer_to_store_read_data, const size_t& n_bytes_to_read);

        void write_byte(const uint8_t& device_address, uint8_t data);

        uint get_GPIO_SDA_pin() const;
        uint get_GPIO_SCL_pin() const;

        void destroy_self();

        void reinit(i2c_inst_t* i2c_port, const uint& baudrate);

        ~i2c_Controller();

    };

    void boot_delay(const size_t& n_loops, const uint32_t& delay_ms);
    
    //i2c reserves some addresses for special purposes. We exclude these from the scan.
    //these are any addresses of the form 000 0xxx or 111 1xxx
    bool reserved_address(uint8_t addr);

    //changed the function name and type by Kaher_El_Nisa2
    void check_for_i2c_connections(i2c_inst_t* i2c_port, const uint& GPIO_SDA_pin, const uint& GPIO_SCL_pin);

};