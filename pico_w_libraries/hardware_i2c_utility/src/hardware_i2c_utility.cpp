#include "hardware_i2c_utility/hardware_i2c_utility.h"

//the i2c_port parameter should be the predefined macro from pico-sdk *i2c0* or *i2c1*
hardware_i2c_utility::i2c_Controller::i2c_Controller(i2c_inst_t* i2c_port, const uint& GPIO_SDA_pin, const uint& GPIO_SCL_pin, const uint& baudrate) : 

    i2c_port(i2c_port),
    GPIO_SDA_pin(GPIO_SDA_pin),
    GPIO_SCL_pin(GPIO_SCL_pin) {

    i2c_init(this->i2c_port, baudrate);

    gpio_set_function(this->GPIO_SDA_pin, GPIO_FUNC_I2C);
    gpio_set_function(this->GPIO_SCL_pin, GPIO_FUNC_I2C);

    gpio_pull_up(this->GPIO_SDA_pin);
    gpio_pull_up(this->GPIO_SCL_pin);

};

void hardware_i2c_utility::i2c_Controller::write(const uint8_t& target_device_address, const uint8_t* buffer_containing_registery_address_and_data, const size_t& n_bytes_to_write_from_buffer, const bool& stop_after_operation) {

    i2c_write_blocking(this->i2c_port, target_device_address, buffer_containing_registery_address_and_data, n_bytes_to_write_from_buffer, stop_after_operation);

};
void hardware_i2c_utility::i2c_Controller::read(const uint8_t& target_device_address, const uint8_t* buffer_containing_registery_address, uint8_t* buffer_to_store_read_data, const size_t& n_bytes_to_read) {

    this->write(target_device_address, buffer_containing_registery_address, 1, false);
    i2c_read_blocking(this->i2c_port, target_device_address, buffer_to_store_read_data, n_bytes_to_read, true);

};

void hardware_i2c_utility::i2c_Controller::write_byte(const uint8_t& device_address, uint8_t data) {

    this->write(device_address, &data, 1);

};

uint hardware_i2c_utility::i2c_Controller::get_GPIO_SDA_pin() const {

    return this->GPIO_SDA_pin;

};
uint hardware_i2c_utility::i2c_Controller::get_GPIO_SCL_pin() const {

    return this->GPIO_SCL_pin;

};

void hardware_i2c_utility::i2c_Controller::destroy_self() {

    gpio_set_function(this->GPIO_SDA_pin, GPIO_FUNC_NULL);
    gpio_set_function(this->GPIO_SCL_pin, GPIO_FUNC_NULL);

    gpio_disable_pulls(this->GPIO_SDA_pin);
    gpio_disable_pulls(this->GPIO_SCL_pin);

    i2c_deinit(this->i2c_port);
    gpio_deinit(this->GPIO_SDA_pin);
    gpio_deinit(this->GPIO_SCL_pin);

    this->i2c_port = nullptr;

};

void hardware_i2c_utility::i2c_Controller::reinit(i2c_inst_t* i2c_port, const uint& baudrate) {

    this->destroy_self();

    this->i2c_port = i2c_port;
    i2c_init(this->i2c_port, baudrate);

    gpio_set_function(this->GPIO_SDA_pin, GPIO_FUNC_I2C);
    gpio_set_function(this->GPIO_SCL_pin, GPIO_FUNC_I2C);

    gpio_pull_up(this->GPIO_SDA_pin);
    gpio_pull_up(this->GPIO_SCL_pin);

};

hardware_i2c_utility::i2c_Controller::~i2c_Controller() {

    this->destroy_self();

};

//==========================================================================
void hardware_i2c_utility::boot_delay(const size_t& n_loops, const uint32_t& delay_ms) {

    for(size_t i = 0; i < n_loops; i++) {

        printf("booting..\n");
        sleep_ms(delay_ms);

    };

};

// I2C reserves some addresses for special purposes. We exclude these from the scan.
// These are any addresses of the form 000 0xxx or 111 1xxx
bool hardware_i2c_utility::reserved_address(uint8_t addr) {

    return (addr & 0x78) == 0 || (addr & 0x78) == 0x78;

};

void hardware_i2c_utility::check_for_i2c_connections(i2c_inst_t* i2c_port, const uint& GPIO_SDA_pin, const uint& GPIO_SCL_pin) {
    // Enable UART so we can print status output
    stdio_init_all();
    #if !defined(i2c_default) || !defined(PICO_DEFAULT_I2C_SDA_PIN) || !defined(PICO_DEFAULT_I2C_SCL_PIN)
    #warning i2c/bus_scan example requires a board with I2C pins
        puts("Default I2C pins were not defined");
    #else
        // This example will use I2C0 on the default SDA and SCL pins (GP4, GP5 on a Pico)
        i2c_init(i2c_port, 100 * 1000);
        gpio_set_function(GPIO_SDA_pin, GPIO_FUNC_I2C);
        gpio_set_function(GPIO_SCL_pin, GPIO_FUNC_I2C);
        gpio_pull_up(GPIO_SDA_pin);
        gpio_pull_up(GPIO_SCL_pin);
        // Make the I2C pins available to picotool
        bi_decl(bi_2pins_with_func(GPIO_SDA_pin, GPIO_SCL_pin, GPIO_FUNC_I2C));

        printf("\nI2C Bus Scan\n");
        printf("   0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F\n");

        for (int addr = 0; addr < (1 << 7); ++addr) {

            if (addr % 16 == 0) {

                printf("%02x ", addr);

            };

            // Perform a 1-byte dummy read from the probe address. If a slave
            // acknowledges this address, the function returns the number of bytes
            // transferred. If the address byte is ignored, the function returns
            // -1.

            // Skip over any reserved addresses.
            int ret;
            uint8_t rxdata;
            if (hardware_i2c_utility::reserved_address(addr))
                ret = PICO_ERROR_GENERIC;
            else
                ret = i2c_read_blocking(i2c_port, addr, &rxdata, 1, false);

            printf(ret < 0 ? "." : "@");
            printf(addr % 16 == 15 ? "\n" : "  ");
        }
        printf("Done.\n");
        return;
    #endif
};
