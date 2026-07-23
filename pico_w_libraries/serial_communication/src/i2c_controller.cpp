#include "i2c_controller/i2c_controller.h"

void I2C_Controller::write_blocking(const uint8_t& target_device_address, const uint8_t* buffer_containing_register_address_and_bytes_to_write, const size_t& n_bytes_to_write_from_buffer, const bool& stop_after_operation) const {

    i2c_write_blocking(this->peripheral_instance, target_device_address, buffer_containing_register_address_and_bytes_to_write, n_bytes_to_write_from_buffer, stop_after_operation);

};
void I2C_Controller::read_blocking(const uint8_t& target_device_address, const uint8_t* register_address, uint8_t* buffer_to_store_read_data, const size_t& n_bytes_to_read) const {

    this->write_blocking(target_device_address, register_address, 1, false);
    i2c_read_blocking(this->peripheral_instance, target_device_address, buffer_to_store_read_data, n_bytes_to_read, true);

};

uint8_t I2C_Controller::get_GPIO_SDA_pin() const {

    return this->GPIO_SDA_pin;

};
uint8_t I2C_Controller::get_GPIO_SCL_pin() const {

    return this->GPIO_SCL_pin;

};

void I2C_Controller::destroy_self() {

    gpio_set_function(this->GPIO_SDA_pin, GPIO_FUNC_NULL);
    gpio_set_function(this->GPIO_SCL_pin, GPIO_FUNC_NULL);

    gpio_deinit(this->GPIO_SDA_pin);
    gpio_deinit(this->GPIO_SCL_pin);

    gpio_disable_pulls(this->GPIO_SDA_pin);
    gpio_disable_pulls(this->GPIO_SCL_pin);

    i2c_deinit(this->peripheral_instance);
    this->peripheral_instance = nullptr;

};
void I2C_Controller::reinitialize(i2c_inst_t* peripheral_instance, const uint& baudrate) {

    this->destroy_self();

    this->peripheral_instance = peripheral_instance;
    i2c_init(this->peripheral_instance, baudrate);

    gpio_set_function(this->GPIO_SDA_pin, GPIO_FUNC_I2C);
    gpio_set_function(this->GPIO_SCL_pin, GPIO_FUNC_I2C);

    gpio_pull_up(this->GPIO_SDA_pin);
    gpio_pull_up(this->GPIO_SCL_pin);

};

I2C_Controller::I2C_Controller(i2c_inst_t* peripheral_instance, const uint8_t& GPIO_SDA_pin, const uint8_t& GPIO_SCL_pin, const uint& baudrate) : 

    peripheral_instance(peripheral_instance), 
    GPIO_SDA_pin(GPIO_SDA_pin), 
    GPIO_SCL_pin(GPIO_SCL_pin) {

    i2c_init(peripheral_instance, baudrate);

    gpio_set_function(GPIO_SDA_pin, GPIO_FUNC_I2C);
    gpio_set_function(GPIO_SCL_pin, GPIO_FUNC_I2C);

    gpio_pull_up(GPIO_SDA_pin);
    gpio_pull_up(GPIO_SCL_pin);

};
I2C_Controller::~I2C_Controller() {

    this->destroy_self();

};