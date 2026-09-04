#include "ublox_neo_m8n_uart/ublox_neo_m8n_uart.h"

double ublox_neo_m8n_uart::convert_to_decimal_degrees(const char* raw_coordinates, const char* direction) {

    if (!raw_coordinates || !*raw_coordinates) { return 0.0; };

    double value = std::atof(raw_coordinates);
    int degree = 0;
    double min = 0.0;

    if (strlen(raw_coordinates) > 5) {

        if (value >= 10000) {//longitude (DDDMM.MMMM)

            degree = static_cast<int>(value / 100);
            min = value - degree * 100;

        } else { //latitude (DDMM.MMMM)

            degree = static_cast<int>(value / 100);
            min = value - degree * 100;

        };

    };

    double decimal = degree + (min / 60.0);
    if (*direction == 'S' || *direction == 'W') {

        decimal *= -1;

    };
    return decimal;

};

void ublox_neo_m8n_uart::parse_GNGGA(char* line) {

    //the GNGGA sentence is as follows: $GNGGA,<1>UTC Time,<2>Lat,<3>N/S,<4>Lon,<5>E/W,<6>Fix Quality,<7>Satellites,<8>HDOP,<9>Altitude,...

    char time[16] = {};
    char latitude_buffer[16] = {};
    char latitude_direction = 'N'; //can be north or south, we initialize with any of both values
    char longitude_buffer[16] = {};
    char longitude_direction = 'E'; //can be west or east, we initialize with any of both values
    int parsed_fix_quality = 0;//returns how good the fix is
    int parsed_n_satellites = 0;
    double HDOP_value = 0.0;
    double parsed_altitude = 0.0;

    uint8_t field_index = 0;
    char* token = strtok(line, ",");

    while (token != nullptr) {

        switch (field_index) {

            case 1: { strncpy(time, token, sizeof(time) - 1); break; }
            case 2: { strncpy(latitude_buffer, token, sizeof(latitude_buffer) - 1); break; }
            case 3: { if (token[0]) { latitude_direction = token[0]; }; break; }
            case 4: { strncpy(longitude_buffer, token, sizeof(longitude_buffer) - 1); break; }
            case 5: { if (token[0]) { longitude_direction = token[0]; }; break; }
            case 6: { parsed_fix_quality = std::atoi(token); break; }
            case 7: { parsed_n_satellites = std::atoi(token); break; }
            case 8: { if (token[0]) { HDOP_value = std::atof(token); }; break; }
            case 9: { if (token[0]) { parsed_altitude = std::atof(token); }; break; }

        };

        token = strtok(nullptr, ",");
        field_index++;

    };

    this->fix_quality = parsed_fix_quality;
    if (this->fix_quality >= 1 && this->fix_quality <= 5) {

        this->timestamp = std::string(time);

        this->latitude = this->convert_to_decimal_degrees(latitude_buffer, &latitude_direction);
        this->longitude = this->convert_to_decimal_degrees(longitude_buffer, &longitude_direction);
        this->altitude = parsed_altitude;

        this->HDOP = HDOP_value;

        this->n_satellites = parsed_n_satellites;

    };

};
void ublox_neo_m8n_uart::parse_GNGSA(char* line) {

    //the GNGSA sentence is as follows: $GNGSA,<1>Mode1,<2>Mode2,<3-14>Sat PRNs,...,<15>PDOP,<16>HDOP,<17>VDOP

    char operation_mode = 'M'; //default to Manual. M = Manual, A = Auto
    int fix_mode = 0; //1 = no fix, 2 = 2D, 3 = 3D
    int PRNs_of_used_satellites[12] = {0};
    double PDOP_value = 0.0;
    double HDOP_value = 0.0;
    double VDOP_value = 0.0;

    uint8_t field_index = 0;
    uint8_t prn_index = 0;

    char* token = strtok(line, ",");

    while (token != nullptr) {

        switch (field_index) {

            case 1: { if (token[0]) { operation_mode = token[0]; }; break; };
            case 2: { fix_mode = std::atoi(token); break; };
            case 3 ... 14: {

                if (prn_index < 12 && token[0] != '\0') {

                    PRNs_of_used_satellites[prn_index++] = std::atoi(token);

                } else {

                    prn_index++;

                };

                break;

            };
            case 15: { if (token[0]) { PDOP_value = std::atof(token); }; break; };
            case 16: { if (token[0]) { HDOP_value = std::atof(token); }; break; };
            case 17: { if (token[0]) { VDOP_value = std::atof(token); }; break; };
                
        };

        token = strtok(nullptr, ",");
        field_index++;

    };

    if (fix_mode >= 2) {

        this->PDOP = PDOP_value;
        this->HDOP = HDOP_value;
        this->VDOP = VDOP_value;

        /*if (this->fix_quality == 0 || this->fix_quality > 5) {//if the fix quality that we have from the last sentence was invalid, then we validate it here since parsed_status is valid (A)

            this->fix_quality = 1;//status A is very broad, it might mean a quality ranging from 1 till 4, the safest is to assume its 1 and then get a more precise quality from GNGGA

        };*/

    } else {

        this->fix_quality = 0;

    };

};
void ublox_neo_m8n_uart::parse_GNGSV(char* line) {

    //the GNGSV sentence is as follows: $GNGSV,<1>Total Messages>,<2>Message #>,<3>Satellites in View>,<4-7>PRN, Elevation, Azimuth, SNR,...

    char *token;
    uint8_t field = 0;

    int satellite_idx = 0;
    int total_messages = 0, message_number = 0, satellites_in_view = 0;
    int PRNs[4], elevations[4], azimuths[4], SNRs[4];

    token = strtok(line, ",");
    while (token != NULL) {
        
        switch (field) {

            case 1: { total_messages = std::atoi(token); break; };
            case 2: { message_number = std::atoi(token); break; };
            case 3: { satellites_in_view = std::atoi(token); break; };
            default: {

                if (field >= 4 && field <= 19) {

                    int sub = (field-4) % 4;
                    int sat = (field-4) / 4;

                    if (sat < 4) {

                        int val = (token[0] == 0) ? -1 : std::atoi(token);
                        if (sub == 0) { PRNs[sat] = val; }
                        else if (sub == 1) { elevations[sat] = val; }
                        else if (sub == 2) { azimuths[sat] = val; }
                        else if (sub == 3) { SNRs[sat]  = val; }

                    };

                };

            };

        };

        token = strtok(NULL, ",");
        field++;

    };

};
void ublox_neo_m8n_uart::parse_GNRMC(char* line)  {

    //the GNRMC sentence is as follows: $GNRMC,<1>Time>,<2>Status>,<3>Lat>,<4>N/S>,<5>Lon>,<6>E/W>,<7>Speed>,<8>Track>,<9>Date>,...

    char time[16] = {};
    char parsed_status = 'V';//returns if fix state is valid or not V = invalid, A = Valid
    char latitude_buffer[16] = {};
    char latitude_direction = 'N'; 
    char longitude_buffer[16] = {};
    char longitude_direction = 'E';
    double parsed_speed_over_ground_in_knots = 0.0;
    double parsed_track_angle_in_degrees = 0.0;
    char date_as_ddmmyy[16] = {};

    uint8_t field = 0;
    char* token = strtok(line, ",");
    while (token) {

        switch (field) {

            case 1: { strncpy(time, token, sizeof(time) - 1); break; };
            case 2: { parsed_status = token[0]; break; };
            case 3: { strncpy(latitude_buffer, token, sizeof(latitude_buffer) - 1); break; };
            case 4: { if (token[0]) { latitude_direction = token[0]; }; break; };
            case 5: { strncpy(longitude_buffer, token, sizeof(longitude_buffer) - 1); break; };
            case 6: { if (token[0]) { longitude_direction = token[0]; }; break; };
            case 7: { if (token[0]) { parsed_speed_over_ground_in_knots = atof(token); }; break; };
            case 8: { if (token[0]) { parsed_track_angle_in_degrees = atof(token); }; break; };
            case 9: { strncpy(date_as_ddmmyy, token, sizeof(date_as_ddmmyy) - 1); break; };

        };
        
        token = strtok(NULL, ",");
        field++;

    };

    if (parsed_status == 'A') {

        this->timestamp = std::string(time);

        //GNGGA provides superior positioning than GNRMC; hence, we only take the position from this current sentence if we didnt have a valid fix from the last sentence
        if (this->fix_quality == 0 || this->fix_quality > 5) {//checks if the fix quality that we have from the last sentence was invalid

            this->latitude = this->convert_to_decimal_degrees(latitude_buffer, &latitude_direction);
            this->longitude = this->convert_to_decimal_degrees(longitude_buffer, &longitude_direction);

        };

        this->speed_over_ground_in_knots = parsed_speed_over_ground_in_knots;
        this->track_angle_in_degrees = parsed_track_angle_in_degrees;

        this->date = std::string(date_as_ddmmyy);
        if (this->fix_quality == 0 || this->fix_quality > 5) {//if the fix quality that we have from the last sentence was invalid, then we validate it here since parsed_status is valid (A)

            this->fix_quality = 1;//status A is very broad, it might mean a quality ranging from 1 till 4, the safest is to assume its 1 and then get a more precise quality from GNGGA

        };

    } else {

        this->fix_quality = 0;

    };

};
void ublox_neo_m8n_uart::parse_GNVTG(char* line) {

    //the GNVTG sentence is as follows: $GNVTG,<1>True Track>,T,<2>Magnetic Track>,M,<3>Speed in knots>,N,<4>Speed in km/h>,K

    uint8_t field_index = 0;

    double parsed_true_track = 0.0;
    double parsed_magnetic_track = 0.0;
    double speed_in_knots = 0.0;
    double parsed_speed_in_Km_per_h = 0.0;

    char* token = strtok(line, ",");
    while (token != nullptr) {

        switch (field_index) {

            case 1: { if (strlen(token) > 0) { parsed_true_track = std::atof(token); }; break; }
            case 3: { if (strlen(token) > 0) { parsed_magnetic_track = std::atof(token); }; break; }
            case 5: { if (strlen(token) > 0) { speed_in_knots = std::atof(token); }; break; }
            case 7: { if (strlen(token) > 0) { parsed_speed_in_Km_per_h = std::atof(token); }; break; }

        };

        token = strtok(nullptr, ",");
        field_index++;

    };

    this->true_track = parsed_true_track;
    this->magnetic_track = parsed_magnetic_track;
    this->speed_over_ground_in_knots = speed_in_knots;
    this->speed_in_Km_per_h = parsed_speed_in_Km_per_h;

};
void ublox_neo_m8n_uart::parse_NMEA(char* line) {

    if (strncmp(line, "$GNGGA", 6) == 0) { this->parse_GNGGA(line); }
    else if (strncmp(line, "$GNGSA", 6) == 0) { this->parse_GNGSA(line); }
    else if (strncmp(line, "$GNGSV", 6) == 0) { this->parse_GNGSV(line); }
    else if (strncmp(line, "$GNRMC", 6) == 0) { this->parse_GNRMC(line); }
    else if (strncmp(line, "$GNVTG", 6) == 0) { this->parse_GNVTG(line); };
    
};

bool ublox_neo_m8n_uart::check_for_fix_availability() {

    return this->fix_quality >= 1 && this->fix_quality <= 5;

};
uint8_t ublox_neo_m8n_uart::get_fix_quality() {

    return this->fix_quality;

};
double ublox_neo_m8n_uart::get_latitude() {

    return this->latitude;

};
double ublox_neo_m8n_uart::get_longitude() {

    return this->longitude;

};
double ublox_neo_m8n_uart::get_altitude() {

    return this->altitude;

};
uint8_t ublox_neo_m8n_uart::get_n_satellites() {

    return this->n_satellites;

};
double ublox_neo_m8n_uart::get_HDOP() {

    return this->HDOP;

};
std::string ublox_neo_m8n_uart::get_timestamp_as_string() {

    return this->timestamp;

};
std::tm ublox_neo_m8n_uart::get_timestamp_as_UTC() {

    std::tm gps_time = {};
    gps_time.tm_hour = std::stoi(this->timestamp.substr(0,2));
    gps_time.tm_min  = std::stoi(this->timestamp.substr(2,2));
    gps_time.tm_sec  = std::stoi(this->timestamp.substr(4,2));

    return gps_time;

};

void ublox_neo_m8n_uart::read_data() {

    uint8_t byte = 0;
    size_t buffer_index = 0;
    absolute_time_t timeout_time_stamp = make_timeout_time_ms(1000); //returns a timestamp(in us) which is the current time(in us) plus timeout time(in ms) which is the parameter
    while (true) {
        
        /*
        every second (or someother timeframe depending on the baudrate) we recieve multiple NMEA sentences of unknown size but around max 85 bytes each
        we keep adding said sentences in bytes until our timeout (which should be the same as our refresh rate from the baudrate) has been reached
        we keep adding we hit our timeout or buffer limit.
        */

        //return without doing anything since we timed out. There are no compare or arithmatic operators for absolute_time_t variables thus we have to use their own functions to find the difference and transfrom the result into a comparable integer value
        if(absolute_time_diff_us(get_absolute_time(), timeout_time_stamp) <= 0) { printf("GNSS TIMED OUT\n"); break; }; 

        //add bytes only if available
        if(this->uart_controller.read_byte_non_blocking(byte)) {

            //break loop if buffer is full
            if (buffer_index >= sizeof(this->buffer) - 1) {

                printf("GNSS buffer limit reached!\n");
                break;
                
            };

            this->buffer[buffer_index++] = byte;

        } else { 
            
            sleep_ms(1); 
        
        };
        
    };

    if (buffer_index < 5) { printf("GNSS BUFFER IS TOO SMALL\n"); return; };
    this->buffer[buffer_index] = '\0';
    printf("buffer: %s\n", this->buffer);

    size_t sentence_index = 0;
    char* token = strtok(this->buffer, "\n");
    while (token != nullptr) {

        sentence_index = strlen(token) - 1;
        if (sentence_index < 5) { token = strtok(nullptr, "\n"); continue; }; //skip sentence parsing if too small
        
        /*
        we have to extract the checksum from our sentence and validate it to make sure the sentence is not corrupt.
        the checksum is just a hexadecimal number that is at the end of the NMEA sentence.
        the NMEA sentence at the end looks like: * hex_digit_1 hex_digit_2 \r \n
        and our index is at the \r character => thus we need to go back 2 steps to extract the hex number
        afterwards we terminate the string on the astrisk character so the (* hex_digit_1 hex_digit_2 \r \n) part of our buffer doesnt go into the parsing
        */
        char first_hex_digit = token[sentence_index - 2];
        char second_hex_digit = token[sentence_index - 1];
        uint8_t recieved_checksum = serial_communication_utility::hex_number_as_char_to_uint8(first_hex_digit, second_hex_digit);
        sentence_index -= 3;
        token[sentence_index] = '\0'; 

        //the checksum shouldnt include the first character '$' of the sentence thus we exclude it from the calculation by starting from index 1 instead of 0
        if (this->uart_controller.validate_checksum(token, recieved_checksum, sentence_index, 1)) {
            
            printf("NMEA checksum validation SUCCESS!\n");
            this->parse_NMEA(token);
            
        } else {

            printf("CHECKSUM VALIDATION FAILED!\n"); 

        }; 

        token = strtok(nullptr, "\n");

    };

};

void ublox_neo_m8n_uart::get_position_covariance_matrix(double flattened_matrix[9]) {

    //estimate 4 meters per HDOP unit
    double accuracy_horizontal = this->HDOP * 4.0;
    accuracy_horizontal *= accuracy_horizontal;

    double accuracy_vertical = this->VDOP * 4.0;
    accuracy_vertical *= accuracy_vertical;

    std::fill(flattened_matrix, flattened_matrix + 9, 0.0);
    flattened_matrix[0] = accuracy_horizontal;//x
    flattened_matrix[4] = accuracy_horizontal;//y
    flattened_matrix[8] = accuracy_vertical;//z

};

ublox_neo_m8n_uart::ublox_neo_m8n_uart(uart_inst_t* uart_port, const uint& GPIO_Tx_pin, const uint& GPIO_Rx_pin, const uint& baudrate) :

   uart_controller(uart_port, GPIO_Tx_pin, GPIO_Rx_pin, baudrate),
   fix_quality(0),
   longitude(0.0),
   latitude(0.0),
   altitude(0.0),
   n_satellites(0),
   HDOP(0.0),
   VDOP(0.0),
   PDOP(0.0) {

    //we give the module some time to initialize
    sleep_ms(5000);

    //the first couple of reads ae always garbage so we read them out fom the uart before we start doing anything
    uint8_t byte = 0;
    for (size_t i = 0; i < 256; i++) {

        this->uart_controller.read_byte_non_blocking(byte);

    };

};