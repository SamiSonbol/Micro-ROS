#include "uart_controller/uart_controller.h"

void UART_Controller::write_blocking(const uint8_t* buffer_containing_command, const size_t& n_bytes_to_write_from_buffer) {

    uart_write_blocking(this->peripheral_instance, buffer_containing_command, n_bytes_to_write_from_buffer);
    
};
void UART_Controller::read_blocking(uint8_t* buffer_to_store_read_data, const size_t& n_bytes_to_read) {

    uart_read_blocking(this->peripheral_instance, buffer_to_store_read_data, n_bytes_to_read);

};

uint8_t UART_Controller::calculate_checksum(uint8_t* buffer_containing_recieved_data, const size_t& buffer_size, const size_t& starting_index = 0) {

    uint8_t checksum = 0;
    for (size_t i = starting_index; i < buffer_size; i++) {

        checksum ^= buffer_containing_recieved_data[i]; //XOR

    };

    return checksum;

};
bool UART_Controller::validate_checksum(uint8_t* buffer_containing_recieved_data, const uint8_t& recieved_checksum, const size_t& buffer_size, const size_t& starting_index = 0) {

    return recieved_checksum == this->calculate_checksum(buffer_containing_recieved_data, buffer_size, starting_index);

};

uint8_t UART_Controller::calculate_checksum(char* buffer_containing_recieved_data, const size_t& buffer_size, const size_t& starting_index = 0) {

    uint8_t checksum = 0;
    for (size_t i = starting_index; i < buffer_size; i++) {

        checksum ^= buffer_containing_recieved_data[i]; //XOR

    };

    return checksum;

};
bool UART_Controller::validate_checksum(char* buffer_containing_recieved_data, const uint8_t& recieved_checksum, const size_t& buffer_size, const size_t& starting_index = 0) {

    return recieved_checksum == this->calculate_checksum(buffer_containing_recieved_data, buffer_size, starting_index);

};

bool UART_Controller::read_byte_non_blocking(uint8_t& variable_to_store_byte) {

    if(uart_is_readable(this->peripheral_instance)) {

        variable_to_store_byte = uart_getc(this->peripheral_instance);
        return true;

    };

    return false;

};

uint8_t UART_Controller::get_GPIO_Tx_pin() const {

    return this->GPIO_Tx_pin;

};
uint8_t UART_Controller::get_GPIO_Rx_pin() const {

    return this->GPIO_Rx_pin;

};

void UART_Controller::destroy_self() {

    gpio_set_function(this->GPIO_Tx_pin, GPIO_FUNC_NULL);
    gpio_set_function(this->GPIO_Rx_pin, GPIO_FUNC_NULL);

    gpio_deinit(this->GPIO_Tx_pin);
    gpio_deinit(this->GPIO_Rx_pin);

    uart_deinit(this->peripheral_instance);

    this->peripheral_instance = nullptr;

};
void UART_Controller::reinitialize(uart_inst_t* peripheral_instance, const uint& baudrate) {

    this->destroy_self();

    this->peripheral_instance = peripheral_instance;
    uart_init(this->peripheral_instance, baudrate);

    gpio_set_function(this->GPIO_Tx_pin, GPIO_FUNC_UART);
    gpio_set_function(this->GPIO_Rx_pin, GPIO_FUNC_UART);

    uart_set_hw_flow(this->peripheral_instance, false, false);
    uart_set_format(this->peripheral_instance, 8, 1, UART_PARITY_NONE);
    uart_set_fifo_enabled(this->peripheral_instance, true);

};

UART_Controller::UART_Controller(uart_inst_t* peripheral_instance, const uint8_t& GPIO_Tx_pin, const uint8_t& GPIO_Rx_pin, const uint& baudrate) :

    peripheral_instance(peripheral_instance), 
    GPIO_Tx_pin(GPIO_Tx_pin),
    GPIO_Rx_pin(GPIO_Rx_pin) {

    uart_init(peripheral_instance, baudrate);

    gpio_set_function(GPIO_Tx_pin, GPIO_FUNC_UART);
    gpio_set_function(GPIO_Rx_pin, GPIO_FUNC_UART);

    uart_set_hw_flow(peripheral_instance, false, false);
    uart_set_format(peripheral_instance, 8, 1, UART_PARITY_NONE);
    uart_set_fifo_enabled(peripheral_instance, true);

};
UART_Controller::~UART_Controller() {

    this->destroy_self();

};
