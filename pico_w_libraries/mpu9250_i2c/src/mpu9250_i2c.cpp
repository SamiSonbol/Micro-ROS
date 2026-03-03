#include "mpu9250_i2c/mpu9250_i2c.h"

void mpu9250::mpu9250_i2c::reset() {

    //two byte reset. First byte register, second byte data
    uint8_t buf[] = {0x6B, 0x80};
    this->i2c_controller.write(this->device_address, buf, 2, false);
    sleep_ms(100);//allow device to reset and stabilize

    //clear sleep mode (0x6B register, 0x00 value)
    buf[1] = 0x00;//clear sleep mode by writing 0x00 to the 0x6B register
    this->i2c_controller.write(this->device_address, buf, 2, false);
    sleep_ms(100);//allow stabilization after waking up

    //disable I2C Master Mode
    buf[0] = 0x6A; buf[1] = 0x00;
    this->i2c_controller.write(this->device_address, buf, 2, false);//USER_CTRL: clear I2C master enable
    sleep_ms(100);

    //INT_PIN_CFG = 0x02 (enable I2C bypass)
    buf[0] = 0x37; buf[1] = 0x02;
    this->i2c_controller.write(this->device_address, buf, 2, false);
    sleep_ms(100);

    //power down magnetometer
    buf[0] = 0x0A; buf[1] = 0x00;
    i2c_controller.write(this->magnetometer_address, buf, 2, false);
    sleep_ms(100);

    //enter Fuse ROM access mode
    buf[0] = 0x0A; buf[1] = 0x0F;
    i2c_controller.write(this->magnetometer_address, buf, 2, false);
    sleep_ms(100);

    //read ASA calibration registers (0x10–0x12)
    uint8_t reg = 0x10;
    uint8_t ASA[3];
    i2c_controller.read(this->magnetometer_address, &reg, ASA, 3);
    for(size_t i = 0; i < 3; i++) { this->magnetometer_ASA_calibration[i] = ASA[i]; };

    //power down magnetometer again
    buf[0] = 0x0A; buf[1] = 0x00;  
    i2c_controller.write(this->magnetometer_address, buf, 2, false);
    sleep_ms(100);

    //CNTL1: 0x16 = 16-bit + Continuous Mode 2 for magnetometer
    buf[0] = 0x0A; buf[1] = 0x16; 
    i2c_controller.write(this->magnetometer_address, buf, 2, false);
    sleep_ms(100);

};

//filtering strength ranges from 0 (no filtering) to 6(maximum filtering). More filtering means smoother readings but less responsiveness, whilst less filtering means more responsivenes but more noise and jitter
void mpu9250::mpu9250_i2c::set_DLPF_CFG(const uint8_t& strength) {

    uint8_t buffer[] = {0x1A, 0x00};
    switch(strength) {

        case 0: { buffer[1] = 0x00 << 3; break; };
        case 1: { buffer[1] = 0x01 << 3; break; };
        case 2: { buffer[1] = 0x02 << 3; break; };
        case 3: { buffer[1] = 0x03 << 3; break; };
        case 4: { buffer[1] = 0x04 << 3; break; };
        case 5: { buffer[1] = 0x05 << 3; break; };
        case 6: { buffer[1] = 0x06 << 3; break; };
        default: { 
            
            printf("WARNING: invalid DLPF_CFG was inputted! Filtering strength set to low filtering (value: 1)\n");
            buffer[1] = 0x01 << 3;
            break;
        
        };

    };
    
    this->i2c_controller.write(this->device_address, buffer, 2);
    sleep_ms(100);

};

//parameter should be one of the following: 1, 2, 3, 4. Each number represents the following range respectively: +-250/s +-500/s +-1000/s +-2000/s
void mpu9250::mpu9250_i2c::set_gyroscope_range_sensitivity(const double& range_sensitivity) {

    const double EPSILON = 1e-6;
    uint8_t buffer[] = {0x1B, 0x00};
        
    if (std::abs(range_sensitivity - mpu9250::ANGULAR_VELOCITY_SCALE_250s_RANGE) < EPSILON) {

        buffer[1] = 0x00 << 3; this->ANGULAR_VELOCITY_SCALE = mpu9250::ANGULAR_VELOCITY_SCALE_250s_RANGE;

    }
    else if (std::abs(range_sensitivity - mpu9250::ANGULAR_VELOCITY_SCALE_500s_RANGE) < EPSILON) {

        buffer[1] = 0x01 << 3; this->ANGULAR_VELOCITY_SCALE = mpu9250::ANGULAR_VELOCITY_SCALE_500s_RANGE;

    }
    else if (std::abs(range_sensitivity - mpu9250::ANGULAR_VELOCITY_SCALE_1000s_RANGE) < EPSILON) {

        buffer[1] = 0x02 << 3; this->ANGULAR_VELOCITY_SCALE = mpu9250::ANGULAR_VELOCITY_SCALE_1000s_RANGE;

    }
    else if (std::abs(range_sensitivity - mpu9250::ANGULAR_VELOCITY_SCALE_2000s_RANGE) < EPSILON) {

        buffer[1] = 0x03 << 3; this->ANGULAR_VELOCITY_SCALE = mpu9250::ANGULAR_VELOCITY_SCALE_2000s_RANGE;

    }
    else {

        printf("Warning: inputed invalid sensitivity range for mpu9250 gyroscope! Lowest range will be used\n");
        this->ANGULAR_VELOCITY_SCALE = mpu9250::ANGULAR_VELOCITY_SCALE_250s_RANGE;
        buffer[1] = 0x00 << 3;

    };   

    this->i2c_controller.write(this->device_address, buffer, 2);
    sleep_ms(100);//allow device to reset and stabilize

};

//parameter should be one of the following: 1, 2, 3, 4. Each number represents the following range respectively: +-2g +-4g +-8g +-16g
void mpu9250::mpu9250_i2c::set_accelerometer_range_sensitivity(const double& range_sensitivity) {

    const double EPSILON = 1e-6;
    uint8_t buffer[] = {0x1C, 0x00};

    if (std::abs(range_sensitivity - mpu9250::LINEAR_ACCELERATION_SCALE_2g_RANGE) < EPSILON) {

        buffer[1] = 0x00 << 3; this->LINEAR_ACCELERATION_SCALE = mpu9250::LINEAR_ACCELERATION_SCALE_2g_RANGE;

    }
    else if (std::abs(range_sensitivity - mpu9250::LINEAR_ACCELERATION_SCALE_4g_RANGE) < EPSILON) {

        buffer[1] = 0x01 << 3; this->LINEAR_ACCELERATION_SCALE = mpu9250::LINEAR_ACCELERATION_SCALE_4g_RANGE;

    }
    else if (std::abs(range_sensitivity - mpu9250::LINEAR_ACCELERATION_SCALE_8g_RANGE) < EPSILON) {

        buffer[1] = 0x02 << 3; this->LINEAR_ACCELERATION_SCALE = mpu9250::LINEAR_ACCELERATION_SCALE_8g_RANGE;

    }
    else if (std::abs(range_sensitivity - mpu9250::LINEAR_ACCELERATION_SCALE_16g_RANGE) < EPSILON) {

        buffer[1] = 0x03 << 3; this->LINEAR_ACCELERATION_SCALE = mpu9250::LINEAR_ACCELERATION_SCALE_16g_RANGE;

    }
    else {

        printf("Warning: inputed invalid sensitivity range for mpu6050 accelerator! Lowest range will be used\n");
        this->LINEAR_ACCELERATION_SCALE = mpu9250::LINEAR_ACCELERATION_SCALE_2g_RANGE;
        buffer[1] = 0x00 << 3;

    };

    this->i2c_controller.write(this->device_address, buffer, 2);
    sleep_ms(100);//allow device to reset and stabilize

};

void mpu9250::mpu9250_i2c::read_raw_data(std::array<int16_t, 3>& angular_velocity_buffer, std::array<int16_t, 3>& linear_acceleration_buffer, std::array<int16_t, 3>& magnetic_field_buffer, int16_t& temperature_buffer) {

    //for this particular device, we send the device the register we want to read
    //first, then subsequently read from the device. The register is auto incrementing
    //so we don't need to keep sending the register we want, just the first.

    uint8_t buffer[6];

    //start reading acceleration registers from register 0x3B for 6 bytes
    uint8_t val = 0x3B;
    this->i2c_controller.read(this->device_address, &val, buffer, 6);
    for (int i = 0; i < 3; i++) {

        //big endian
        linear_acceleration_buffer[i] = (buffer[i * 2] << 8 | buffer[(i * 2) + 1]);

    };

    //now gyro data from reg 0x43 for 6 bytes
    //the register is auto incrementing on each read
    val = 0x43;
    this->i2c_controller.read(this->device_address, &val, buffer, 6);
    for (int i = 0; i < 3; i++) {

        //big endian
        angular_velocity_buffer[i] = (buffer[i * 2] << 8 | buffer[(i * 2) + 1]);

    };

    //now temperature from reg 0x41 for 2 bytes
    //the register is auto incrementing on each read
    val = 0x41;
    this->i2c_controller.read(this->device_address, &val, buffer, 2);
    temperature_buffer = (int16_t)(buffer[0] << 8 | buffer[1]);

    //now magnetometer data starting from reg 0x02 for 8 bytes (status + x,y,z + overflow) 1byte + 6bytes + 1byte
    uint8_t buffer_magnetometer[8]; 
    val = 0x02;
    this->i2c_controller.read(this->magnetometer_address, &val, buffer_magnetometer, 8);

    if ((!(buffer_magnetometer[0] & 0x01)) || (buffer_magnetometer[7] & 0x08)) {//checks if data is not ready yet or for magnetic sensor overflow
        
        magnetic_field_buffer.fill(0);
        return;

    };

    //combine bytes: AK8963 magnetometer uses little endian (LSB first)
    magnetic_field_buffer[0] = (int16_t)(buffer_magnetometer[1] | (buffer_magnetometer[2] << 8));
    magnetic_field_buffer[1] = (int16_t)(buffer_magnetometer[3] | (buffer_magnetometer[4] << 8));
    magnetic_field_buffer[2] = (int16_t)(buffer_magnetometer[5] | (buffer_magnetometer[6] << 8));

};
void mpu9250::mpu9250_i2c::read_and_process_data(std::array<double, 3>& angular_velocity_buffer, std::array<double, 3>& linear_acceleration_buffer, std::array<double, 3>& magnetic_field_buffer, double& processed_temperature_buffer) {

    int16_t raw_temperature;
    std::array<int16_t, 3> raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field;  
    this->read_raw_data(raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field, raw_temperature);

    for (size_t i = 0; i < 3; ++i) {

        //convert raw acceleration to m/s² and remove bias mean based off of calibration
        linear_acceleration_buffer[i] = (raw_linear_acceleration[i] / this->LINEAR_ACCELERATION_SCALE) * mpu9250::GRAVITY;
        linear_acceleration_buffer[i] -= this->LINEAR_ACCELERATION_MEAN[i];
        if (std::abs(linear_acceleration_buffer[i]) > 100.0) {

            printf("WARNING: invalid extreme linear acceleration detected! linear acceleration set to 100!\n");
            linear_acceleration_buffer[i] = 100.0;

        };


        //convert raw gyro to rad/s and remove bias mean based off of calibration
        angular_velocity_buffer[i] = (raw_angular_velocity[i] / this->ANGULAR_VELOCITY_SCALE) * mpu9250::DEGREE_TO_RADIANS;
        angular_velocity_buffer[i] -= this->ANGULAR_VELOCITY_MEAN[i];

        //applying the ASA factory sensitivity then scaling the value
        magnetic_field_buffer[i] = raw_magnetic_field[i] * ((this->magnetometer_ASA_calibration[i] - 128.0)/256.0 + 1.0) * mpu9250::MAGNETIC_FIELD_SCALE_4800s_RANGE;
        magnetic_field_buffer[i] -= this->MAGNETIC_FIELD_MEAN[i];

    };

    processed_temperature_buffer = (raw_temperature / 340.0) + 36.53;
    
};
void mpu9250::mpu9250_i2c::calibrate(const size_t& n_samples) {

    //we delcare these variables once outisde of the loops to evade having to allocate memory each loop iteration
    int16_t raw_temperature;
    std::array<int16_t, 3> raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field;

    std::array<double, 3> scaled_linear_acceleration_sum = {0.0, 0.0, 0.0};
    std::array<double, 3> scaled_angular_velocity_sum = {0.0, 0.0, 0.0};
    std::array<double, 3> scaled_magnetic_field_sum = {0.0, 0.0, 0.0};

    std::array<double, 3> linear_acceleration_variance = {0.0, 0.0, 0.0};
    std::array<double, 3> angular_velocity_variance = {0.0, 0.0, 0.0};
    std::array<double, 3> magnetic_field_variance = {0.0, 0.0, 0.0};

    double scaled_linear_acceleration, scaled_angular_velocity, scaled_magnetic_field;
    //first pass to calculate bias mean
    for (size_t i = 0; i < n_samples; ++i) {

        this->read_raw_data(raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field, raw_temperature);
        for (size_t j = 0; j < 3; ++j) {

            //convert raw acceleration to m/s²
            scaled_linear_acceleration = (raw_linear_acceleration[j] / this->LINEAR_ACCELERATION_SCALE) * mpu9250::GRAVITY;
            scaled_linear_acceleration_sum[j] += scaled_linear_acceleration;

            //convert raw gyro to rad/s
            scaled_angular_velocity = (raw_angular_velocity[j] / this->ANGULAR_VELOCITY_SCALE) * mpu9250::DEGREE_TO_RADIANS;
            scaled_angular_velocity_sum[j] += scaled_angular_velocity;

            scaled_magnetic_field = raw_magnetic_field[j] * ((this->magnetometer_ASA_calibration[j] - 128)/256.0 + 1.0) * mpu9250::MAGNETIC_FIELD_SCALE_4800s_RANGE;
            scaled_magnetic_field_sum[j] += scaled_magnetic_field;

        };

    };
    for(size_t i = 0; i < 3; ++i) {

        this->LINEAR_ACCELERATION_MEAN[i] = scaled_linear_acceleration_sum[i] / n_samples;
        this->ANGULAR_VELOCITY_MEAN[i] = scaled_angular_velocity_sum[i] / n_samples;
        this->MAGNETIC_FIELD_MEAN[i] = scaled_magnetic_field_sum[i] / n_samples;

    };

    //second pass to calculate variance (covariance diagonal)
    for (size_t i = 0; i < n_samples; ++i) {

        this->read_raw_data(raw_angular_velocity, raw_linear_acceleration, raw_magnetic_field, raw_temperature);
        for (size_t j = 0; j < 3; ++j) {

            scaled_linear_acceleration  = (raw_linear_acceleration[j] / this->LINEAR_ACCELERATION_SCALE) * mpu9250::GRAVITY;
            scaled_angular_velocity = (raw_angular_velocity[j] / this->ANGULAR_VELOCITY_SCALE) * mpu9250::DEGREE_TO_RADIANS;
            scaled_magnetic_field = raw_magnetic_field[j] * ((this->magnetometer_ASA_calibration[j] - 128)/256.0 + 1.0) * mpu9250::MAGNETIC_FIELD_SCALE_4800s_RANGE;

            //use bias-removed value to compute variance
            double linear_acceleration_difference = scaled_linear_acceleration - this->LINEAR_ACCELERATION_MEAN[j];
            double angular_velocity_difference = scaled_angular_velocity - this->ANGULAR_VELOCITY_MEAN[j];
            double magnetic_field_difference = scaled_magnetic_field - this->MAGNETIC_FIELD_MEAN[j];

            linear_acceleration_variance[j] += linear_acceleration_difference * linear_acceleration_difference;
            angular_velocity_variance[j] += angular_velocity_difference * angular_velocity_difference;
            magnetic_field_variance[j] += magnetic_field_difference * magnetic_field_difference;

        };

    };
    for (size_t i = 0; i < 3; ++i) {

        this->LINEAR_ACCELERATION_VARIANCE[i] = linear_acceleration_variance[i] / (n_samples - 1);
        this->ANGULAR_VELOCITY_VARIANCE[i] = angular_velocity_variance[i] / (n_samples - 1);
        this->MAGNETIC_FIELD_VARIANCE[i] = magnetic_field_variance[i] / (n_samples - 1);

    };

    this->ORIENTATION_VARIANCE[0] = 0.98 * this->ANGULAR_VELOCITY_VARIANCE[0] + 0.2 * this->LINEAR_ACCELERATION_VARIANCE[0];//roll
    this->ORIENTATION_VARIANCE[1] = 0.98 * this->ANGULAR_VELOCITY_VARIANCE[1] + 0.2 * this->LINEAR_ACCELERATION_VARIANCE[1];//pitch
    this->ORIENTATION_VARIANCE[2] = 0.9 * this->ANGULAR_VELOCITY_VARIANCE[2] + 0.1 * this->MAGNETIC_FIELD_VARIANCE[2];//yaw

};

std::array<double, 4> mpu9250::mpu9250_i2c::euler_to_normalized_quaternion(const double& roll, const double& pitch, const double& yaw) {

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

        quaternion[i] = quaternion[i] / norm;

    };

    return quaternion;

};
std::array<double, 4> mpu9250::mpu9250_i2c::get_orientation_from_complementary_filter(const std::array<double, 3>& processed_angular_velocity_data, const std::array<double, 3>& processed_linear_acceleration_data, const std::array<double, 3>& processed_magnetic_field_data, const double& delta_time) {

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
    
    if (this->yaw < 0.0) { this->yaw += 2.0 * mpu9250::PI; };

    //create quaternion (no conversion needed, roll, pitch, yaw already in radians)
    return this->euler_to_normalized_quaternion(this->roll, this->pitch, this->yaw);

};

mpu9250::mpu9250_i2c::mpu9250_i2c(i2c_inst_t* i2c_port, const uint& GPIO_SDA_pin, const uint& GPIO_SDL_pin, const uint& baudrate, const double& gyroscope_range_sensitivity, const double& accelerometer_range_sensitivity, const uint8_t& filtering_strength, const size_t& n_calibration_samples) : 

    i2c_controller(i2c_port, GPIO_SDA_pin, GPIO_SDL_pin, baudrate),
    pitch(0.0),
    roll(0.0),
    yaw(0.0),
    magnetometer_ASA_calibration({0.0, 0.0, 0.0}),
    ANGULAR_VELOCITY_MEAN({0.0, 0.0, 0.0}),
    LINEAR_ACCELERATION_MEAN({0.0, 0.0, 0.0}),
    MAGNETIC_FIELD_MEAN({0.0, 0.0, 0.0}),
    ANGULAR_VELOCITY_VARIANCE({0.0, 0.0, 0.0}),
    LINEAR_ACCELERATION_VARIANCE({0.0, 0.0, 0.0}),
    MAGNETIC_FIELD_VARIANCE({0.0, 0.0, 0.0}),
    ORIENTATION_VARIANCE({0.0, 0.0, 0.0}) {

    this->reset();
    this->set_gyroscope_range_sensitivity(gyroscope_range_sensitivity);
    this->set_accelerometer_range_sensitivity(accelerometer_range_sensitivity);
    this->set_DLPF_CFG(filtering_strength);
    
    sleep_ms(1000);//1 seconds wait to warm up so we can calibrate;
    this->calibrate(n_calibration_samples);

};