#pragma once

#include "i2c_controller/i2c_controller.h"

namespace LCD1602 {

    namespace command {//https://elm-chan.org/docs/lcd/hd44780_e.html

        /*
        since the HD44780 is responsible for communication between the I2C and the LCD
        => there are no registers to read and turn on or off only the needed bits in them
        => we always send a full command instead of a byte containing bits to turn off or on
        HOWEVER the LCD still requires bit toggles in them for Backlight, Enable, ReadWrite and RegisterSelect
        =>we have to send our original command and our bit toggles, but since we cannot send more than 1 byte
        =>we cut our original command to MSbits and LSbits commands and add the bit toggles to each then send them after each other seperately using the 8bit format data1 data2 data3 data4 0 EN RW RS
        ex: CLEAR_DISPLAY = 0b00000001 => CLEAR_DISPLAY_HIGH = 0000, CLEAR_DISLAY_LOW = 0001
        1st half command = CLEAR_DISPLAY_HIGH + BL(on) + EN(on) + RW(off) + RS(off) = 0000 + 1100 = 00001100 (the + sign in this example doesnt mean addition, it means append)
        then we send an inbetween command(to let the lcd know it can now process our request) which is a copy of the 1st half command but with the enable bit set to off => CLEAR_DISPLAY_HIGH + BL(on) + EN(off) + RW(off) + RS(off) = 0000 + 0000 = 00001000
        2nd half command = CLEAR_DISPLAY_LOW + 0 + BL(on) + EN(on) + RW(off) + RS(off) = 0001 + 1100 = 00011100
        then we send an inbetween command(to let the lcd know it can now process our request) which is a copy of the 2nd half command but with the enable bit set to off => CLEAR_DISPLAY_LOW + BL(on) + EN(off) + RW(off) + RS(off) = 0001 + 0000 = 00011000
        BL = 1 when we want to turn the backlight on such that the screen is bright and easily readable (uses up alot of extra electricity)
        RS = 1 when we send data as command (ex: we send A as a bit segment so the LCD can print it) and RS = 0 when we send technical commands such as clear display
        RW = 0 when we write to the LCD and RW = 1 when we read from it (we usually never read from the LCD)
        EN = 1 before we send any half command and EN = 0 when we send the inbetween commands
        
        we divide our commands here into high and low and we use bitwise operations later on inside functions to turn on and off the BL, EN, RW and RS bits (so we just set them to 0 right now)
        */
        
        static constexpr uint8_t BL = 0b00001000;
        static constexpr uint8_t EN = 0b00000100;
        static constexpr uint8_t RW = 0b00000010;
        static constexpr uint8_t RS = 0b00000001;

        static constexpr uint8_t OPERATION_MODE_8BITS_2ROWS_LARGE_FONT_H = 0b00110000;
        static constexpr uint8_t OPERATION_MODE_8BITS_2ROWS_LARGE_FONT_L = 0b10000000;

        static constexpr uint8_t OPERATION_MODE_8BITS_2ROWS_SMALL_FONT_H = 0b00110000;
        static constexpr uint8_t OPERATION_MODE_8BITS_2ROWS_SMALL_FONT_L = 0b11000000;

        static constexpr uint8_t OPERATION_MODE_8BITS_1ROW_LARGE_FONT_H = 0b00110000;
        static constexpr uint8_t OPERATION_MODE_8BITS_1ROW_LARGE_FONT_L = 0b00000000;
        
        static constexpr uint8_t OPERATION_MODE_8BITS_1ROWS_SMALL_FONT_H = 0b00110000;
        static constexpr uint8_t OPERATION_MODE_8BITS_1ROWS_SMALL_FONT_L = 0b01000000;

        static constexpr uint8_t OPERATION_MODE_4BITS_2ROWS_LARGE_FONT_H = 0b00100000;
        static constexpr uint8_t OPERATION_MODE_4BITS_2ROWS_LARGE_FONT_L = 0b10000000;
        
        static constexpr uint8_t OPERATION_MODE_4BITS_2ROWS_SMALL_FONT_H = 0b00100000;
        static constexpr uint8_t OPERATION_MODE_4BITS_2ROWS_SMALL_FONT_L = 0b11000000;

        static constexpr uint8_t OPERATION_MODE_4BITS_1ROWS_LARGE_FONT_H = 0b00100000;
        static constexpr uint8_t OPERATION_MODE_4BITS_1ROWS_LARGE_FONT_L = 0b00000000;

        static constexpr uint8_t OPERATION_MODE_4BITS_1ROWS_SMALL_FONT_H = 0b00100000;
        static constexpr uint8_t OPERATION_MODE_4BITS_1ROWS_SMALL_FONT_L = 0b01000000;
   
        static constexpr uint8_t SET_ENTRY_MODE_TO_INCREMENT_NO_SHIFT_H = 0b00000000;
        static constexpr uint8_t SET_ENTRY_MODE_TO_INCREMENT_NO_SHIFT_L = 0b01100000;

        static constexpr uint8_t DISPLAY_AND_UNDERLINE_CURSOR_ON_H = 0b00000000;
        static constexpr uint8_t DISPLAY_AND_UNDERLINE_CURSOR_ON_L = 0b11100000;

        static constexpr uint8_t DISPLAY_AND_BLOCK_CURSOR_ON_H = 0b00000000;
        static constexpr uint8_t DISPLAY_AND_BLOCK_CURSOR_ON_L = 0b11010000;

        static constexpr uint8_t DISPLAY_ON_AND_CURSOR_OFF_H = 0b00000000;
        static constexpr uint8_t DISPLAY_ON_AND_CURSOR_OFF_L = 0b11000000;
        
        static constexpr uint8_t DISPLAY_AND_CURSOR_OFF_H = 0b00010000;
        static constexpr uint8_t DISPLAY_AND_CURSOR_OFF_L = 0b00000000;
        
        static constexpr uint8_t CLEAR_DISPLAY_H = 0b00000000;
        static constexpr uint8_t CLEAR_DISPLAY_L = 0b00010000;

        static constexpr uint8_t RESET_CURSOR_H = 0b00000000;
        static constexpr uint8_t RESET_CURSOR_L = 0b00100000;
        
        static constexpr uint8_t MOVE_CURSOR_RIGHT_H = 0b00010000;
        static constexpr uint8_t MOVE_CURSOR_RIGHT_L = 0b01000000;

        static constexpr uint8_t MOVE_CURSOR_LEFT_H = 0b00010000;
        static constexpr uint8_t MOVE_CURSOR_LEFT_L = 0b00000000;

        static constexpr uint8_t MOVE_CURSOR_TO_ROW1_H = 0b10000000;
        static constexpr uint8_t MOVE_CURSOR_TO_ROW1_L = 0b00000000;

        static constexpr uint8_t MOVE_CURSOR_TO_ROW2_H = 0b11000000;
        static constexpr uint8_t MOVE_CURSOR_TO_ROW2_L = 0b00000000;

        static constexpr uint8_t SHIFT_DISPLAY_RIGHT_H = 0b00010000;
        static constexpr uint8_t SHIFT_DISPLAY_RIGHT_L = 0b11000000;  

        static constexpr uint8_t SHIFT_DISPLAY_LEFT_H = 0b00010000;
        static constexpr uint8_t SHIFT_DISPLAY_LEFT_L = 0b10000000;
        
    };

    class LCD1602_I2C {

        private:

        const I2C_Controller& i2c_controller;
        static constexpr uint8_t device_address = 0x27;

        void send_command(const uint8_t& command_high_half, const uint8_t& command_low_half, const bool& close_I2C_bus_after_operation) const;
        void send_character(const char& character, const bool& close_I2C_bus_after_operation) const;
        void send_string(const std::string& string, const bool& close_I2C_bus_after_operation) const;

        public:

        void clear(const bool& close_I2C_bus_after_operation) const;

        void set_cursor(const uint8_t& column, const uint8_t& row, const bool& close_I2C_bus_after_operation) const;
        void reset_cursor(const bool& close_I2C_bus_after_operation) const;

        void print_line(const std::string& text, const uint8_t& row) const;
        void print_line_with_delay(const std::string& text, const uint8_t& row, const uint32_t& delay_ms) const;
        
        void print(const std::string& text) const;
        void print_with_delay(const std::string& text, const uint32_t& delay_ms) const;

        LCD1602_I2C(const I2C_Controller& i2c_controller);

    };

};