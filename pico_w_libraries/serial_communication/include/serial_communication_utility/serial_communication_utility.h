#pragma once

#include <iostream>

#include <pico/stdlib.h>
#include <pico/binary_info.h>
#include <hardware/i2c.h>
#include <hardware/uart.h>

namespace serial_communication_utility {

    void toggle_single_bit_on(uint8_t& byte_to_read, const uint8_t& bit_index);
    void toggle_single_bit_off(uint8_t& byte_to_read, const uint8_t& bit_index);

    void toggle_bits_on(uint8_t& byte_to_read, const uint8_t& bits_to_turn_on_as_byte);
    void toggle_bits_off(uint8_t& byte_to_read, const uint8_t& bits_to_turn_off_as_byte);
    
    int16_t combine_2_bytes(const uint8_t& MSB_byte, const uint8_t& LSB_byte);

    uint8_t hex_digit_as_char_to_uint8(const char& hex_digit);
    uint8_t hex_number_as_char_to_uint8(const char& first_hex_digit, const char& second_hex_digit);

    void boot_delay(const size_t& n_loops, const uint32_t& delay_ms);

    //changed the function name and type by Kaher_El_Nisa2
    void check_for_i2c_connections(i2c_inst_t* peripheral_instance, const uint8_t& GPIO_SDA_pin, const uint8_t& GPIO_SCL_pin);

};

