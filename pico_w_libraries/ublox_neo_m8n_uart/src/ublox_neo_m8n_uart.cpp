#include "ublox_neo_m8n_uart/ublox_neo_m8n_uart.h"

bool ublox_neo_m8n_uart::validate_nmea_checksum(const char* sentence) {

    //find the asterisk
    const char* asterisk = strrchr(sentence, '*');
    if (!asterisk || strlen(asterisk) < 3) { return false; };

    //compute XOR of all chars between '$' and '*' (exclusive)
    uint8_t cs = 0;
    for (const char* p = sentence + 1; p < asterisk; ++p) {

        cs ^= *p;

    };

    //parse the two hex digits after '*'
    unsigned int sent_cs;
    if (sscanf(asterisk + 1, "%2X", &sent_cs) != 1) { return false; };

    return cs == sent_cs;

};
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

void ublox_neo_m8n_uart::parse_if_GNGGA(const char* line) {

    //the GNGGA sentence is as follows: $GNGGA,<1>UTC Time,<2>Lat,<3>N/S,<4>Lon,<5>E/W,<6>Fix Quality,<7>Satellites,<8>HDOP,<9>Altitude,...
    if (strncmp(line, "$GNGGA", 6) != 0) return;

    char buffer[128];
    strncpy(buffer, line, sizeof(buffer));
    buffer[sizeof(buffer) - 1] = '\0';//null-terminate for safety

    char time[16] = {};
    char latitude_buffer[16] = {};
    char latitude_direction = 'N'; 
    char longitude_buffer[16] = {};
    char longitude_direction = 'E';
    int parsed_fix_quality = 0;//returns how good the fix is
    int parsed_n_satellites = 0;
    double HDOP_value = 0.0;
    double parsed_altitude = 0.0;

    uint8_t field_index = 0;
    char* token = strtok(buffer, ",");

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
        ++field_index;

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
void ublox_neo_m8n_uart::parse_if_GNGSA(const char* line) {

    //the GNGSA sentence is as follows: $GNGSA,<1>Mode1,<2>Mode2,<3-14>Sat PRNs,...,<15>PDOP,<16>HDOP,<17>VDOP

    if (strncmp(line, "$GNGSA", 6) != 0) return;

    char buffer[128];
    strncpy(buffer, line, sizeof(buffer));
    buffer[sizeof(buffer) - 1] = '\0'; //null-terminate for safety

    char operation_mode = 'M'; //default to Manual. M = Manual, A = Auto
    int fix_mode = 0; //1 = no fix, 2 = 2D, 3 = 3D
    int PRNs_of_used_satellites[12] = {0};
    double PDOP_value = 0.0;
    double HDOP_value = 0.0;
    double VDOP_value = 0.0;

    uint8_t field_index = 0;
    uint8_t prn_index = 0;

    char* token = strtok(buffer, ",");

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
void ublox_neo_m8n_uart::parse_if_GNGSV(const char* line) {

    //the GNGSV sentence is as follows: $GNGSV,<1>Total Messages>,<2>Message #>,<3>Satellites in View>,<4-7>PRN, Elevation, Azimuth, SNR,...

    if (strncmp(line, "$GNGSV", 6) != 0) return;

    char copy[128];
    strncpy(copy, line, sizeof(copy));
    copy[sizeof(copy) - 1] = 0;

    char *token;
    uint8_t field = 0;

    int satellite_idx = 0;
    int total_messages = 0, message_number = 0, satellites_in_view = 0;
    int PRNs[4], elevations[4], azimuths[4], SNRs[4];

    token = strtok(copy, ",");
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
void ublox_neo_m8n_uart::parse_if_GNRMC(const char* line)  {

    //the GNRMC sentence is as follows: $GNRMC,<1>Time>,<2>Status>,<3>Lat>,<4>N/S>,<5>Lon>,<6>E/W>,<7>Speed>,<8>Track>,<9>Date>,...

    if (strncmp(line, "$GNRMC", 6) != 0) return;

    char copy[128];
    strncpy(copy, line, sizeof(copy));
    copy[sizeof(copy)-1] = 0;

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
    char* token = strtok(copy, ",");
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
void ublox_neo_m8n_uart::parse_if_GNVTG(const char* line) {

    //the GNVTG sentence is as follows: $GNVTG,<1>True Track>,T,<2>Magnetic Track>,M,<3>Speed in knots>,N,<4>Speed in km/h>,K

    if (strncmp(line, "$GNVTG", 6) != 0) { return; };

    char buffer[128];
    strncpy(buffer, line, sizeof(buffer));
    buffer[sizeof(buffer) - 1] = '\0';//null-terminate for safety

    char* token = strtok(buffer, ",");
    uint8_t field_index = 0;

    double parsed_true_track = 0.0;
    double parsed_magnetic_track = 0.0;
    double speed_in_knots = 0.0;
    double parsed_speed_in_Km_per_h = 0.0;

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
void ublox_neo_m8n_uart::parse_NMEA(const char* line) {

    this->parse_if_GNGSA(line);
    this->parse_if_GNGSV(line);
    this->parse_if_GNVTG(line);
    this->parse_if_GNRMC(line);
    this->parse_if_GNGGA(line);//GNGGA has to be after GNRMC since both set the fix_qualit, long, lat, alt  but GNGGA is more precise than its counterpart, so we keep it at the edn to override into more precise values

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

    unsigned char byte;//unsigned char is same size as uint8_t which read_byte_non_blocking needs as parameter type
    while (this->uart_controller.read_byte_non_blocking(byte)) {

        if (byte == '$') {

            //start of a new sentence => reset buffer
            this->buffer_index = 0;
            this->buffer[this->buffer_index++] = byte;

        } else if (byte == '\n') {

            //end of sentence => terminate and parse
            this->buffer[this->buffer_index] = '\0';
            if(strncmp(this->buffer, "$GN", 3) == 0) {
                
                printf("%s", this->buffer);
                if (this->validate_nmea_checksum(this->buffer)) {//filtering messages so we only parse and use GNXXX messages
                
                    //printf("NMEA checksum validation SUCCESS!\n");
                    this->parse_NMEA(this->buffer); 
                    //printf("%s\n", this->buffer);
            
                } else {

                    //printf("WARNING: NMEA checksum validation FAILED!\n");

                };
                
            };
            
            this->buffer_index = 0;

        } else if (byte != '\r') {

            //regular byte => store if space remains
            if (this->buffer_index < sizeof(this->buffer) - 1) {

                this->buffer[this->buffer_index++] = byte;

            };

        };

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
   buffer_index(0),
   fix_quality(0),
   longitude(0.0),
   latitude(0.0),
   altitude(0.0),
   n_satellites(0),
   HDOP(0.0),
   VDOP(0.0),
   PDOP(0.0) {

};