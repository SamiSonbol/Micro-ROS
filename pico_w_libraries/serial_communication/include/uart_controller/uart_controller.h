#pragma once

#include <iostream>
#include <cstdlib>

#include <hardware/uart.h>
#include <pico/stdlib.h>
#include <pico/binary_info.h>

class UART_Controller {

    private:
    uart_inst_t* peripheral_instance;
    uint8_t GPIO_Tx_pin;
    uint8_t GPIO_Rx_pin;

    public:
    struct __attribute__((packed)) Command {

        uint8_t start_byte;
        uint8_t device_address_byte;
        uint8_t register_address_byte;
        uint8_t data_byte;
        uint8_t checksum_byte;
        uint8_t end_byte;

    };

    void write_blocking(const uint8_t* buffer_containing_command, const size_t& n_bytes_to_write_from_buffer);
    void read_blocking(uint8_t* buffer_to_store_read_data, const size_t& n_bytes_to_read);
    bool read_byte_non_blocking(uint8_t& variable_to_store_byte);

    uint8_t calculate_checksum(uint8_t* buffer_containing_recieved_data, const size_t& buffer_size, const size_t& starting_index);
    bool validate_checksum(uint8_t* buffer_containing_recieved_data, const uint8_t& recieved_checksum, const size_t& buffer_size, const size_t& starting_index);

    uint8_t calculate_checksum(char* buffer_containing_recieved_data, const size_t& buffer_size, const size_t& starting_index);
    bool validate_checksum(char* buffer_containing_recieved_data, const uint8_t& recieved_checksum, const size_t& buffer_size, const size_t& starting_index);

    uint8_t get_GPIO_Tx_pin() const;
    uint8_t get_GPIO_Rx_pin() const;

    void destroy_self();
    void reinitialize(uart_inst_t* peripheral_instance, const uint& baudrate);

    //the peripheral_instance parameter should be the predefined macro from pico-sdk *uart0* or *uart1*
    UART_Controller(uart_inst_t* peripheral_instance, const uint8_t& GPIO_Tx_pin, const uint8_t& GPIO_Rx_pin, const uint& baudrate);
    ~UART_Controller();

};
