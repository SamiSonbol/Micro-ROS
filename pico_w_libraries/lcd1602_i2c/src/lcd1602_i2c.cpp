#include "lcd1602_i2c/lcd1602_i2c.h"

void lcd1602_i2c::pulse_enable(const uint8_t& data) const {

    uint8_t command = data | ENABLE | LCD_BACKLIGHT;
    this->i2c_controller.write_blocking(this->device_address, &command, 1, false);
    sleep_us(1);
    command = data & ~ENABLE | LCD_BACKLIGHT;
    this->i2c_controller.write_blocking(this->device_address, &command, 1, true);
    sleep_us(40);

};

void lcd1602_i2c::write_4bits(const uint8_t& nibble) const {

    this->pulse_enable(nibble | LCD_BACKLIGHT);

};

void lcd1602_i2c::send(const uint8_t& value, const bool& is_data) const {

    uint8_t control = is_data ? REGISTER_SELECT : 0x00;

    //send high nibble
    this->write_4bits((value & 0xF0) | control);

    //send low nibble
    this->write_4bits(((value << 4) & 0xF0) | control);

};
void lcd1602_i2c::send_command(const uint8_t& command) const {

    this->send(command, false);

};
void lcd1602_i2c::send_data(const uint8_t& data) const {

    this->send(data, true);

};

void lcd1602_i2c::clear() const {

    this->send_command(0x01);//clear display
    sleep_ms(2);//clear command delay

};

void lcd1602_i2c::set_cursor(const uint8_t& column, const uint8_t& row) const {

    static const uint8_t row_offsets[] = {0x00, 0x40, 0x14, 0x54};

    //since our lcd has only 2 rows, the row parameter cannot be >1
    if (row > 1) {
        
        this->send_command(0x80 | (column + row_offsets[1]));

    } else {

        this->send_command(0x80 | (column + row_offsets[row]));

    };

};
void lcd1602_i2c::reset_cursor() const {

    this->send_command(0x02);//return home command
    sleep_ms(2);

};

void lcd1602_i2c::print_line(const std::string& text) const {

    size_t length = text.length() >= 16 ? 16 : text.size();
    for (size_t i = 0; i < length; i++) {

        this->send_data(static_cast<uint8_t>(text.at(i)));

    };

};
void lcd1602_i2c::print_line(const std::string& text, const uint8_t& row) const {

    this->set_cursor(0, row);
    this->print_line(text);

};

void lcd1602_i2c::print_line_with_delay(const std::string& text, const uint32_t& delay_ms) const {

    this->print_line(text);
    sleep_ms(delay_ms);

};
void lcd1602_i2c::print_line_with_delay(const std::string& text, const uint8_t& row, const uint32_t& delay_ms) const {

    this->print_line(text, row);
    sleep_ms(delay_ms);

};

void lcd1602_i2c::print_line_scrolling_blocking(const std::string& text, const uint8_t& row, const uint32_t& delay_ms) const {

    std::string padded_message = text;

    //add padding so the text scrolls off the screen smoothly
    padded_message = "                " + padded_message + "                ";

    size_t total_frames = padded_message.length() - 15;

    for (size_t i = 0; i < total_frames; ++i) {

        set_cursor(0, row);
        for (size_t j = 0; j < 16; ++j) {

            this->send_data(static_cast<uint8_t>(padded_message[i + j]));
        };

        sleep_ms(delay_ms);

    };

};

void lcd1602_i2c::print(const std::string& text) const {

    this->clear();
    this->reset_cursor();
    if(text.size() <= 16) {

        this->print_line(text);

    } else {

        std::string line_1 = text.substr(0, 16);
        std::string line_2 = text.substr(16);

        this->print_line(line_1, 0);
        this->print_line(line_2, 1);

    };

};
void lcd1602_i2c::print_with_delay(const std::string& text, const uint32_t& delay_ms) const {

    this->print(text);
    sleep_ms(delay_ms);

};

void lcd1602_i2c::initialize() {

    //wait >40ms after power on
    sleep_ms(50);

    //initialization sequence
    this->write_4bits(0x30);
    sleep_ms(5);

    this->write_4bits(0x30);
    sleep_us(150);

    this->write_4bits(0x30);
    this->write_4bits(0x20);//switch to 4-bit mode

    this->send_command(0x28);//4-bit mode, 2 lines, 5x8 font
    sleep_ms(2);
    this->send_command(0x0C);//display ON, Cursor OFF, Blink OFF
    sleep_ms(2);
    this->send_command(0x06);//entry mode set: increment cursor, no shift
    sleep_ms(2);
    this->clear();

};
lcd1602_i2c::lcd1602_i2c(const I2C_Controller& i2c_controller) : 

    i2c_controller(i2c_controller) {

    this->initialize();

};
