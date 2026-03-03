#pragma once

#include <array>
#include <cmath>

#include "hardware_i2c_utility/hardware_i2c_utility.h"

#include <geometry_msgs/msg/vector3.h>
#include <geometry_msgs/msg/quaternion.h>

namespace mpu6050 {

    class First_Order_Low_Pass_Filter {

        public:

        First_Order_Low_Pass_Filter(const double& time_constant);
        geometry_msgs__msg__Vector3 filter(const geometry_msgs__msg__Vector3& data, const double& delta_time);

        private:

        bool initialized;
        double time_constant;
        geometry_msgs__msg__Vector3 last_filtered_data;

    };//First order Low Pass Filter bracket

    //sensitivity for MPU6050, they are taken from the official datasheet
    static constexpr double ANGULAR_VELOCITY_SCALE_250s_RANGE = 131.0;//LSB/(°/s) for ±250°/s range
    static constexpr double ANGULAR_VELOCITY_SCALE_500s_RANGE = 65.5;//LSB/(°/s) for ±500°/s range
    static constexpr double ANGULAR_VELOCITY_SCALE_1000s_RANGE = 32.8;//LSB/(°/s) for ±1000°/s range
    static constexpr double ANGULAR_VELOCITY_SCALE_2000s_RANGE = 16.4;//LSB/(°/s) for ±2000°/s range

    static constexpr double LINEAR_ACCELERATION_SCALE_2g_RANGE = 16384.0;//LSB/g for ±2g range
    static constexpr double LINEAR_ACCELERATION_SCALE_4g_RANGE = 8192.0;//LSB/g for ±4g range
    static constexpr double LINEAR_ACCELERATION_SCALE_8g_RANGE = 4096.0;//LSB/g for ±8g range
    static constexpr double LINEAR_ACCELERATION_SCALE_16g_RANGE = 2048.0;//LSB/g for ±16g range

    class mpu6050_i2c {

        private:
        hardware_i2c_utility::i2c_Controller i2c_controller;
        static constexpr uint8_t device_address = 0x68;

        private:

        static constexpr double GRAVITY = 9.81;//m/s² per g
        static constexpr double PI = 3.14159265359;
        static constexpr double DEGREE_TO_RADIANS = PI / 180.0;

        double LINEAR_ACCELERATION_SCALE;
        double ANGULAR_VELOCITY_SCALE;

        double ANGULAR_VELOCITY_MEAN[3];
        double LINEAR_ACCELERATION_MEAN[3];

        public:
        double ANGULAR_VELOCITY_VARIANCE[3];
        double LINEAR_ACCELERATION_VARIANCE[3];

        private:
        geometry_msgs__msg__Vector3 angular_velocity, linear_acceleration;
        
        double pitch, roll, yaw;
        double ORIENTATION_VARIANCE[3];

        double temperature;

        First_Order_Low_Pass_Filter linear_acceleration_filter;
        First_Order_Low_Pass_Filter angular_velocity_filter;

        public: 

        void reset();
        void set_DLPF_CFG(const uint8_t& strength);

        void set_gyroscope_range_sensitivity(const double& range_sensitivity);
        void set_accelerometer_range_sensitivity(const double& range_sensitivity);

        void read_raw_data(int16_t raw_angular_velocity_data[3], int16_t raw_linear_acceleration_data[3]);
        void read_and_process_data();

        geometry_msgs__msg__Quaternion normalize_quaternion(const geometry_msgs__msg__Quaternion& quaternion);
        geometry_msgs__msg__Quaternion euler_to_quaternion(const double& roll, const double& pitch, const double& yaw);
        geometry_msgs__msg__Quaternion get_orientation_from_complementary_filter(const geometry_msgs__msg__Vector3& processed_angular_velocity_data, const geometry_msgs__msg__Vector3& processed_linear_acceleration_data, const double& delta_time);

        void calibrate(const size_t& n_samples);

        void print_data();

        geometry_msgs__msg__Vector3 get_linear_acceleration() const;
        geometry_msgs__msg__Vector3 get_angular_velocity() const;
        double get_temperature() const;

        mpu6050_i2c(i2c_inst_t* i2c_port, const uint& GPIO_SDA_pin, const uint& GPIO_SDL_pin, const uint& baudrate, const double& gyroscope_range_sensitivity, const double& accelerometer_range_sensitivity, const uint8_t& filtering_strength, const size_t& n_calibration_samples);
        //bi_decl(bi_2pins_with_func(PICO_DEFAULT_I2C_SDA_PIN, PICO_DEFAULT_I2C_SCL_PIN, GPIO_FUNC_I2C));

    };

};