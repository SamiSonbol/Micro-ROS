#include "serial_communication_utility/serial_communication_utility.h"

void serial_communication_utility::toggle_single_bit_on(uint8_t& byte_to_read, const uint8_t& bit_index) {

    uint8_t on_string = 0b00000001 << bit_index;
    byte_to_read |= on_string;

};
void serial_communication_utility::toggle_single_bit_off(uint8_t& byte_to_read, const uint8_t& bit_index) {

    uint8_t off_string = ~(0b00000001 << bit_index);
    byte_to_read &= off_string;

};

void serial_communication_utility::toggle_bits_on(uint8_t& byte_to_read, const uint8_t& bits_to_turn_on_as_byte) {

    byte_to_read |= bits_to_turn_on_as_byte;

};
void serial_communication_utility::toggle_bits_off(uint8_t& byte_to_read, const uint8_t& bits_to_turn_off_as_byte) {

    byte_to_read &= bits_to_turn_off_as_byte;

};

int16_t serial_communication_utility::combine_2_bytes(const uint8_t& MSB_byte, const uint8_t& LSB_byte) {

    return MSB_byte << 8 | LSB_byte;

};

uint8_t serial_communication_utility::hex_digit_as_char_to_uint8(const char& hex_digit) {

    if (hex_digit >= '0' && hex_digit <= '9') return hex_digit - '0';
    if (hex_digit >= 'A' && hex_digit <= 'F') return hex_digit - 'A' + 10;
    if (hex_digit >= 'a' && hex_digit <= 'f') return hex_digit - 'a' + 10;
    return 0;

};
uint8_t serial_communication_utility::hex_number_as_char_to_uint8(const char& first_hex_digit, const char& second_hex_digit) {

    return (hex_digit_as_char_to_uint8(first_hex_digit) << 4) | hex_digit_as_char_to_uint8(second_hex_digit);
};

void serial_communication_utility::boot_delay(const size_t& n_loops, const uint32_t& delay_ms) {

    for(size_t i = 0; i < n_loops; i++) {

        printf("booting..\n");
        sleep_ms(delay_ms);

    };

};

void serial_communication_utility::check_for_i2c_connections(i2c_inst_t* peripheral_instance, const uint8_t& GPIO_SDA_pin, const uint8_t& GPIO_SCL_pin) {
    // Enable UART so we can print status output
    #if !defined(i2c_default) || !defined(PICO_DEFAULT_I2C_SDA_PIN) || !defined(PICO_DEFAULT_I2C_SCL_PIN)
    #warning i2c/bus_scan example requires a board with I2C pins
        puts("Default I2C pins were not defined");
    #else
        // This example will use I2C0 on the default SDA and SCL pins (GP4, GP5 on a Pico)
        i2c_init(peripheral_instance, 100 * 1000);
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
            if ((addr & 0x78) == 0 || (addr & 0x78) == 0x78)
                ret = PICO_ERROR_GENERIC;
            else
                ret = i2c_read_blocking(peripheral_instance, addr, &rxdata, 1, false);

            printf(ret < 0 ? "." : "@");
            printf(addr % 16 == 15 ? "\n" : "  ");
        }
        printf("Done.\n");
        return;
    #endif
};
