#pragma once

#include <iostream>
#include <cstdlib>

#include <hardware/uart.h>
#include <pico/stdlib.h>
#include <pico/binary_info.h>

namespace hardware_uart_utility{


    class uart_Controller {

        private:
        uart_inst_t* uart_port;

        uint GPIO_Tx_pin;
        uint GPIO_Rx_pin;

        public:

        //the uart_port parameter should be the predefined macro from pico-sdk *uart0* or *uart1*
        uart_Controller(uart_inst_t* uart_port, const uint& GPIO_Tx_pin, const uint& GPIO_Rx_pin, const uint& baudrate);

        void write_blocking(const uint8_t* buffer_containing_data_to_write, const size_t& n_bytes_to_write_from_buffer);
        void read_blocking(uint8_t* buffer_to_store_read_data, const size_t& n_bytes_to_read);

        void write_byte_blocking(uint8_t data);
        bool read_byte_non_blocking(uint8_t& variable_to_store_byte);

        uint get_GPIO_Tx_pin() const;
        uint get_GPIO_Rx_pin() const;

        void initialize(uart_inst_t* uart_port, const uint& GPIO_Tx_pin, const uint& GPIO_Rx_pin, const uint& baudrate);
        void destroy_self();
        void reinit(uart_inst_t* uart_port, const uint& GPIO_Tx_pin, const uint& GPIO_Rx_pin, const uint& baudrate);

        ~uart_Controller();

    };

};
