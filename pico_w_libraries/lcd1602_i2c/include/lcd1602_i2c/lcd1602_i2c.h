#pragma once

#include "hardware_i2c_utility/hardware_i2c_utility.h"

class lcd1602_i2c {

    private:

    hardware_i2c_utility::i2c_Controller i2c_controller;
    
    static constexpr uint8_t device_address = 0x27;
    static constexpr uint8_t LCD_BACKLIGHT = 0x08;
    static constexpr uint8_t ENABLE = 0x04;
    static constexpr uint8_t READ_WRITE = 0x02;
    static constexpr uint8_t REGISTER_SELECT = 0x01;

    public:

    void pulse_enable(const uint8_t& data);

    void write_4bits(const uint8_t& nibble);

    void send(const uint8_t& value, const bool& is_data);
    void send_command(const uint8_t& command);
    void send_data(const uint8_t& data);

    void clear();

    void set_cursor(const uint8_t& column, const uint8_t& row);
    void reset_cursor();

    void print_line(const std::string& text);
    void print_line(const std::string& text, const uint8_t& row);

    void print_line_with_delay(const std::string& text, const uint32_t& delay_ms);
    void print_line_with_delay(const std::string& text, const uint8_t& row, const uint32_t& delay_ms);

    void print_line_scrolling_blocking(const std::string& text, const uint8_t& row, const uint32_t& delay_ms = 300);
    
    void print(const std::string& text);
    void print_with_delay(const std::string& text, const uint32_t& delay_ms);

    void initialize();
    lcd1602_i2c(i2c_inst_t* i2c_port, const uint& GPIO_SDA_pin, const uint& GPIO_SDL_pin, const uint& baudrate);

};