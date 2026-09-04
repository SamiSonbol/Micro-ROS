#include "lcd1602_i2c/lcd1602_i2c.h"

void LCD1602::LCD1602_I2C::send_command(const uint8_t& command_high_half, const uint8_t& command_low_half, const bool& close_I2C_bus_after_operation = true) const {

    //we append the BL EN RW RS bits to our half commands (in this case 1 1 0 0) then we send the data and then turn off the EN bit and send the data again
    uint8_t high_half = command_high_half | command::EN | command::BL;
    this->i2c_controller.write_blocking(this->device_address, &high_half, 1, false);
    sleep_us(1);
    high_half = high_half & ~command::EN;
    this->i2c_controller.write_blocking(this->device_address, &high_half, 1, false);
    sleep_us(50);
    
    uint8_t low_half = command_low_half | command::EN | command::BL;
    this->i2c_controller.write_blocking(this->device_address, &low_half, 1, false);
    sleep_us(1);
    low_half = low_half & ~command::EN;
    this->i2c_controller.write_blocking(this->device_address, &low_half, 1, close_I2C_bus_after_operation);
    sleep_us(50);

};

void LCD1602::LCD1602_I2C::send_character(const char& character, const bool& close_I2C_bus_after_operation = true) const {

    /*
    we extract the the high and low halfs of our character byte then append the BL EN RW RS bits to our half commands (in this case 1 1 0 1) 
    then we send the data and then turn off the EN bit and send the data again
    */
    uint8_t command = (uint8_t)character;

    uint8_t high_half = (command >> 4) & 0x0F;
    high_half = (high_half << 4) | command::EN | command::RS | command::BL;
    this->i2c_controller.write_blocking(this->device_address, &high_half, 1, false);
    sleep_us(1);
    high_half = high_half & ~command::EN;
    this->i2c_controller.write_blocking(this->device_address, &high_half, 1, false);
    sleep_us(50);
    
    uint8_t low_half = command & 0x0F;
    low_half = (low_half << 4) | command::EN | command::RS | command::BL;
    this->i2c_controller.write_blocking(this->device_address, &low_half, 1, false);
    sleep_us(1);
    low_half = low_half & ~command::EN;
    this->i2c_controller.write_blocking(this->device_address, &low_half, 1, close_I2C_bus_after_operation);
    sleep_us(50);

};

void LCD1602::LCD1602_I2C::send_string(const std::string& string, const bool& close_I2C_bus_after_operation = true) const {

    size_t string_length = string.length();
    bool is_last_character = false;
    for (size_t i = 0; i < string_length; i++) {

        is_last_character = (i == string_length - 1);//we keep the I2C bus active until we send the last character so we reduce the stop/start steps
        if (!is_last_character) {
            
            this->send_character(string[i], false);
        
        } else if (is_last_character) { 

            this->send_character(string[i], close_I2C_bus_after_operation);

        };
        
    };

};

void LCD1602::LCD1602_I2C::clear(const bool& close_I2C_bus_after_operation = true) const {

    this->send_command(command::CLEAR_DISPLAY_H, command::CLEAR_DISPLAY_L, close_I2C_bus_after_operation);
    sleep_ms(2);

};

void LCD1602::LCD1602_I2C::set_cursor(const uint8_t& column, const uint8_t& row, const bool& close_I2C_bus_after_operation = true) const {
    
    uint8_t cursor_new_position = column;
    if (row > 0) {
        
        cursor_new_position += command::MOVE_CURSOR_TO_ROW2_H;
    
    } else {

        cursor_new_position += command::MOVE_CURSOR_TO_ROW1_H;

    };

    //extract high and low parts of our byte and send them as a command
    uint8_t high_half = (cursor_new_position >> 4) & 0x0F;
    uint8_t low_half = cursor_new_position & 0x0F;
    this->send_command((high_half << 4), (low_half << 4), close_I2C_bus_after_operation);

};
void LCD1602::LCD1602_I2C::reset_cursor(const bool& close_I2C_bus_after_operation = true) const {

    this->send_command(command::RESET_CURSOR_H, command::RESET_CURSOR_L, close_I2C_bus_after_operation);
    sleep_ms(2);

};

void LCD1602::LCD1602_I2C::print_line(const std::string& text, const uint8_t& row = 0) const {

    this->set_cursor(0, row, false);
    if (text.length() > 16) { 
        
        this->send_string(text.substr(0, 16)); 
    
    } else { 
        
        this->send_string(text); 
    
    };

};

void LCD1602::LCD1602_I2C::print_line_with_delay(const std::string& text, const uint8_t& row = 0, const uint32_t& delay_ms = 500) const {

    this->print_line(text, row);
    sleep_ms(delay_ms);

};

void LCD1602::LCD1602_I2C::print(const std::string& text) const {

    this->clear(false);
    if(text.length() <= 16) {

        this->send_string(text);

    } else {

        this->send_string(text.substr(0, 16), false);
        this->set_cursor(0, 1, false);
        this->send_string(text.substr(16));

    };

};
void LCD1602::LCD1602_I2C::print_with_delay(const std::string& text, const uint32_t& delay_ms = 500) const {

    this->print(text);
    sleep_ms(delay_ms);

};

LCD1602::LCD1602_I2C::LCD1602_I2C(const I2C_Controller& i2c_controller) : 

    i2c_controller(i2c_controller) {

    //wait >40ms after power on
    sleep_ms(50);

    //for some reason the LCD needs to recieve an 8bit operation command 3 times at wakeup for best stability
    this->send_command(command::OPERATION_MODE_8BITS_2ROWS_LARGE_FONT_H, command::OPERATION_MODE_8BITS_2ROWS_LARGE_FONT_L, false);
    sleep_ms(5);
    this->send_command(command::OPERATION_MODE_8BITS_2ROWS_LARGE_FONT_H, command::OPERATION_MODE_8BITS_2ROWS_LARGE_FONT_L, false);
    sleep_ms(1);
    this->send_command(command::OPERATION_MODE_8BITS_2ROWS_LARGE_FONT_H, command::OPERATION_MODE_8BITS_2ROWS_LARGE_FONT_L, false);
    sleep_ms(1);

    this->send_command(command::SET_ENTRY_MODE_TO_INCREMENT_NO_SHIFT_H, command::SET_ENTRY_MODE_TO_INCREMENT_NO_SHIFT_L, false);
    this->send_command(command::DISPLAY_ON_AND_CURSOR_OFF_H, command::DISPLAY_ON_AND_CURSOR_OFF_L, false);
    this->reset_cursor(false);
    this->clear();

};
