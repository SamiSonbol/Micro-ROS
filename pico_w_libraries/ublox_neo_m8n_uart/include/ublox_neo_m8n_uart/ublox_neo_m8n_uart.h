#pragma once

#include <cstdio>
#include <string.h>
#include <array>
#include <ctime>

#include "hardware_uart_utility/hardware_uart_utility.h"

class ublox_neo_m8n_uart {

    //the $GPGGA sentence provides: $GPGGA,hhmmss.ss,lat,NS,lon,EW,fix,sats,hdop,alt,M,geoid_sep,M,,*checksum
    private:

    hardware_uart_utility::uart_Controller uart_controller;

    char buffer[128];
    size_t buffer_index;

    std::string timestamp;
    double latitude, longitude, altitude;
    uint8_t fix_quality;
    uint8_t n_satellites;
    double HDOP;
    double PDOP;
    double VDOP;
    double speed_over_ground_in_knots;
    double track_angle_in_degrees;
    std::string date;
    double true_track;
    double magnetic_track;
    double speed_in_Km_per_h;
    
    bool validate_nmea_checksum(const char* sentence);
    double convert_to_decimal_degrees(const char* raw_coordinates, const char* direction);

    void parse_if_GNGGA(const char* line);
    void parse_if_GNGSA(const char* line);
    void parse_if_GNGSV(const char* line);
    void parse_if_GNRMC(const char* line);
    void parse_if_GNVTG(const char* line);
    void parse_NMEA(const char* line);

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
