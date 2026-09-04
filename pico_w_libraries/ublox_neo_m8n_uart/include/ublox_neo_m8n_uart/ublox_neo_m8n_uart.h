#pragma once

#include <cstdio>
#include <string.h>
#include <array>
#include <ctime>

#include "uart_controller/uart_controller.h"
#include "serial_communication_utility/serial_communication_utility.h"

class ublox_neo_m8n_uart {

    //the $GPGGA sentence provides: $GPGGA,hhmmss.ss,lat,NS,lon,EW,fix,sats,hdop,alt,M,geoid_sep,M,,*checksum
    private:

    UART_Controller uart_controller;

    char buffer[85*12];

    std::string timestamp;
    double latitude, longitude, altitude;
    uint8_t fix_quality;
    uint8_t n_satellites;
    double HDOP;
    double VDOP;
    double PDOP;
    double speed_over_ground_in_knots;
    double track_angle_in_degrees;
    std::string date;
    double true_track;
    double magnetic_track;
    double speed_in_Km_per_h;
    
    double convert_to_decimal_degrees(const char* raw_coordinates, const char* direction);

    void parse_GNGGA(char* line);
    void parse_GNGSA(char* line);
    void parse_GNGSV(char* line);
    void parse_GNRMC(char* line);
    void parse_GNVTG(char* line);
    void parse_NMEA(char* line);

    public:

    bool check_for_fix_availability();//returns if there is a fix at all
    uint8_t get_fix_quality();//returns how good the fix is
    double get_latitude();
    double get_longitude();
    double get_altitude();
    uint8_t get_n_satellites();
    double get_HDOP();
    std::string get_timestamp_as_string();
    std::tm get_timestamp_as_UTC();

    void read_data();

    void get_position_covariance_matrix(double flattened_matrix[9]);

    ublox_neo_m8n_uart(uart_inst_t* uart_port, const uint& GPIO_Tx_pin, const uint& GPIO_Rx_pin, const uint& baudrate);
    
};
