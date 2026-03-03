#pragma once

#include <array>
#include <cmath>

#include "hardware_i2c_utility/hardware_i2c_utility.h"

namespace mpu9250 {

    static constexpr double GRAVITY = 9.81;//m/s² per g
    static constexpr double PI = 3.14159265359;
    static constexpr double DEGREE_TO_RADIANS = PI / 180.0;

    //sensitivity for MPU6050, they are taken from the official datasheet
    static constexpr double ANGULAR_VELOCITY_SCALE_250s_RANGE = 131.0;//LSB/(°/s) for ±250°/s range
    static constexpr double ANGULAR_VELOCITY_SCALE_500s_RANGE = 65.5;//LSB/(°/s) for ±500°/s range
    static constexpr double ANGULAR_VELOCITY_SCALE_1000s_RANGE = 32.8;//LSB/(°/s) for ±1000°/s range
    static constexpr double ANGULAR_VELOCITY_SCALE_2000s_RANGE = 16.4;//LSB/(°/s) for ±2000°/s range

    static constexpr double LINEAR_ACCELERATION_SCALE_2g_RANGE = 16384.0;//LSB/g for ±2g range
    static constexpr double LINEAR_ACCELERATION_SCALE_4g_RANGE = 8192.0;//LSB/g for ±4g range
    static constexpr double LINEAR_ACCELERATION_SCALE_8g_RANGE = 4096.0;//LSB/g for ±8g range
    static constexpr double LINEAR_ACCELERATION_SCALE_16g_RANGE = 2048.0;//LSB/g for ±16g range

    //the magnetometer in mpu9250 only has 1 mode based off of the data sheet hence one single sensitivity value
    static constexpr double MAGNETIC_FIELD_SCALE_4800s_RANGE = 0.6;//µT per LSB

    class mpu9250_i2c {

        private:
        hardware_i2c_utility::i2c_Controller i2c_controller;
        static constexpr uint8_t device_address = 0x68;//gyro and accelerometer are same as mpu6050
        static constexpr uint8_t magnetometer_address = 0x0C; //AK8963 is the magnetometer

        double LINEAR_ACCELERATION_SCALE;
        double ANGULAR_VELOCITY_SCALE;
        std::array<double, 3> magnetometer_ASA_calibration;

        std::array<double, 3> ANGULAR_VELOCITY_MEAN;
        std::array<double, 3> LINEAR_ACCELERATION_MEAN;
        std::array<double, 3> MAGNETIC_FIELD_MEAN;

        public:
        std::array<double, 3> ANGULAR_VELOCITY_VARIANCE;
        std::array<double, 3> LINEAR_ACCELERATION_VARIANCE;
        std::array<double, 3> MAGNETIC_FIELD_VARIANCE;
        std::array<double, 3> ORIENTATION_VARIANCE;

        private:
        double pitch, roll, yaw;

        public: 

        void reset();
        void set_DLPF_CFG(const uint8_t& strength);

        void set_gyroscope_range_sensitivity(const double& range_sensitivity);
        void set_accelerometer_range_sensitivity(const double& range_sensitivity);

        private:
        void read_raw_data(std::array<int16_t, 3>& angular_velocity_buffer, std::array<int16_t, 3>& linear_acceleration_buffer, std::array<int16_t, 3>& magnetic_field_buffer, int16_t& temperature_buffer);
        
        public:
        void calibrate(const size_t& n_samples);
        void read_and_process_data(std::array<double, 3>& angular_velocity_buffer, std::array<double, 3>& linear_acceleration_buffer, std::array<double, 3>& magnetic_field_buffer, double& temperature_buffer);

        private:
        std::array<double, 4> euler_to_normalized_quaternion(const double& roll, const double& pitch, const double& yaw);
        
        public:
        std::array<double, 4> get_orientation_from_complementary_filter(const std::array<double, 3>& processed_angular_velocity_data, const std::array<double, 3>& processed_linear_acceleration_data, const std::array<double, 3>& processed_magnetic_field_data, const double& delta_time);

        mpu9250_i2c(i2c_inst_t* i2c_port, const uint& GPIO_SDA_pin, const uint& GPIO_SDL_pin, const uint& baudrate, const double& gyroscope_range_sensitivity, const double& accelerometer_range_sensitivity, const uint8_t& filtering_strength, const size_t& n_calibration_samples);

    };

};