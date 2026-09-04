#pragma once

#include <array>
#include <cmath>

#include "i2c_controller/i2c_controller.h"
#include "serial_communication_utility/serial_communication_utility.h"
#include "button/button.h"
#include "lcd1602_i2c/lcd1602_i2c.h"

namespace MPU9250 {

    static constexpr double GRAVITY = 9.81;//m/s² per g
    static constexpr double PI = 3.14159265359;
    static constexpr double DEGREE_TO_RADIANS = PI / 180.0; //degree to radian = pi / 180

    //these address names and values are from the official MPU9250 Register Map (some names are modified a tiny bit for clarity)
    namespace Register_Address {

        static constexpr uint8_t PWR_MGMT_1 = 0x6B;
        static constexpr uint8_t USER_CTRL = 0x6A;
        static constexpr uint8_t INT_PIN_CFG = 0x37;

        static constexpr uint8_t CONFIG = 0x1A;
        static constexpr uint8_t GYRO_CONFIG = 0x1B;
        static constexpr uint8_t ACCEL_CONFIG = 0x1C;
        static constexpr uint8_t ACCEL_CONFIG2 = 0x1D;

        static constexpr uint8_t MAGNETOMETER_CNTL1 = 0x0A;
        static constexpr uint8_t MAGNETOMETER_CNTL2 = 0x0B;
        static constexpr uint8_t MAGNETOMETER_ASAX = 0x10;

        static constexpr uint8_t ACCEL_XOUT_H = 0x3B;
        static constexpr uint8_t ACCEL_XOUT_L = 0x3C;
        static constexpr uint8_t ACCEL_YOUT_H = 0x3D;
        static constexpr uint8_t ACCEL_YOUT_L = 0x3E;
        static constexpr uint8_t ACCEL_ZOUT_H = 0x3F;
        static constexpr uint8_t ACCEL_ZOUT_L = 0x40;

        static constexpr uint8_t TEMP_OUT_H = 0x41;
        static constexpr uint8_t TEMP_OUT_L = 0x42;

        static constexpr uint8_t GYRO_XOUT_H = 0x43;
        static constexpr uint8_t GYRO_XOUT_L = 0x44;
        static constexpr uint8_t GYRO_YOUT_H = 0x45;
        static constexpr uint8_t GYRO_YOUT_L = 0x46;
        static constexpr uint8_t GYRO_ZOUT_H = 0x47;
        static constexpr uint8_t GYRO_ZOUT_L = 0x48;

        static constexpr uint8_t MAG_HXL = 0x03;
        static constexpr uint8_t MAG_HXH = 0x04;
        static constexpr uint8_t MAG_HYL = 0x05;
        static constexpr uint8_t MAG_HYH = 0x06;
        static constexpr uint8_t MAG_HZL = 0x07;
        static constexpr uint8_t MAG_HZH = 0x08;

    };

    //these values are based off the info in the official MPU9250 Register Map. 
    //VIMP these values represent what their respective bits should be and not what the entire byte should be
    namespace Register_Set {

        //resetting all registers by setting the reset bit (in the register map written as H_RESET) in the register PWR_MGMT_1
        static constexpr uint8_t RESET_ALL = 0b10000000;

        //disable I2C master mode for the mpu so the pico can control the magentometer without interference
        //thus we turn off bit 5 (in the register map written as I2C_MST_EN) in register USER_CTRL
        static constexpr uint8_t DISABLE_I2C_MASTER_MODE = 0b00000000;

        //enable bypass mode by enabling bit 1 (in the register map written as BYPASS_EN) in register INT_PIN_CFG
        static constexpr uint8_t ENABLE_BYPASS_MODE = 0b00000010;

        /*digital low pass filter strength for gyroscope and temp readings (in the register map written as DLPF_CFG in the register CONFIG) 
        and
        digital low pass filter strength for accelerometer readings (in the register map written as A_DLPFCFG in the register ACCEL_CONFIG2)
        are both the first 3 LSBits in their respective registers and take the same values ranging from 0 till 7
        => we use the same variable pool for them */
        static constexpr uint8_t DLPF_CFG_0 = 0b00000000;
        static constexpr uint8_t DLPF_CFG_1 = 0b00000001;
        static constexpr uint8_t DLPF_CFG_2 = 0b00000010;
        static constexpr uint8_t DLPF_CFG_3 = 0b00000011;
        static constexpr uint8_t DLPF_CFG_4 = 0b00000100;
        static constexpr uint8_t DLPF_CFG_5 = 0b00000101;
        static constexpr uint8_t DLPF_CFG_6 = 0b00000110;
        static constexpr uint8_t DLPF_CFG_7 = 0b00000111;

        /*enabling or disabling the DLPF on the gyroscope (in the register map written as FCHOICE_B) 
        is the first 2 LSBits in the register GYRO_CONFIG */
        static constexpr uint8_t GYROSCOPE_ENABLE_DLPF_CFG = 0b00000000;
        static constexpr uint8_t GYROSCOPE_DISABLE_DLPF_CFG = 0b00000011;

        /*enabling or disabling the DLPF on the accelerometer (in the register map written as ACCEL_FCHOICE_B) 
        is the 4th LSB in the register ACCEL_CONFIG2 */
        static constexpr uint8_t ACCELEROMETER_ENABLE_DLPF_CFG = 0b00000000;
        static constexpr uint8_t ACCELEROMETER_DISABLE_DLPF_CFG = 0b00001000;

        //setting the full scale range of the gyroscope by setting the bits 4:3 (in the register map written as GYRO_FS_SEL) in the register GYRO_CONFIG
        static constexpr uint8_t GYROSCOPE_FULL_SCALE_RANGE_250s = 0b00000000;
        static constexpr uint8_t GYROSCOPE_FULL_SCALE_RANGE_500s = 0b00001000;
        static constexpr uint8_t GYROSCOPE_FULL_SCALE_RANGE_1000s = 0b00010000;
        static constexpr uint8_t GYROSCOPE_FULL_SCALE_RANGE_2000s = 0b00011000;

        //setting the full scale range of the accelerometer by setting the bits 4:3 (in the register map written as ACCEL_FS_SEL) in the register ACCEL_CONFIG
        static constexpr uint8_t ACCELEROMETER_FULL_SCALE_RANGE_2g = 0b00000000;
        static constexpr uint8_t ACCELEROMETER_FULL_SCALE_RANGE_4g = 0b00001000;
        static constexpr uint8_t ACCELEROMETER_FULL_SCALE_RANGE_8g = 0b00010000;
        static constexpr uint8_t ACCELEROMETER_FULL_SCALE_RANGE_16g = 0b00011000;

        /*magnetometer soft reset (in the register map written as SRST) 
        is the LSB in the magnetometer register CNTL2 */
        static constexpr uint8_t MAGNETOMETER_SOFT_RESET = 0b00000001;
        
        //magnetometer operating mode is the first 4 LSBits in the magnetometer register CNTL1
        static constexpr uint8_t MAGNETOMETER_POWER_DOWN_MODE = 0b00000000;
        static constexpr uint8_t MAGNETOMETER_SINGLE_MEASUREMENT_MODE = 0b00000001;
        static constexpr uint8_t MAGNETOMETER_CONTINUOUS_MEASUREMENT_MODE_1 = 0b00000010;
        static constexpr uint8_t MAGNETOMETER_CONTINUOUS_MEASUREMENT_MODE_2 = 0b00000110;
        static constexpr uint8_t MAGNETOMETER_EXTERNAL_TRIGGER_MEASUREMENT_MODE = 0b00000100;
        static constexpr uint8_t MAGNETOMETER_SELF_TEST_MODE = 0b00001000;
        static constexpr uint8_t MAGNETOMETER_FUSE_ROM_ACCESS_MODE = 0b00001111;

    };

    //full scale range for MPU9250, they are taken from the official datasheet
    enum class Sensors_Full_Scale_Ranges {

        GYROSCOPE_250s,
        GYROSCOPE_500s,
        GYROSCOPE_1000s,
        GYROSCOPE_2000s,

        ACCELEROMETER_2g,
        ACCELEROMETER_4g,
        ACCELEROMETER_8g,
        ACCELEROMETER_16g,

        MAGNETOMETER_4800uT

    };

    //sensitivity scale factors for MPU9250, they are taken from the official datasheet
    static const double lookup_sensor_sensitivity_scale_factor(const Sensors_Full_Scale_Ranges& sensor_full_scale_range);

    class MPU9250_I2C {

        private:
        const I2C_Controller& i2c_controller;
        static constexpr uint8_t device_address = 0x68;//gyro and accelerometer are same as mpu6050
        static constexpr uint8_t magnetometer_address = 0x0C; //AK8963 is the magnetometer

        public:
        //baudrate for I2C communication in Hz. The data sheet specifies only these 2 possible values
        static constexpr uint standard_mode_baudrate = 100000;
        static constexpr uint fast_mode_baudrate = 400000;

        private:
        Sensors_Full_Scale_Ranges ACCELEROMETER_FULL_SCALE_RANGE;
        Sensors_Full_Scale_Ranges GYROSCOPE_FULL_SCALE_RANGE;
        std::array<double, 3> magnetometer_ASA_calibration;

        std::array<double, 3> ANGULAR_VELOCITY_MEAN;
        std::array<double, 3> LINEAR_ACCELERATION_MEAN;
        std::array<double, 3> LINEAR_ACCELERATION_BIAS_OFFSET;
        std::array<double, 3> MAGNETIC_FIELD_MEAN;
        std::array<double, 3> MAGNETIC_FIELD_HARD_IRON_OFFSET;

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

        void set_gyroscope_range(const Sensors_Full_Scale_Ranges& full_scale_range);
        void set_accelerometer_range(const Sensors_Full_Scale_Ranges& full_scale_range);

        private:
        void read_raw_data(std::array<int16_t, 3>& angular_velocity_buffer, std::array<int16_t, 3>& linear_acceleration_buffer, std::array<int16_t, 3>& magnetic_field_buffer, int16_t& temperature_buffer);
        void calibrate_accelerometer(const size_t& n_samples, const Button::Button_Base& button, const LCD1602::LCD1602_I2C& LCD);

        public:
        void calibrate(const size_t& n_samples, const Button::Button_Base& button, const LCD1602::LCD1602_I2C& LCD);
        void read_and_process_data(std::array<double, 3>& angular_velocity_buffer, std::array<double, 3>& linear_acceleration_buffer, std::array<double, 3>& magnetic_field_buffer, double& temperature_buffer);

        private:
        std::array<double, 4> euler_to_normalized_quaternion(const double& roll, const double& pitch, const double& yaw);
        
        public:
        std::array<double, 4> get_orientation_from_complementary_filter(const std::array<double, 3>& processed_angular_velocity_data, const std::array<double, 3>& processed_linear_acceleration_data, const std::array<double, 3>& processed_magnetic_field_data, const double& delta_time);

        MPU9250_I2C(const I2C_Controller& i2c_controller, const Sensors_Full_Scale_Ranges& gyroscope_full_scale_range, const Sensors_Full_Scale_Ranges& accelerometer_full_scale_range, const uint8_t& filtering_strength);

    };

};