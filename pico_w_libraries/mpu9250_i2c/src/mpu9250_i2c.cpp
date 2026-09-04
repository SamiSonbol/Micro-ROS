#include "mpu9250_i2c/mpu9250_i2c.h"

//sensitivity scale factors for MPU9250, they are taken from the official datasheet
static const double MPU9250::lookup_sensor_sensitivity_scale_factor(const Sensors_Full_Scale_Ranges& sensor_full_scale_range) {

    switch(sensor_full_scale_range) {

        case(Sensors_Full_Scale_Ranges::GYROSCOPE_250s): return 131.0;//LSB/(°/s) for ±250°/s range
        case(Sensors_Full_Scale_Ranges::GYROSCOPE_500s): return 65.5;//LSB/(°/s) for ±500°/s range
        case(Sensors_Full_Scale_Ranges::GYROSCOPE_1000s): return 32.8;//LSB/(°/s) for ±1000°/s range
        case(Sensors_Full_Scale_Ranges::GYROSCOPE_2000s): return 16.4;//LSB/(°/s) for ±2000°/s range

        case(Sensors_Full_Scale_Ranges::ACCELEROMETER_2g): return 16384.0;//LSB/g for ±2g range
        case(Sensors_Full_Scale_Ranges::ACCELEROMETER_4g): return 8192.0;//LSB/g for ±4g range
        case(Sensors_Full_Scale_Ranges::ACCELEROMETER_8g): return 4096.0;//LSB/g for ±8g range
        case(Sensors_Full_Scale_Ranges::ACCELEROMETER_16g): return 2048.0;//LSB/g for ±16g range

        case(Sensors_Full_Scale_Ranges::MAGNETOMETER_4800uT): return 0.6;//LSB/µT for ±4800uT range

        default: { std::cerr << "ERROR: invalid sensor full scale range was inputted"; exit(EXIT_FAILURE); };

    };

};

void MPU9250::MPU9250_I2C::reset() {

    //reset all registers
    uint8_t buf[] = {Register_Address::PWR_MGMT_1, Register_Set::RESET_ALL};
    this->i2c_controller.write_blocking(this->device_address, buf, 2, false);
    sleep_ms(100);//allow device to reset and stabilize

    //disable I2C Master Mode
    buf[0] = Register_Address::USER_CTRL; buf[1] = Register_Set::DISABLE_I2C_MASTER_MODE;
    this->i2c_controller.write_blocking(this->device_address, buf, 2, false);//USER_CTRL: clear I2C master enable
    sleep_ms(5);

    //INT_PIN_CFG = 0x02 (enable I2C bypass)
    buf[0] = Register_Address::INT_PIN_CFG; buf[1] = Register_Set::ENABLE_BYPASS_MODE;
    this->i2c_controller.write_blocking(this->device_address, buf, 2, false);
    sleep_ms(5);

    //we reset the magnetometer by setting the SRST (soft reset) bit to 1 in the register CNTL2 at address 0x0B
    //buf[0] = Register_Address::MAGNETOMETER_CNTL2; buf[1] = Register_Set::MAGNETOMETER_SOFT_RESET; 
    //i2c_controller.write_blocking(this->magnetometer_address, buf, 2, false);
    //sleep_ms(100);

    //we power the magentometer in "continuous measurement mode 2" which is the fastest reading with hghest power consumption; thus,
    //we set the bits MODE2 and MODE1 to 1 in the register CNTL1 at address 0x0A
    buf[0] = Register_Address::MAGNETOMETER_CNTL1; buf[1] = Register_Set::MAGNETOMETER_CONTINUOUS_MEASUREMENT_MODE_2; 
    i2c_controller.write_blocking(this->magnetometer_address, buf, 2, false);
    sleep_ms(5);

    //we read the magnetometer sensitivity adjustement values for xyz from the registers ASAX, ASAY and ASAZ
    //from the addresses 0x10, 0x11 and 0x12 respectively and store them for later use
    //MPU automatically increments the address we read from when we specify in the parameter that we want to read multiple bytes; hence, we read all 3 addresses in one single read call
    uint8_t ASA[3];
    i2c_controller.read_blocking(this->magnetometer_address, &Register_Address::MAGNETOMETER_ASAX, ASA, 3);
    for(size_t i = 0; i < 3; i++) { this->magnetometer_ASA_calibration[i] = ASA[i]; };

};

//filtering strength ranges from 0 (no filtering) to 6(maximum filtering). More filtering means smoother readings but less responsiveness, whilst less filtering means more responsivenes but more noise and jitter
void MPU9250::MPU9250_I2C::set_DLPF_CFG(const uint8_t& strength) {

    bool disable_filter = false;
    uint8_t filter_strength;
    uint8_t buffer[2];
    switch(strength) {

        case 0: filter_strength = Register_Set::DLPF_CFG_0; disable_filter = true; break;
        case 1: filter_strength = Register_Set::DLPF_CFG_1; break;
        case 2: filter_strength = Register_Set::DLPF_CFG_2; break;
        case 3: filter_strength = Register_Set::DLPF_CFG_3; break;
        case 4: filter_strength = Register_Set::DLPF_CFG_4; break;
        case 5: filter_strength = Register_Set::DLPF_CFG_5; break;
        case 6: filter_strength = Register_Set::DLPF_CFG_6; break;
        default: filter_strength = Register_Set::DLPF_CFG_0; disable_filter = true; printf("WARNING: invalid DLPF_CFG was inputted! Filtering strength set to no filtering (value: 0)\n");

    };
    
    //we first read the register we want to modify then toggle only the bits we need; thus we avoid mistakenly overriding anything set before this operation 
    buffer[0] = Register_Address::CONFIG;
    this->i2c_controller.read_blocking(this->device_address, &buffer[0], &buffer[1], 1);
    serial_communication_utility::toggle_bits_on(buffer[1], filter_strength);
    this->i2c_controller.write_blocking(this->device_address, buffer, 2, false);
    sleep_ms(5);

    buffer[0] = Register_Address::ACCEL_CONFIG2;
    this->i2c_controller.read_blocking(this->device_address, &buffer[0], &buffer[1], 1);
    serial_communication_utility::toggle_bits_on(buffer[1], filter_strength);
    this->i2c_controller.write_blocking(this->device_address, buffer, 2, false);
    sleep_ms(5);

    buffer[0] = Register_Address::GYRO_CONFIG;
    this->i2c_controller.read_blocking(this->device_address, &buffer[0], &buffer[1], 1);
    serial_communication_utility::toggle_bits_on(buffer[1], Register_Set::GYROSCOPE_ENABLE_DLPF_CFG);
    if (disable_filter) { serial_communication_utility::toggle_bits_on(buffer[1], Register_Set::GYROSCOPE_DISABLE_DLPF_CFG); };
    this->i2c_controller.write_blocking(this->device_address, buffer, 2, false);
    sleep_ms(5);

    buffer[0] = Register_Address::ACCEL_CONFIG2;
    this->i2c_controller.read_blocking(this->device_address, &buffer[0], &buffer[1], 1);
    serial_communication_utility::toggle_bits_on(buffer[1], Register_Set::ACCELEROMETER_ENABLE_DLPF_CFG);
    if (disable_filter) { serial_communication_utility::toggle_bits_on(buffer[1], Register_Set::ACCELEROMETER_DISABLE_DLPF_CFG); };
    this->i2c_controller.write_blocking(this->device_address, buffer, 2, true); //closing the communication through setting the last parameter to True
    sleep_ms(5);

};

void MPU9250::MPU9250_I2C::set_gyroscope_range(const Sensors_Full_Scale_Ranges& full_scale_range) {

    uint8_t range;
    uint8_t buffer[2];
    switch(full_scale_range) {

        case (Sensors_Full_Scale_Ranges::GYROSCOPE_250s): range = Register_Set::GYROSCOPE_FULL_SCALE_RANGE_250s; break;
        case (Sensors_Full_Scale_Ranges::GYROSCOPE_500s): range = Register_Set::GYROSCOPE_FULL_SCALE_RANGE_500s; break;
        case (Sensors_Full_Scale_Ranges::GYROSCOPE_1000s): range = Register_Set::GYROSCOPE_FULL_SCALE_RANGE_1000s; break;
        case (Sensors_Full_Scale_Ranges::GYROSCOPE_2000s): range = Register_Set::GYROSCOPE_FULL_SCALE_RANGE_2000s; break;
        default: { std::cerr << "ERROR: invalid sensor full scale range was inputted"; exit(EXIT_FAILURE); };
        
    };

    //we first read the register we want to modify then toggle only the bits we need; thus we avoid mistakenly overriding anything set before this operation 
    buffer[0] = Register_Address::GYRO_CONFIG;
    this->i2c_controller.read_blocking(this->device_address, &buffer[0], &buffer[1], 1);
    serial_communication_utility::toggle_bits_on(buffer[1], range);
    this->i2c_controller.write_blocking(this->device_address, buffer, 2, false);
    sleep_ms(5);

};

void MPU9250::MPU9250_I2C::set_accelerometer_range(const Sensors_Full_Scale_Ranges& full_scale_range) {

    uint8_t range;
    uint8_t buffer[2];
    switch(full_scale_range) {

        case (Sensors_Full_Scale_Ranges::ACCELEROMETER_2g): range = Register_Set::ACCELEROMETER_FULL_SCALE_RANGE_2g; break;
        case (Sensors_Full_Scale_Ranges::ACCELEROMETER_4g): range = Register_Set::ACCELEROMETER_FULL_SCALE_RANGE_4g; break;
        case (Sensors_Full_Scale_Ranges::ACCELEROMETER_8g): range = Register_Set::ACCELEROMETER_FULL_SCALE_RANGE_8g; break;
        case (Sensors_Full_Scale_Ranges::ACCELEROMETER_16g): range = Register_Set::ACCELEROMETER_FULL_SCALE_RANGE_16g; break;
        default: { std::cerr << "ERROR: invalid sensor full scale range was inputted"; exit(EXIT_FAILURE); };
        
    };

    //we first read the register we want to modify then toggle only the bits we need; thus we avoid mistakenly overriding anything set before this operation 
    buffer[0] = Register_Address::ACCEL_CONFIG;
    this->i2c_controller.read_blocking(this->device_address, &buffer[0], &buffer[1], 1);
    serial_communication_utility::toggle_bits_on(buffer[1], range);
    this->i2c_controller.write_blocking(this->device_address, buffer, 2, false);
    sleep_ms(5);

};

void MPU9250::MPU9250_I2C::read_raw_data(std::array<int16_t, 3>& angular_velocity_buffer, std::array<int16_t, 3>& linear_acceleration_buffer, std::array<int16_t, 3>& magnetic_field_buffer, int16_t& temperature_buffer) {

    //the gyroscope and accelerometer output addresses are from MSB to LSB and are in 2 parts:
    //first part is bits [15 : 8] while second part is bits [7 : 0] => 2 bytes for each axis => MSB byte followed by LSB byte (big endian)
    //the magnetometer output addresses and parts are organized in the opposite way as in from LSB to MSB (small endian)
    uint8_t buffer[6];

    //start reading acceleration registers from register ACCEL_XOUT_H at 0x3B for 6 bytes 
    //which will then increment and keep reading till address ACCEL_ZOUT_L
    //thus the entire accelerometer output
    this->i2c_controller.read_blocking(this->device_address, &Register_Address::ACCEL_XOUT_H, buffer, 6);
    linear_acceleration_buffer[0] = serial_communication_utility::combine_2_bytes(buffer[0], buffer[1]);
    linear_acceleration_buffer[1] = serial_communication_utility::combine_2_bytes(buffer[2], buffer[3]);
    linear_acceleration_buffer[2] = serial_communication_utility::combine_2_bytes(buffer[4], buffer[5]);

    //start reading gyroscope registers from register GYRO_XOUT_H at 0x43 for 6 bytes 
    //which will then increment and keep reading till address GYRO_ZOUT_L
    //thus the entire gyroscope output
    this->i2c_controller.read_blocking(this->device_address, &Register_Address::GYRO_XOUT_H, buffer, 6);
    angular_velocity_buffer[0] = serial_communication_utility::combine_2_bytes(buffer[0], buffer[1]);
    angular_velocity_buffer[1] = serial_communication_utility::combine_2_bytes(buffer[2], buffer[3]);
    angular_velocity_buffer[2] = serial_communication_utility::combine_2_bytes(buffer[4], buffer[5]);

    //start reading thermometer registers from register TEMP_OUT_H at 0x41 for 2 bytes 
    //which will then increment and keep reading till address TEMP_OUT_L
    //thus the entire temperature output
    this->i2c_controller.read_blocking(this->device_address, &Register_Address::TEMP_OUT_H, buffer, 2);
    temperature_buffer = serial_communication_utility::combine_2_bytes(buffer[0], buffer[1]);

    //start reading magnetometer registers from register MAG_HXL at 0x3H for 6 bytes 
    //which will then increment and keep reading till address MAG_HZH
    //thus the entire magnetometer output
    this->i2c_controller.read_blocking(this->magnetometer_address, &Register_Address::MAG_HXL, buffer, 6);
    magnetic_field_buffer[0] = serial_communication_utility::combine_2_bytes(buffer[1], buffer[0]);
    magnetic_field_buffer[1] = serial_communication_utility::combine_2_bytes(buffer[3], buffer[2]);
    magnetic_field_buffer[2] = serial_communication_utility::combine_2_bytes(buffer[5], buffer[4]);

};
void MPU9250::MPU9250_I2C::read_and_process_data(std::array<double, 3>& angular_velocity_buffer, std::array<double, 3>& linear_acceleration_buffer, std::array<double, 3>& magnetic_field_buffer, double& processed_temperature_buffer) {

    int16_t raw_temperature;
    std::array<int16_t, 3> raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field;  
    this->read_raw_data(raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field, raw_temperature);

    double linear_acceleration_scale = MPU9250::lookup_sensor_sensitivity_scale_factor(this->ACCELEROMETER_FULL_SCALE_RANGE);
    double angular_velocity_scale = MPU9250::lookup_sensor_sensitivity_scale_factor(this->GYROSCOPE_FULL_SCALE_RANGE);
    double magnetic_field_scale = MPU9250::lookup_sensor_sensitivity_scale_factor(MPU9250::Sensors_Full_Scale_Ranges::MAGNETOMETER_4800uT);

    double corrected_linear_acceleration, corrected_angular_velocity, corrected_magnetic_field, magnetic_field_sensitivity_adjustment;
    for (size_t i = 0; i < 3; ++i) {

        //convert raw acceleration to m/s² and remove bias mean based off of calibration
        corrected_linear_acceleration = raw_linear_acceleration[i] - this->LINEAR_ACCELERATION_BIAS_OFFSET[i];
        linear_acceleration_buffer[i] = (corrected_linear_acceleration / linear_acceleration_scale) * MPU9250::GRAVITY;
        //linear_acceleration_buffer[i] -= this->LINEAR_ACCELERATION_MEAN[i]; this is commented out since we shouldnt zero the linear acceleration here if we want to input it in other filters

        //convert raw gyro to rad/s and remove bias mean based off of calibration
        corrected_angular_velocity = raw_angular_velocity[i] - this->ANGULAR_VELOCITY_MEAN[i];
        angular_velocity_buffer[i] = (corrected_angular_velocity / angular_velocity_scale) * MPU9250::DEGREE_TO_RADIANS;

        //applying the ASA factory sensitivity then scaling the value
        corrected_magnetic_field = raw_magnetic_field[i] - this->MAGNETIC_FIELD_HARD_IRON_OFFSET[i];
        magnetic_field_sensitivity_adjustment = ((this->magnetometer_ASA_calibration[i] - 128.0) * 0.5 / 128.0) + 1.0;
        magnetic_field_buffer[i] = corrected_magnetic_field * magnetic_field_sensitivity_adjustment * magnetic_field_scale;

    };

    processed_temperature_buffer = (raw_temperature / 340.0) + 36.53;
    
};
void MPU9250::MPU9250_I2C::calibrate_accelerometer(const size_t& n_samples, const Button::Button_Base& button, const LCD1602::LCD1602_I2C& LCD) {

    //the average of all sampled values on each axis with orientation up or down
    double x_axis_up_mean = 0.0;
    double x_axis_down_mean = 0.0;

    double y_axis_up_mean = 0.0;
    double y_axis_down_mean = 0.0;

    double z_axis_up_mean = 0.0;
    double z_axis_down_mean = 0.0;
    
    size_t n_samples_for_each_axis_orientation = std::max((int)(n_samples / 6), 1);
    
    int16_t raw_temperature;
    std::array<int16_t, 3> raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field;

    LCD.print_with_delay("calibrating Accelerometer", 1000);
    LCD.print("tilt accel +X and click ready");
    button.wait_till_pressed();
    LCD.print("READING... HOLD STILL!");
    //x_axis_up
    for (size_t i = 0; i < n_samples_for_each_axis_orientation; i++) {
        
        this->read_raw_data(raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field, raw_temperature);
        x_axis_up_mean += raw_linear_acceleration[0];
        sleep_ms(5);

    };
    x_axis_up_mean /= n_samples_for_each_axis_orientation;

    LCD.print("tilt accel -X and click ready");
    button.wait_till_pressed();
    LCD.print("READING... HOLD STILL!");
    //x_axis_down
    for (size_t i = 0; i < n_samples_for_each_axis_orientation; i++) {
        
        this->read_raw_data(raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field, raw_temperature);
        x_axis_down_mean += raw_linear_acceleration[0];
        sleep_ms(5);

    };
    x_axis_down_mean /= n_samples_for_each_axis_orientation;

    LCD.print("tilt accel +Y and click ready");
    button.wait_till_pressed();
    LCD.print("READING... HOLD STILL!");
    //y_axis_up
    for (size_t i = 0; i < n_samples_for_each_axis_orientation; i++) {
        
        this->read_raw_data(raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field, raw_temperature);
        y_axis_up_mean += raw_linear_acceleration[1];
        sleep_ms(5);

    };
    y_axis_up_mean /= n_samples_for_each_axis_orientation;

    LCD.print("tilt accel -Y and click ready");
    button.wait_till_pressed();
    LCD.print("READING... HOLD STILL!");
    //y_axis_down
    for (size_t i = 0; i < n_samples_for_each_axis_orientation; i++) {
        
        this->read_raw_data(raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field, raw_temperature);
        y_axis_down_mean += raw_linear_acceleration[1];
        sleep_ms(5);

    };
    y_axis_down_mean /= n_samples_for_each_axis_orientation;

    LCD.print("tilt accel +Z and click ready");
    button.wait_till_pressed();
    LCD.print("READING... HOLD STILL!");
    //z_axis_up
    for (size_t i = 0; i < n_samples_for_each_axis_orientation; i++) {
        
        this->read_raw_data(raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field, raw_temperature);
        z_axis_up_mean += raw_linear_acceleration[2];
        sleep_ms(5);

    };
    z_axis_up_mean /= n_samples_for_each_axis_orientation;

    LCD.print("tilt accel -Z and click ready");
    button.wait_till_pressed();
    LCD.print("READING... HOLD STILL!");
    //z_axis_down
    for (size_t i = 0; i < n_samples_for_each_axis_orientation; i++) {
        
        this->read_raw_data(raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field, raw_temperature);
        z_axis_down_mean += raw_linear_acceleration[2];
        sleep_ms(5);

    };
    z_axis_down_mean /= n_samples_for_each_axis_orientation;

    this->LINEAR_ACCELERATION_BIAS_OFFSET[0] = (x_axis_up_mean + x_axis_down_mean) * 0.5;
    this->LINEAR_ACCELERATION_BIAS_OFFSET[1] = (y_axis_up_mean + y_axis_down_mean) * 0.5;
    this->LINEAR_ACCELERATION_BIAS_OFFSET[2] = (z_axis_up_mean + z_axis_down_mean) * 0.5;

    LCD.print("accelerometer calibrated");

};
void MPU9250::MPU9250_I2C::calibrate(const size_t& n_samples, const Button::Button_Base& button, const LCD1602::LCD1602_I2C& LCD) {

    //we delcare these variables once outisde of the loops to evade having to allocate memory each loop iteration
    int16_t raw_temperature;
    std::array<int16_t, 3> raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field;

    //we need the mean of the squared values inorder to use it later on in variance calculation
    std::array<double, 3> linear_acceleration_mean_squared = {0.0, 0.0, 0.0};
    std::array<double, 3> angular_velocity_mean_squared = {0.0, 0.0, 0.0};
    std::array<double, 3> magnetic_field_mean_squared = {0.0, 0.0, 0.0};

    std::array<double, 3> magnetic_field_min = {1e9, 1e9, 1e9};
    std::array<double, 3> magnetic_field_max = {-1e9, -1e9, -1e9};

    //first pass to calculate bias mean
    for (size_t i = 0; i < n_samples; ++i) {

        this->read_raw_data(raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field, raw_temperature);
        for (size_t j = 0; j < 3; ++j) {

            //convert raw acceleration to m/s²
            this->LINEAR_ACCELERATION_MEAN[j] += (double)raw_linear_acceleration[j];
            linear_acceleration_mean_squared[j] += (double)raw_linear_acceleration[j] * (double)raw_linear_acceleration[j];

            //convert raw gyro to rad/s
            this->ANGULAR_VELOCITY_MEAN[j] += (double)raw_angular_velocity[j];
            angular_velocity_mean_squared[j] += (double)raw_angular_velocity[j] * (double)raw_angular_velocity[j];

            this->MAGNETIC_FIELD_MEAN[j] += (double)raw_magnetic_field[j];
            magnetic_field_mean_squared[j] += (double)raw_magnetic_field[j] * (double)raw_magnetic_field[j];
            magnetic_field_min[j] = std::min((double)raw_magnetic_field[j], magnetic_field_min[j]);
            magnetic_field_max[j] = std::max((double)raw_magnetic_field[j], magnetic_field_max[j]);

        };
        sleep_ms(5);

    };

    for(size_t i = 0; i < 3; ++i) {

        this->MAGNETIC_FIELD_HARD_IRON_OFFSET[i] = (magnetic_field_max[i] + magnetic_field_min[i]) * 0.5;

    };

    for(size_t i = 0; i < 3; ++i) {

        this->LINEAR_ACCELERATION_MEAN[i] /= n_samples;
        linear_acceleration_mean_squared[i] /= n_samples;

        this->ANGULAR_VELOCITY_MEAN[i] /= n_samples;
        angular_velocity_mean_squared[i] /= n_samples;

        this->MAGNETIC_FIELD_MEAN[i] /= n_samples;
        magnetic_field_mean_squared[i] /= n_samples;

    };

    //second pass to calculate variance
    double linear_acceleration_scale = MPU9250::lookup_sensor_sensitivity_scale_factor(this->ACCELEROMETER_FULL_SCALE_RANGE);
    double angular_velocity_scale = MPU9250::lookup_sensor_sensitivity_scale_factor(this->GYROSCOPE_FULL_SCALE_RANGE);
    double magnetic_field_scale = MPU9250::lookup_sensor_sensitivity_scale_factor(MPU9250::Sensors_Full_Scale_Ranges::MAGNETOMETER_4800uT);
    double magnetic_field_sensitivity_adjustment;
    for(size_t i = 0; i < 3; i++) {

        this->LINEAR_ACCELERATION_VARIANCE[i] = linear_acceleration_mean_squared[i] - (this->LINEAR_ACCELERATION_MEAN[i] * this->LINEAR_ACCELERATION_MEAN[i]);
        this->LINEAR_ACCELERATION_VARIANCE[i] = (this->LINEAR_ACCELERATION_VARIANCE[i] * n_samples) / (n_samples - 1);
        this->LINEAR_ACCELERATION_VARIANCE[i] = (this->LINEAR_ACCELERATION_VARIANCE[i] / linear_acceleration_scale) * MPU9250::GRAVITY;

        this->ANGULAR_VELOCITY_VARIANCE[i] = angular_velocity_mean_squared[i] - (this->ANGULAR_VELOCITY_MEAN[i] * this->ANGULAR_VELOCITY_MEAN[i]);
        this->ANGULAR_VELOCITY_VARIANCE[i] = (this->ANGULAR_VELOCITY_VARIANCE[i] * n_samples) / (n_samples - 1);
        this->ANGULAR_VELOCITY_VARIANCE[i] = (this->ANGULAR_VELOCITY_VARIANCE[i] / angular_velocity_scale) * MPU9250::DEGREE_TO_RADIANS;

        this->MAGNETIC_FIELD_VARIANCE[i] = magnetic_field_mean_squared[i] - (this->MAGNETIC_FIELD_MEAN[i] * this->MAGNETIC_FIELD_MEAN[i]);
        this->MAGNETIC_FIELD_VARIANCE[i] = (this->MAGNETIC_FIELD_VARIANCE[i] * n_samples) / (n_samples - 1);
        magnetic_field_sensitivity_adjustment = ((this->magnetometer_ASA_calibration[i] - 128.0) * 0.5 / 128.0) + 1.0;
        this->MAGNETIC_FIELD_VARIANCE[i] = this->MAGNETIC_FIELD_VARIANCE[i] * magnetic_field_sensitivity_adjustment * magnetic_field_scale;

    };

    this->ORIENTATION_VARIANCE[0] = 0.98 * this->ANGULAR_VELOCITY_VARIANCE[0] + 0.2 * this->LINEAR_ACCELERATION_VARIANCE[0];//roll
    this->ORIENTATION_VARIANCE[1] = 0.98 * this->ANGULAR_VELOCITY_VARIANCE[1] + 0.2 * this->LINEAR_ACCELERATION_VARIANCE[1];//pitch
    this->ORIENTATION_VARIANCE[2] = 0.9 * this->ANGULAR_VELOCITY_VARIANCE[2] + 0.1 * this->MAGNETIC_FIELD_VARIANCE[2];//yaw

    this->calibrate_accelerometer(n_samples, button, LCD);

};

std::array<double, 4> MPU9250::MPU9250_I2C::euler_to_normalized_quaternion(const double& roll, const double& pitch, const double& yaw) {

    std::array<double, 4> quaternion;

    double cy = std::cos(yaw * 0.5);
    double sy = std::sin(yaw * 0.5);
    double cp = std::cos(pitch * 0.5);
    double sp = std::sin(pitch * 0.5);
    double cr = std::cos(roll * 0.5);
    double sr = std::sin(roll * 0.5);

    //w, x, y, z
    quaternion[0] = cr * cp * cy + sr * sp * sy;
    quaternion[1] = sr * cp * cy - cr * sp * sy;
    quaternion[2] = cr * sp * cy + sr * cp * sy;
    quaternion[3] = cr * cp * sy - sr * sp * cy;

    double norm = std::sqrt(

        quaternion[1] * quaternion[1] +
        quaternion[2] * quaternion[2] +
        quaternion[3] * quaternion[3] +
        quaternion[0] * quaternion[0]

    );

    for (size_t i = 0; i < 4; ++i) {

        quaternion[i] /= norm;

    };

    return quaternion;

};
std::array<double, 4> MPU9250::MPU9250_I2C::get_orientation_from_complementary_filter(const std::array<double, 3>& processed_angular_velocity_data, const std::array<double, 3>& processed_linear_acceleration_data, const std::array<double, 3>& processed_magnetic_field_data, const double& delta_time) {

    double pitch_acceleration, roll_acceleration;

    double cos_roll = std::cos(this->roll);
    double sin_roll = std::sin(this->roll);

    double cos_pitch = std::cos(this->pitch);
    double sin_pitch = std::sin(this->pitch);

    //approximate total linear acceleration magnitude
    double linear_acceleration_magnitude = std::sqrt(processed_linear_acceleration_data[0] * processed_linear_acceleration_data[0] + processed_linear_acceleration_data[1] * processed_linear_acceleration_data[1] + processed_linear_acceleration_data[2] * processed_linear_acceleration_data[2]);

    //sanity check to ignore garbage acceleration (in m/s²)
    if (linear_acceleration_magnitude > 5.0 && linear_acceleration_magnitude < 25.0) {

        //compute accelerometer-based angles (in radians)
        pitch_acceleration = std::atan2(processed_linear_acceleration_data[1], processed_linear_acceleration_data[2]);
        this->pitch = this->pitch * 0.98 + pitch_acceleration * 0.02;

        roll_acceleration = std::atan2(processed_linear_acceleration_data[0], processed_linear_acceleration_data[2]);
        this->roll = this->roll * 0.98 + roll_acceleration * 0.02;

    };

    float magnetic_field_x = processed_magnetic_field_data[0] * cos_pitch + processed_magnetic_field_data[2] * sin_pitch;
    float magnetic_field_y = processed_magnetic_field_data[0] * sin_roll * sin_pitch + processed_magnetic_field_data[1] * cos_roll - processed_magnetic_field_data[2] * sin_roll * cos_pitch;

    this->yaw = std::atan2(-magnetic_field_y, magnetic_field_x);
    
    if (this->yaw < 0.0) { this->yaw += 2.0 * MPU9250::PI; };

    //create quaternion (no conversion needed, roll, pitch, yaw already in radians)
    return this->euler_to_normalized_quaternion(this->roll, this->pitch, this->yaw);

};

MPU9250::MPU9250_I2C::MPU9250_I2C(const I2C_Controller& i2c_controller, const Sensors_Full_Scale_Ranges& gyroscope_full_scale_range, const Sensors_Full_Scale_Ranges& accelerometer_full_scale_range, const uint8_t& filtering_strength) : 

    i2c_controller(i2c_controller),
    ACCELEROMETER_FULL_SCALE_RANGE(accelerometer_full_scale_range),
    GYROSCOPE_FULL_SCALE_RANGE(gyroscope_full_scale_range),
    pitch(0.0),
    roll(0.0),
    yaw(0.0),
    magnetometer_ASA_calibration({0.0, 0.0, 0.0}),
    ANGULAR_VELOCITY_MEAN({0.0, 0.0, 0.0}),
    LINEAR_ACCELERATION_MEAN({0.0, 0.0, 0.0}),
    LINEAR_ACCELERATION_BIAS_OFFSET({0.0, 0.0, 0.0}),
    MAGNETIC_FIELD_MEAN({0.0, 0.0, 0.0}),
    MAGNETIC_FIELD_HARD_IRON_OFFSET({0.0, 0.0, 0.0}),
    ANGULAR_VELOCITY_VARIANCE({0.0, 0.0, 0.0}),
    LINEAR_ACCELERATION_VARIANCE({0.0, 0.0, 0.0}),
    MAGNETIC_FIELD_VARIANCE({0.0, 0.0, 0.0}),
    ORIENTATION_VARIANCE({0.0, 0.0, 0.0}) {

    this->reset();
    this->set_gyroscope_range(gyroscope_full_scale_range);
    this->set_accelerometer_range(accelerometer_full_scale_range);
    this->set_DLPF_CFG(filtering_strength);
    
    sleep_ms(1000);//1 seconds wait to warm up

};