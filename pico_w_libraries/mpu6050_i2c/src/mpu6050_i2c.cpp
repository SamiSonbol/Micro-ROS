#include "mpu6050_i2c/mpu6050_i2c.h"

mpu6050::First_Order_Low_Pass_Filter::First_Order_Low_Pass_Filter(const double& time_constant) :

   initialized(false),
   time_constant(time_constant) {

   last_filtered_data.x = 0.0; last_filtered_data.y = 0.0; last_filtered_data.z = 0.0;

};

geometry_msgs__msg__Vector3 mpu6050::First_Order_Low_Pass_Filter::filter(const geometry_msgs__msg__Vector3& data, const double& delta_time) {

   if (!this->initialized) {

    this->last_filtered_data = data;
    this->initialized = true;

   } else {

    double filtering_coefficient = this->time_constant / (this->time_constant + delta_time);

    this->last_filtered_data.x = filtering_coefficient * this->last_filtered_data.x + (1.0 - filtering_coefficient) * data.x;
    this->last_filtered_data.y = filtering_coefficient * this->last_filtered_data.y + (1.0 - filtering_coefficient) * data.y;
    this->last_filtered_data.z = filtering_coefficient * this->last_filtered_data.z + (1.0 - filtering_coefficient) * data.z;

   };

   return this->last_filtered_data;

};

void mpu6050::mpu6050_i2c::reset() {

    // Two byte reset. First byte register, second byte data
    // There are a load more options to set up the device in different ways that could be added here
    uint8_t buf[] = {0x6B, 0x80};
    this->i2c_controller.write_blocking(this->device_address, buf, 2, false);
    sleep_ms(100); // Allow device to reset and stabilize

    // Clear sleep mode (0x6B register, 0x00 value)
    buf[1] = 0x00;  // Clear sleep mode by writing 0x00 to the 0x6B register
    this->i2c_controller.write_blocking(this->device_address, buf, 2, false);
    sleep_ms(100); // Allow stabilization after waking up

};

//filtering strength ranges from 0 (no filtering) to 6(maximum filtering). More filtering means smoother readings but less responsiveness, whilst less filtering means more responsivenes but more noise and jitter
void mpu6050::mpu6050_i2c::set_DLPF_CFG(const uint8_t& strength) {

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
    
    this->i2c_controller.write_blocking(this->device_address, buffer, sizeof(buffer));
    sleep_ms(100);

};

//parameter should be one of the following: 1, 2, 3, 4. Each number represents the following range respectively: +-250/s +-500/s +-1000/s +-2000/s
void mpu6050::mpu6050_i2c::set_gyroscope_range_sensitivity(const double& range_sensitivity) {

    const double EPSILON = 1e-6;
    uint8_t buffer[] = {0x1B, 0x00};
        
    if (std::abs(range_sensitivity - mpu6050::ANGULAR_VELOCITY_SCALE_250s_RANGE) < EPSILON) {

        buffer[1] = 0x00 << 3; this->ANGULAR_VELOCITY_SCALE = mpu6050::ANGULAR_VELOCITY_SCALE_250s_RANGE;

    }
    else if (std::abs(range_sensitivity - mpu6050::ANGULAR_VELOCITY_SCALE_500s_RANGE) < EPSILON) {

        buffer[1] = 0x01 << 3; this->ANGULAR_VELOCITY_SCALE = mpu6050::ANGULAR_VELOCITY_SCALE_500s_RANGE;

    }
    else if (std::abs(range_sensitivity - mpu6050::ANGULAR_VELOCITY_SCALE_1000s_RANGE) < EPSILON) {

        buffer[1] = 0x02 << 3; this->ANGULAR_VELOCITY_SCALE = mpu6050::ANGULAR_VELOCITY_SCALE_1000s_RANGE;

    }
    else if (std::abs(range_sensitivity - mpu6050::ANGULAR_VELOCITY_SCALE_2000s_RANGE) < EPSILON) {

        buffer[1] = 0x03 << 3; this->ANGULAR_VELOCITY_SCALE = mpu6050::ANGULAR_VELOCITY_SCALE_2000s_RANGE;

    }
    else {

        printf("Warning: inputed invalid sensitivity range for mpu6050 gyroscope! Lowest range will be used\n");
        this->ANGULAR_VELOCITY_SCALE = mpu6050::ANGULAR_VELOCITY_SCALE_250s_RANGE;
        buffer[1] = 0x00 << 3;

    };   

    this->i2c_controller.write_blocking(this->device_address, buffer, sizeof(buffer));
    sleep_ms(100); //allow device to reset and stabilize

};

//parameter should be one of the following: 1, 2, 3, 4. Each number represents the following range respectively: +-2g +-4g +-8g +-16g
void mpu6050::mpu6050_i2c::set_accelerometer_range_sensitivity(const double& range_sensitivity) {

    const double EPSILON = 1e-6;
    uint8_t buffer[] = {0x1C, 0x00};

    if (std::abs(range_sensitivity - mpu6050::LINEAR_ACCELERATION_SCALE_2g_RANGE) < EPSILON) {

        buffer[1] = 0x00 << 3; this->LINEAR_ACCELERATION_SCALE = mpu6050::LINEAR_ACCELERATION_SCALE_2g_RANGE;

    }
    else if (std::abs(range_sensitivity - mpu6050::LINEAR_ACCELERATION_SCALE_4g_RANGE) < EPSILON) {

        buffer[1] = 0x01 << 3; this->LINEAR_ACCELERATION_SCALE = mpu6050::LINEAR_ACCELERATION_SCALE_4g_RANGE;

    }
    else if (std::abs(range_sensitivity - mpu6050::LINEAR_ACCELERATION_SCALE_8g_RANGE) < EPSILON) {

        buffer[1] = 0x02 << 3; this->LINEAR_ACCELERATION_SCALE = mpu6050::LINEAR_ACCELERATION_SCALE_8g_RANGE;

    }
    else if (std::abs(range_sensitivity - mpu6050::LINEAR_ACCELERATION_SCALE_16g_RANGE) < EPSILON) {

        buffer[1] = 0x03 << 3; this->LINEAR_ACCELERATION_SCALE = mpu6050::LINEAR_ACCELERATION_SCALE_16g_RANGE;

    }
    else {

        printf("Warning: inputed invalid sensitivity range for mpu6050 accelerator! Lowest range will be used\n");
        this->LINEAR_ACCELERATION_SCALE = mpu6050::LINEAR_ACCELERATION_SCALE_2g_RANGE;
        buffer[1] = 0x00 << 3;

    };

    this->i2c_controller.write_blocking(this->device_address, buffer, sizeof(buffer));
    sleep_ms(100); //allow device to reset and stabilize

};

void mpu6050::mpu6050_i2c::read_raw_data(int16_t raw_angular_velocity_data[3], int16_t raw_linear_acceleration_data[3]) {

    // For this particular device, we send the device the register we want to read
    // first, then subsequently read from the device. The register is auto incrementing
    // so we don't need to keep sending the register we want, just the first.

    uint8_t buffer[6];

    // Start reading acceleration registers from register 0x3B for 6 bytes
    uint8_t val = 0x3B;
    this->i2c_controller.read_blocking(this->device_address, &val, buffer, sizeof(buffer));

    for (int i = 0; i < 3; i++) {

        raw_linear_acceleration_data[i] = (buffer[i * 2] << 8 | buffer[(i * 2) + 1]);

    };

    // Now gyro data from reg 0x43 for 6 bytes
    // The register is auto incrementing on each read
    val = 0x43;
    this->i2c_controller.read_blocking(this->device_address, &val, buffer, sizeof(buffer));

    for (int i = 0; i < 3; i++) {

        raw_angular_velocity_data[i] = (buffer[i * 2] << 8 | buffer[(i * 2) + 1]);

    };

    // Now temperature from reg 0x41 for 2 bytes
    // The register is auto incrementing on each read
    val = 0x41;
    this->i2c_controller.read_blocking(this->device_address, &val, buffer, 2);

    this->temperature = (int16_t)(buffer[0] << 8 | buffer[1]);

};
void mpu6050::mpu6050_i2c::read_and_process_data() {

    int16_t raw_angular_velocity[3], raw_linear_acceleration[3];
    this->read_raw_data(raw_angular_velocity, raw_linear_acceleration);

    double scaled_linear_acceleration[3];
    double scaled_angular_velocity[3];
    for (size_t i = 0; i < 3; ++i) {

        //convert raw acceleration to m/s² and remove bias mean based off of calibration
        scaled_linear_acceleration[i] = (raw_linear_acceleration[i] / this->LINEAR_ACCELERATION_SCALE) * this->GRAVITY;
        scaled_linear_acceleration[i] -= this->LINEAR_ACCELERATION_MEAN[i];

        //convert raw gyro to rad/s and remove bias mean based off of calibration
        scaled_angular_velocity[i] = (raw_angular_velocity[i] / this->ANGULAR_VELOCITY_SCALE) * this->DEGREE_TO_RADIANS;
        scaled_angular_velocity[i] -= this->ANGULAR_VELOCITY_MEAN[i];

    };

    if (std::abs(scaled_linear_acceleration[0]) > 100.0) {

        std::cerr << "Invalid acceleration detected!\n";

    };

    this->linear_acceleration.x = scaled_linear_acceleration[0];
    this->linear_acceleration.y = scaled_linear_acceleration[1];
    this->linear_acceleration.z = scaled_linear_acceleration[2];

    this->angular_velocity.x = scaled_angular_velocity[0];
    this->angular_velocity.y = scaled_angular_velocity[1];
    this->angular_velocity.z = scaled_angular_velocity[2];
    
};

geometry_msgs__msg__Quaternion mpu6050::mpu6050_i2c::euler_to_quaternion(const double& roll, const double& pitch, const double& yaw) {

    geometry_msgs__msg__Quaternion quaternion;

    double cy = std::cos(yaw * 0.5);
    double sy = std::sin(yaw * 0.5);
    double cp = std::cos(pitch * 0.5);
    double sp = std::sin(pitch * 0.5);
    double cr = std::cos(roll * 0.5);
    double sr = std::sin(roll * 0.5);

    quaternion.w = cr * cp * cy + sr * sp * sy;
    quaternion.x = sr * cp * cy - cr * sp * sy;
    quaternion.y = cr * sp * cy + sr * cp * sy;
    quaternion.z = cr * cp * sy - sr * sp * cy;

    return quaternion;

};
geometry_msgs__msg__Quaternion mpu6050::mpu6050_i2c::normalize_quaternion(const geometry_msgs__msg__Quaternion& quaternion) {

    double norm = std::sqrt(

        quaternion.x * quaternion.x +
        quaternion.y * quaternion.y +
        quaternion.z * quaternion.z +
        quaternion.w * quaternion.w

    );

    geometry_msgs__msg__Quaternion normalized_quaternion;
    normalized_quaternion.x = quaternion.x / norm;
    normalized_quaternion.y = quaternion.y / norm;
    normalized_quaternion.z = quaternion.z / norm;
    normalized_quaternion.w = quaternion.w / norm;

    return normalized_quaternion;

};
geometry_msgs__msg__Quaternion mpu6050::mpu6050_i2c::get_orientation_from_complementary_filter(const geometry_msgs__msg__Vector3& processed_angular_velocity_data, const geometry_msgs__msg__Vector3& processed_linear_acceleration_data, const double& delta_time) {

    double pitch_acceleration, roll_acceleration;

    // Integrate gyroscope data
    this->pitch += processed_angular_velocity_data.x * delta_time;
    this->roll  -= processed_angular_velocity_data.y * delta_time;
    this->yaw   += processed_angular_velocity_data.z * delta_time;

    // Approximate total linear acceleration magnitude
    double linear_acceleration_magnitude = std::abs(processed_linear_acceleration_data.x) + std::abs(processed_linear_acceleration_data.y) + std::abs(processed_linear_acceleration_data.z);

    // Sanity check to ignore garbage acceleration (in m/s²)
    if (linear_acceleration_magnitude > 5.0 && linear_acceleration_magnitude < 25.0) {

        // Compute accelerometer-based angles (in radians)
        pitch_acceleration = std::atan2(processed_linear_acceleration_data.y, processed_linear_acceleration_data.z);
        this->pitch = this->pitch * 0.98 + pitch_acceleration * 0.02;

        roll_acceleration = std::atan2(processed_linear_acceleration_data.x, processed_linear_acceleration_data.z);
        this->roll = this->roll * 0.98 + roll_acceleration * 0.02;

    };

    //create quaternion (no conversion needed, roll, pitch, yaw already in radians)
    return this->normalize_quaternion(this->euler_to_quaternion(this->roll, this->pitch, this->yaw));

};

void mpu6050::mpu6050_i2c::calibrate(const size_t& n_samples) {

    int16_t raw_angular_velocity[3], raw_linear_acceleration[3];

    double scaled_linear_acceleration_sum[3] = {0.0, 0.0, 0.0};
    double scaled_angular_velocity_sum[3] = {0.0, 0.0, 0.0};

    double linear_acceleration_variance[3] = {0.0, 0.0, 0.0};
    double angular_velocity_variance[3] = {0.0, 0.0, 0.0};

    //first pass to calculate bias mean
    for (size_t i = 0; i < n_samples; ++i) {

        this->read_raw_data(raw_angular_velocity, raw_linear_acceleration);
        for (size_t j = 0; j < 3; ++j) {

            //convert raw acceleration to m/s²
            double scaled_linear_acceleration = (raw_linear_acceleration[j] / this->LINEAR_ACCELERATION_SCALE) * this->GRAVITY;
            scaled_linear_acceleration_sum[j] += scaled_linear_acceleration;

            //convert raw gyro to rad/s
            double scaled_angular_velocity = (raw_angular_velocity[j] / this->ANGULAR_VELOCITY_SCALE) * this->DEGREE_TO_RADIANS;
            scaled_angular_velocity_sum[j] += scaled_angular_velocity;

        };

    };
    for(size_t i = 0; i < 3; ++i) {

        this->LINEAR_ACCELERATION_MEAN[i] = scaled_linear_acceleration_sum[i] / n_samples;
        this->ANGULAR_VELOCITY_MEAN[i] = scaled_angular_velocity_sum[i] / n_samples;

    };

    //second pass to calculate variance (covariance diagonal)
    for (size_t i = 0; i < n_samples; ++i) {

        this->read_raw_data(raw_angular_velocity, raw_linear_acceleration);
        for (size_t j = 0; j < 3; ++j) {

            double linear_acceleration  = (raw_linear_acceleration[j] / this->LINEAR_ACCELERATION_SCALE) * this->GRAVITY;
            double angular_velocity = (raw_angular_velocity[j] / this->ANGULAR_VELOCITY_SCALE) * this->DEGREE_TO_RADIANS;

            //use bias-removed value to compute variance
            double linear_acceleration_difference = linear_acceleration - this->LINEAR_ACCELERATION_MEAN[j];
            double angular_velocity_difference = angular_velocity - this->ANGULAR_VELOCITY_MEAN[j];

            linear_acceleration_variance[j] += linear_acceleration_difference * linear_acceleration_difference;
            angular_velocity_variance[j] += angular_velocity_difference * angular_velocity_difference;

        };

    };
    for (size_t i = 0; i < 3; ++i) {

        this->LINEAR_ACCELERATION_VARIANCE[i] = linear_acceleration_variance[i] / (n_samples - 1);
        this->ANGULAR_VELOCITY_VARIANCE[i] = angular_velocity_variance[i] / (n_samples - 1);

    };

};

void mpu6050::mpu6050_i2c::print_data() {

    // These are the raw numbers from the chip, so will need tweaking to be really useful.
    // See the datasheet for more information
    printf("Acc. X = %3f, Y = %3f, Z = %3f\n", this->linear_acceleration.x, this->linear_acceleration.y, this->linear_acceleration.z);
    printf("Gyro. X = %3f, Y = %3f, Z = %3f\n", this->angular_velocity.x, this->angular_velocity.y, this->angular_velocity.z);
    // Temperature is simple so use the datasheet calculation to get deg C.
    // Note this is chip temperature.
    printf("Temp. = %3f\n", (this->temperature / 340.0) + 36.53);

};

geometry_msgs__msg__Vector3 mpu6050::mpu6050_i2c::get_linear_acceleration() const {

    return this->linear_acceleration;

};
geometry_msgs__msg__Vector3 mpu6050::mpu6050_i2c::get_angular_velocity() const {

    return this->angular_velocity;

};
double mpu6050::mpu6050_i2c::get_temperature() const {

    return this->temperature;

};

mpu6050::mpu6050_i2c::mpu6050_i2c(i2c_inst_t* i2c_port, const uint& GPIO_SDA_pin, const uint& GPIO_SDL_pin, const uint& baudrate, const double& gyroscope_range_sensitivity, const double& accelerometer_range_sensitivity, const uint8_t& filtering_strength, const size_t& n_calibration_samples) : 

    i2c_controller(i2c_port, GPIO_SDA_pin, GPIO_SDL_pin, baudrate),
    pitch(0.0),
    roll(0.0),
    yaw(0.0),
    linear_acceleration_filter(0.5),
    angular_velocity_filter(0.3) {

    this->linear_acceleration.x = 0.0; this->linear_acceleration.y = 0.0; this->linear_acceleration.z = 0.0;
    this->angular_velocity.x = 0.0; this->angular_velocity.y = 0.0; this->angular_velocity.z = 0.0;

    this->reset();
    this->set_gyroscope_range_sensitivity(gyroscope_range_sensitivity);
    this->set_accelerometer_range_sensitivity(accelerometer_range_sensitivity);
    this->set_DLPF_CFG(filtering_strength);
    
    sleep_ms(10 * 1000);//10 seconds wait to warm up so we can calibrate;
    this->calibrate(n_calibration_samples);

};