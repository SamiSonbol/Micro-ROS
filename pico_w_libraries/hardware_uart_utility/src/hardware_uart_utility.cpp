#include "hardware_uart_utility/hardware_uart_utility.h"

//the uart_port parameter should be the predefined macro from pico-sdk *uart0* or *uart1*
hardware_uart_utility::uart_Controller::uart_Controller(uart_inst_t* uart_port, const uint& GPIO_Tx_pin, const uint& GPIO_Rx_pin, const uint& baudrate) {

    this->initialize(uart_port, GPIO_Tx_pin, GPIO_Rx_pin, baudrate);

};

void hardware_uart_utility::uart_Controller::write_blocking(const uint8_t* buffer_containing_data_to_write, const size_t& n_bytes_to_write_from_buffer) {

    uart_write_blocking(this->uart_port, buffer_containing_data_to_write, n_bytes_to_write_from_buffer);
    
};
void hardware_uart_utility::uart_Controller::read_blocking(uint8_t* buffer_to_store_read_data, const size_t& n_bytes_to_read) {

    uart_read_blocking(this->uart_port, buffer_to_store_read_data, n_bytes_to_read);

};

void hardware_uart_utility::uart_Controller::write_byte_blocking(uint8_t data) {

    this->write_blocking(&data, 1);

};
bool hardware_uart_utility::uart_Controller::read_byte_non_blocking(uint8_t& variable_to_store_byte) {

    if(uart_is_readable(this->uart_port)) {

        variable_to_store_byte = uart_getc(this->uart_port);
        return true;

    };

    return false;

};

uint hardware_uart_utility::uart_Controller::get_GPIO_Tx_pin() const {

    return this->GPIO_Tx_pin;

};
uint hardware_uart_utility::uart_Controller::get_GPIO_Rx_pin() const {

    return this->GPIO_Rx_pin;

};

void hardware_uart_utility::uart_Controller::destroy_self() {

    gpio_set_function(this->GPIO_Tx_pin, GPIO_FUNC_NULL);
    gpio_set_function(this->GPIO_Rx_pin, GPIO_FUNC_NULL);

    uart_deinit(this->uart_port);
    gpio_deinit(this->GPIO_Tx_pin);
    gpio_deinit(this->GPIO_Rx_pin);

    this->uart_port = nullptr;

};

void hardware_uart_utility::uart_Controller::initialize(uart_inst_t* uart_port, const uint& GPIO_Tx_pin, const uint& GPIO_Rx_pin, const uint& baudrate) {

    this->uart_port = uart_port;
    this->GPIO_Tx_pin = GPIO_Tx_pin;
    this->GPIO_Rx_pin = GPIO_Rx_pin;
    uart_init(this->uart_port, baudrate);

    gpio_set_function(this->GPIO_Tx_pin, GPIO_FUNC_UART);
    gpio_set_function(this->GPIO_Rx_pin, GPIO_FUNC_UART);

    uart_set_hw_flow(this->uart_port, false, false);
    uart_set_format(this->uart_port, 8, 1, UART_PARITY_NONE);
    uart_set_fifo_enabled(this->uart_port, true);

};

void hardware_uart_utility::uart_Controller::reinit(uart_inst_t* uart_port, const uint& GPIO_Tx_pin, const uint& GPIO_Rx_pin, const uint& baudrate) {

    this->destroy_self();

    this->initialize(uart_port, GPIO_Tx_pin, GPIO_Rx_pin, baudrate);

};

hardware_uart_utility::uart_Controller::~uart_Controller() {

    this->destroy_self();

};
