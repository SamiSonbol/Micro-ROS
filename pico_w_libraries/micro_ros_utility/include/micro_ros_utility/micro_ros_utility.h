#pragma once

#include <stdio.h>
#include <iostream>
#include <cstdlib>
#include <string>
#include <malloc.h>
#include <array>

#include <pico/stdlib.h>
#include <hardware/watchdog.h>

#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <rmw_microros/rmw_microros.h>
#include <micro_ros_utilities/type_utilities.h>
#include <micro_ros_utilities/string_utilities.h>

#include <nav_msgs/msg/odometry.h>
#include <geometry_msgs/msg/pose2_d.h>
#include <geometry_msgs/msg/twist.h>

#include <sensor_msgs/msg/imu.h>
#include <sensor_msgs/msg/magnetic_field.h>

#include <sensor_msgs/msg/nav_sat_fix.h>

namespace micro_ros_utility {

    void print_generic_error(const char* error_message_format, ...);
    void check_and_handle_ros_error(const rcl_ret_t& operation_result, const std::string& error_message);
    void restart_pico();
    bool check_if_agent_is_available(const int& timeout_ms = 500, const uint8_t& n_attempts = 2);

    class Micro_ROS_Controller {

        public:

        rcl_allocator_t allocator;
        rclc_support_t support;
        rclc_executor_t executor;
        rcl_clock_t clock;

        Micro_ROS_Controller(const size_t& executor_size);

        void initialize_node(rcl_node_t& node, const std::string& node_name);
        void add_timer(rcl_timer_t& timer, rcl_timer_callback_t timer_callback, const uint8_t& delay_ms);
        void spin_some(const uint8_t& timeout_ms);

        builtin_interfaces__msg__Time get_current_time();
        double get_delta_time_in_seconds(const builtin_interfaces__msg__Time& current_time, const int64_t& last_call_time_ns);

        void destroy_self();

    };

    class Node {

        public:
        rcl_node_t node;

        Node(Micro_ROS_Controller* enviroment_controller, const std::string& node_name);
        void destroy_self();

    };

    class Publisher { 

        public:

        rcl_publisher_t publisher;

        //EXAMPLE: message_package_name = sensor_msgs, message_name_space = msg, message_type_name = Imu => ROSIDL_GET_MSG_TYPE_SUPPORT(message_package_name, message_name_space, message_type_name)
        Publisher(const Node& parent_node, const rosidl_message_type_support_t* message_type_support, const std::string& topic);

        template<typename message_type>
        void publish(message_type& message) {

            if(rcl_publish(&this->publisher, &message, NULL) != RCL_RET_OK) { 
                
                printf("ERROR: failed to publish message!\n"); 
                rcl_reset_error();
            
            };
        
        };

        void destroy_self(Node& parent_node);

    };

    template<typename T>
    geometry_msgs__msg__Vector3 array_to_vector(const std::array<T, 3>& array) {

        return {array[0], array[1], array[2]};
        
    };
    template<typename T>
    void assign_array_to_vector(const std::array<T, 3>& array, geometry_msgs__msg__Vector3& vector) {

        vector.x = array[0];
        vector.y = array[1];
        vector.z = array[2];
        
    };

    template<typename T>
    geometry_msgs__msg__Quaternion array_to_quaternion_wxyz(const std::array<T, 4>& array) {

        //quaternion in geometry_msgs__msg__Quaternion is stored as x,y,z,w but mathmatically its w,x,y,z
        return {array[1], array[2], array[3], array[0]};
        
    };
    template<typename T>
    void assign_array_to_quaternion_wxyz(const std::array<T, 4>& array, geometry_msgs__msg__Quaternion& quaternion) {

        //quaternion in geometry_msgs__msg__Quaternion is stored as x,y,z,w but mathmatically its w,x,y,z
        quaternion.w = array[0];
        quaternion.x = array[1];
        quaternion.y = array[2];
        quaternion.z = array[3];
        
    };

    void print_heap_stats(void);

    namespace messages {

        void initialize_odometry_message(nav_msgs__msg__Odometry& message, const std::string& frame_id, const std::string& child_frame_id, const builtin_interfaces__msg__Time& current_time);
        void initialize_imu_message(sensor_msgs__msg__Imu& message, const std::array<double, 3>& angular_velocity_variance, const std::array<double, 3>& linear_acceleration_variance, const std::array<double, 3>& orientation_variance, const std::string& frame_id, const builtin_interfaces__msg__Time& current_time);
        void initialize_magnetic_field_message(sensor_msgs__msg__MagneticField& message, const std::array<double, 3>& variance, const std::string& frame_id, const builtin_interfaces__msg__Time& current_time);
        void initialize_gps_message(sensor_msgs__msg__NavSatFix& message, const std::array<double, 9>& position_covariance_matrix, const std::string& frame_id, const builtin_interfaces__msg__Time& current_time);

    };

};
