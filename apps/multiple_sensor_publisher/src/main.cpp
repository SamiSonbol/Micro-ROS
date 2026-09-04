#include <stdio.h>
#include <cstdio>  
#include <memory>
#include <array>
#include <float.h>

#include <pico/stdlib.h>

#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <rclc/timer.h>
#include <rmw_microros/rmw_microros.h>

#include <sensor_msgs/msg/imu.h>
#include <sensor_msgs/msg/magnetic_field.h>
#include <nav_msgs/msg/odometry.h>
#include <sensor_msgs/msg/nav_sat_fix.h>

#include "pico_uart_transports/pico_uart_transports.h"
#include "pico_w_udp_transports/pico_w_udp_transports.h"
#include "wifi_chip_controller/wifi_chip_controller.h"

#include "micro_ros_utility/micro_ros_utility.h"
#include "wifi_chip_controller/wifi_chip_controller.h"
#include "i2c_controller/i2c_controller.h"
#include "lcd1602_i2c/lcd1602_i2c.h"
#include "mpu9250_i2c/mpu9250_i2c.h"
#include "ublox_neo_m8n_uart/ublox_neo_m8n_uart.h"
#include "button/button.h"
#include "math/math.h"

std::shared_ptr<micro_ros_utility::Micro_ROS_Controller> enviroment_controller;
std::shared_ptr<LCD1602::LCD1602_I2C> LCD;

std::shared_ptr<MPU9250::MPU9250_I2C> IMU;
sensor_msgs__msg__Imu imu_message;
sensor_msgs__msg__MagneticField imu_magnetometer_message;
std::shared_ptr<micro_ros_utility::Publisher> imu_publisher;
std::shared_ptr<micro_ros_utility::Publisher> imu_magnetometer_publisher;
void imu_callback(rcl_timer_t* timer, int64_t last_call_time_ns) { 

    builtin_interfaces__msg__Time current_time = enviroment_controller->get_current_time();
    double delta_time = enviroment_controller->get_delta_time_in_seconds(current_time, last_call_time_ns);

    double temperature;
    std::array<double, 3> angular_velocity, linear_acceleration, magnetic_field;
    IMU->read_and_process_data(angular_velocity, linear_acceleration, magnetic_field, temperature);
    //std::array<double, 4> orientation = IMU->get_orientation_from_complementary_filter(angular_velocity, linear_acceleration, magnetic_field, delta_time);

    micro_ros_utility::assign_array_to_vector(angular_velocity, imu_message.angular_velocity);
    micro_ros_utility::assign_array_to_vector(linear_acceleration, imu_message.linear_acceleration);
    //micro_ros_utility::assign_array_to_quaternion_wxyz(orientation, imu_message.orientation);
    micro_ros_utility::assign_array_to_vector(magnetic_field, imu_magnetometer_message.magnetic_field);

    imu_message.header.stamp.sec = current_time.sec;
    imu_message.header.stamp.nanosec = current_time.nanosec;

    imu_magnetometer_message.header.stamp.sec = current_time.sec;
    imu_magnetometer_message.header.stamp.nanosec = current_time.nanosec;

    imu_publisher->publish<sensor_msgs__msg__Imu>(imu_message);
    imu_magnetometer_publisher->publish<sensor_msgs__msg__MagneticField>(imu_magnetometer_message);

};

nav_msgs__msg__Odometry odometry_message;
std::shared_ptr<micro_ros_utility::Publisher> odometry_publisher;
void odometry_callback(rcl_timer_t* timer, int64_t last_call_time_ns) { 

    builtin_interfaces__msg__Time current_time = enviroment_controller->get_current_time();
    
    odometry_message.header.stamp.sec = current_time.sec;
    odometry_message.header.stamp.nanosec = current_time.nanosec;

    odometry_publisher->publish<nav_msgs__msg__Odometry>(odometry_message);

};

std::shared_ptr<ublox_neo_m8n_uart> GNSS;
sensor_msgs__msg__NavSatFix gnss_message;
std::shared_ptr<micro_ros_utility::Publisher> gnss_publisher;
void gnss_print_to_lcd() {

    char output[17];
    GNSS->read_data();

    //we create the printing sentence by appending the gnss values to our fixed sized char array.
    //we cannot simply use a string since the gnss values are floats with 16 digits and we just want to print the first few digits
    if(GNSS->check_for_fix_availability()) {//if fix is available, print current values

        snprintf(output, sizeof(output), "Lat %3f", GNSS->get_latitude());
        LCD->print_line(output, 0);
        snprintf(output, sizeof(output), "Lon %3f N%d", GNSS->get_longitude(), GNSS->get_n_satellites());
        LCD->print_line(output, 1);

    } else if (GNSS->get_latitude() != 0.0 && GNSS->get_longitude() != 0.0) {//if fix not available but old values exist, print old values with "!" to show that fix currently not available

        snprintf(output, sizeof(output), "Lat!%3f", GNSS->get_latitude());
        LCD->print_line(output, 0);
        snprintf(output, sizeof(output), "Lon!%3f N%d", GNSS->get_longitude(), GNSS->get_n_satellites());
        LCD->print_line(output, 1);

    } else {//if fix not available and old values dont exist, print no fix

        snprintf(output, sizeof(output), "NO GNSS FIX!");
        LCD->print_with_delay(output, 0);

    };
        
};

void gnss_callback(rcl_timer_t* timer, int64_t last_call_time_ns) {

    gnss_print_to_lcd();

    gnss_message.altitude = GNSS->get_altitude();
    gnss_message.latitude = GNSS->get_latitude();
    gnss_message.longitude = GNSS->get_longitude();

    if (GNSS->check_for_fix_availability()) {

        uint8_t fix_quality = GNSS->get_fix_quality();
        switch (fix_quality) {

            case 0: { gnss_message.status.status = sensor_msgs__msg__NavSatStatus__STATUS_NO_FIX; break; };
            case 1: { gnss_message.status.status = sensor_msgs__msg__NavSatStatus__STATUS_FIX; break; };
            case 2: { gnss_message.status.status = sensor_msgs__msg__NavSatStatus__STATUS_SBAS_FIX; break; };
            case 3 ... 5: { gnss_message.status.status = sensor_msgs__msg__NavSatStatus__STATUS_GBAS_FIX; break; };
            default: { gnss_message.status.status = sensor_msgs__msg__NavSatStatus__STATUS_UNKNOWN; break; };
            
        };

    } else {

        gnss_message.status.status = sensor_msgs__msg__NavSatStatus__STATUS_NO_FIX;

    };
    
    GNSS->get_position_covariance_matrix(gnss_message.position_covariance);

    builtin_interfaces__msg__Time current_time = enviroment_controller->get_current_time();
    gnss_message.header.stamp.sec = current_time.sec;
    gnss_message.header.stamp.nanosec = current_time.nanosec;
    
    gnss_publisher->publish<sensor_msgs__msg__NavSatFix>(gnss_message);

};

int main() {

    bool micro_ros_initialized = false;
    uint32_t delay_ms = 1000;
    uint8_t callback_delay_ms = 100;
    size_t executor_size = 2;

    stdio_init_all();
    I2C_Controller I2C_controller_one(i2c0, 16, 17, 400 * 1000);
    LCD = std::make_shared<LCD1602::LCD1602_I2C>(I2C_controller_one);
    LCD->print_with_delay("booted Pico W successfully :)", delay_ms);
    LCD->print_with_delay("launched odom_imu_publisher!", delay_ms);

    //WIFI CHIP INITIALIZATION=======================================================================================================================
    // wifi_chip_controller wifi_controller(true, CYW43_COUNTRY_WORLDWIDE);
    //wifi_controller.initialize_on_chip_LED_blinking_behaviour(callback_delay_ms);
    // LCD->print_with_delay(wifi_controller.connect_to_wifi("X", "X", 30000, true), delay_ms);
    //====================================================================================================================================================================

    initialize_serial_transport(); //for usb transport
    //initialize_udp_transport(8888, "XXX.XXX.X.XXX"); //for wifi transport

    //IMU INTIALIZATION=======================================================================================================================
    Button::Button_On_Low_Signal button(13);
    I2C_Controller I2C_controller_two(i2c1, 14, 15, MPU9250::MPU9250_I2C::fast_mode_baudrate);
    IMU = std::make_shared<MPU9250::MPU9250_I2C>(I2C_controller_two, MPU9250::Sensors_Full_Scale_Ranges::GYROSCOPE_500s, MPU9250::Sensors_Full_Scale_Ranges::ACCELEROMETER_2g, 6);
    LCD->print("calibrating IMU...");
    IMU->calibrate(6000, button, *LCD);
    LCD->print_with_delay("IMU calibrated!", delay_ms);
    //====================================================================================================================================================================

    //GPS INITIALIZATION=======================================================================================================================
    GNSS = std::make_shared<ublox_neo_m8n_uart>(uart1, 4, 5, 9600);
    LCD->print_with_delay("GNSS initialized!", delay_ms);
    //====================================================================================================================================================================
    
    LCD->print("running...");
    
    while (true) {

        //wifi_controller.blink_on_chip_LED();  

        if(!micro_ros_initialized && micro_ros_utility::check_if_agent_is_available()) {//initializing the micro ros structure such as publishers and enviroment, if and only if the agent was pinged sucsussfully for the first time

            //ROS ENVIROMENT SETUP=======================================================================================================================
            enviroment_controller = std::make_shared<micro_ros_utility::Micro_ROS_Controller>(executor_size);
            LCD->print_with_delay("enviroment controller initialized!", delay_ms);
            micro_ros_utility::Node node(enviroment_controller.get(), "pico_W_node");
            LCD->print_with_delay("node initialized!", delay_ms);

            //IMU PUBLISHER INTIALIZATION========================================================================================================================
            imu_publisher = std::make_shared<micro_ros_utility::Publisher>(node, ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs, msg, Imu), "imu/data");
            imu_magnetometer_publisher = std::make_shared<micro_ros_utility::Publisher>(node, ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs, msg, MagneticField), "imu/magnetometer/data");
            rcl_timer_t imu_timer;
            enviroment_controller->add_timer(imu_timer, imu_callback, callback_delay_ms);
            micro_ros_utility::messages::initialize_imu_message(imu_message, IMU->ANGULAR_VELOCITY_VARIANCE, IMU->LINEAR_ACCELERATION_VARIANCE, IMU->ORIENTATION_VARIANCE ,"base_link", enviroment_controller->get_current_time());
            micro_ros_utility::messages::initialize_magnetic_field_message(imu_magnetometer_message, IMU->MAGNETIC_FIELD_VARIANCE, "base_link", enviroment_controller->get_current_time());
            LCD->print_with_delay("IMU publisher initialized!", delay_ms);
            //====================================================================================================================================================================
            
            //ODOMETRY PUBLISHER INITIALIZATION=============================================================================================================================
            /*odometry_publisher = std::make_shared<micro_ros_utility::Publisher>(node, ROSIDL_GET_MSG_TYPE_SUPPORT(nav_msgs, msg, Odometry), "odometry/data");
            rcl_timer_t odometry_timer;
            enviroment_controller->add_timer(odometry_timer, odometry_callback, callback_delay_ms);
            micro_ros_utility::messages::initialize_odometry_message(odometry_message, "odom", "base_link", enviroment_controller->get_current_time());
            LCD->print_with_delay("odometry publisher initialized!", delay_ms);*/
            //====================================================================================================================================================================
            
            //GPS PUBLISHER INITIALIZATION======================================================================================================
            // gnss_publisher = std::make_shared<micro_ros_utility::Publisher>(node, ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs, msg, NavSatFix), "gnss/data");
            // rcl_timer_t gnss_timer;
            // enviroment_controller->add_timer(gnss_timer, gnss_callback, callback_delay_ms);
            // std::array<double, 9> gnss_covariance_matrix;
            // GNSS->get_position_covariance_matrix(gnss_covariance_matrix.data());
            // micro_ros_utility::messages::initialize_gps_message(gnss_message, gnss_covariance_matrix, "base_link", enviroment_controller->get_current_time());
            // LCD->print_with_delay("GNSS publisher initialized!", delay_ms);
            //====================================================================================================================================================================
            
            micro_ros_initialized = true;

        }
        else if(micro_ros_initialized && micro_ros_utility::check_if_agent_is_available()) {//spinning the executor if the agent is still there

            enviroment_controller->spin_some(callback_delay_ms);

        }
        else {//if agent isnt connected, call whatever local functions

            printf("calling GNSS...\n");
            gnss_print_to_lcd();
            
        };
        
        //micro_ros_utility::print_heap_stats();
        
    };

    //SHUTDOWN=======================================================================================================================================================================
    LCD->print_with_delay("process finished, shutting down...", delay_ms);
    //odometry_publisher->destroy_self(node);
    //imu_publisher->destroy_self(node);
    //node.destroy_self();
    enviroment_controller->destroy_self();
    //wifi_controller.shutdown();
    LCD->print("bye :)");

    return 0;

};