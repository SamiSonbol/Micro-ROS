#pragma once

#include "i2c_controller/i2c_controller.h"

class lcd1602_i2c {

    private:

    const I2C_Controller& i2c_controller;
    
    static constexpr uint8_t device_address = 0x27;
    static constexpr uint8_t LCD_BACKLIGHT = 0x08;
    static constexpr uint8_t ENABLE = 0x04;
    static constexpr uint8_t READ_WRITE = 0x02;
    static constexpr uint8_t REGISTER_SELECT = 0x01;

    public:

    void pulse_enable(const uint8_t& data) const;

    void write_4bits(const uint8_t& nibble) const;

    void send(const uint8_t& value, const bool& is_data) const;
    void send_command(const uint8_t& command) const;
    void send_data(const uint8_t& data) const;

    void clear() const;

    void set_cursor(const uint8_t& column, const uint8_t& row) const;
    void reset_cursor() const;

    void print_line(const std::string& text) const;
    void print_line(const std::string& text, const uint8_t& row) const;

    void print_line_with_delay(const std::string& text, const uint32_t& delay_ms) const;
    void print_line_with_delay(const std::string& text, const uint8_t& row, const uint32_t& delay_ms) const;

    void print_line_scrolling_blocking(const std::string& text, const uint8_t& row, const uint32_t& delay_ms = 300) const;
    
    void print(const std::string& text) const;
    void print_with_delay(const std::string& text, const uint32_t& delay_ms) const;

    void initialize();
    lcd1602_i2c(const I2C_Controller& i2c_controller);

};