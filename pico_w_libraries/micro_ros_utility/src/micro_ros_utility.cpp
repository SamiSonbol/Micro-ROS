#include "micro_ros_utility/micro_ros_utility.h"

void micro_ros_utility::print_generic_error(const char* error_message_format, ...) {

    va_list args;
    va_start(args, error_message_format);
    vfprintf(stderr, error_message_format, args);
    va_end(args);

    sleep_ms(10000);

};
void micro_ros_utility::check_and_handle_ros_error(const rcl_ret_t& operation_result, const std::string& error_message) {

    if(rcl_error_is_set() && operation_result != RCL_RET_OK) {

        print_generic_error("ERROR: %s %s\n", error_message.c_str(), rcl_get_error_string().str);

        restart_pico();

    };

};
void micro_ros_utility::restart_pico() {

    watchdog_reboot(0, 0, 0);
    while (1);

};
bool micro_ros_utility::check_if_agent_is_available(const int& timeout_ms, const uint8_t& n_attempts) {

    //wait for agent successful ping.
    if (rmw_uros_ping_agent(timeout_ms, n_attempts) != RMW_RET_OK) { 
        
        print_generic_error("ERROR: pinging agent failed!\n"); 
        return false;   
        
    };

    return true;

};

//Controller class===========================================================
micro_ros_utility::Micro_ROS_Controller::Micro_ROS_Controller(const size_t& executor_size) :

    allocator(rcl_get_default_allocator()) {

    rcl_ret_t operation_result;

    operation_result = rclc_support_init(&support, 0, NULL, &allocator);
    check_and_handle_ros_error(operation_result, "support initialization failed!");

    operation_result = rclc_executor_init(&this->executor, &this->support.context, executor_size, &this->allocator);
    check_and_handle_ros_error(operation_result, "executor initialization failed!");
    
    operation_result = rcl_clock_init(RCL_SYSTEM_TIME, &this->clock, &this->allocator);
    check_and_handle_ros_error(operation_result, "clock initialization failed!");

};

void micro_ros_utility::Micro_ROS_Controller::initialize_node(rcl_node_t& node, const std::string& node_name) {

    rcl_ret_t operation_result;

    operation_result = rclc_node_init_default(&node, node_name.c_str(), "", &this->support);
    check_and_handle_ros_error(operation_result, "node initialization failed!");

};

void micro_ros_utility::Micro_ROS_Controller::add_timer(rcl_timer_t& timer, rcl_timer_callback_t timer_callback, const uint8_t& delay_ms) {

    rcl_ret_t operation_result;

    operation_result = rclc_timer_init_default(&timer, &this->support, RCL_MS_TO_NS(delay_ms), timer_callback);
    check_and_handle_ros_error(operation_result, "timer initialization failed!");

    operation_result = rclc_executor_add_timer(&this->executor, &timer);
    check_and_handle_ros_error(operation_result, "adding timer to executor failed!");

};

void micro_ros_utility::Micro_ROS_Controller::spin_some(const uint8_t& timeout_ms) {

    if(rclc_executor_spin_some(&this->executor, RCL_MS_TO_NS(timeout_ms)) != RCL_RET_OK) {

        print_generic_error("ERROR: executor spinnig failed!\n");
        restart_pico();

    };

};

builtin_interfaces__msg__Time micro_ros_utility::Micro_ROS_Controller::get_current_time() {
    
    rcl_time_point_value_t now;
    if(rcl_clock_get_now(&this->clock, &now) != RCL_RET_OK) {

        print_generic_error("ERROR: returning current time failed!\n");  
        restart_pico();

    };

    //.sec is the total time duration since epoch in seconds, while .nanosec is the leftover nanoseconds within the current second
    builtin_interfaces__msg__Time current_time;
    current_time.sec = now / 1000000000;
    current_time.nanosec = now % 1000000000;
    return current_time;

};

double micro_ros_utility::Micro_ROS_Controller::get_delta_time_in_seconds(const builtin_interfaces__msg__Time& current_time, const int64_t& last_call_time_ns) {

    uint64_t current_time_ns = static_cast<uint64_t>(current_time.sec) * 1e9 + current_time.nanosec;
    double delta_time_ns = static_cast<double>(current_time_ns - last_call_time_ns);
    return delta_time_ns / 1e9;

};

void micro_ros_utility::Micro_ROS_Controller::destroy_self() {

    rcl_clock_fini(&this->clock);
    rclc_executor_fini(&this->executor);
    rclc_support_fini(&this->support);

};
//=======================================================================================================================================================================================================
//Node class========================================================================================================================================================================================
micro_ros_utility::Node::Node(Micro_ROS_Controller* enviroment_controller, const std::string& node_name) {

    if(enviroment_controller == nullptr) {

        print_generic_error("ERROR: enviroment controller during Node creation was nullptr!");

    };
    enviroment_controller->initialize_node(this->node, node_name);

};

void micro_ros_utility::Node::destroy_self() {

    rcl_node_fini(&this->node);

};
//=======================================================================================================================================================================================================
//Publisher class========================================================================================================================================================================================

//EXAMPLE: message_package_name = sensor_msgs, message_name_space = msg, message_type_name = Imu => ROSIDL_GET_MSG_TYPE_SUPPORT(message_package_name, message_name_space, message_type_name)
micro_ros_utility::Publisher::Publisher(const Node& parent_node, const rosidl_message_type_support_t* message_type_support, const std::string& topic) {

    if (message_type_support == nullptr) {
        
        print_generic_error("ERROR: could not find message type support for message under topic %s!\n", topic.c_str());

    };

    //should always stay as rclc_publisher_init_default and not rclc_publisher_init_best_effort since it yields to bugs in micro_ros
    rcl_ret_t operation_result = rclc_publisher_init_default(&this->publisher, &parent_node.node, message_type_support, topic.c_str());
    check_and_handle_ros_error(operation_result, "publisher initialization failed!");
    

};

void micro_ros_utility::Publisher::destroy_self(Node& parent_node) {

    //checks if the node is alive before killing publisher, otherwise error in micro_ros
    if(parent_node.node.context != nullptr) {

        rcl_publisher_fini(&this->publisher, &parent_node.node);

    } else {

        std::cerr<<"ERROR: publisher can be only be destroyed while its parent node is still alive!\n";
        exit(EXIT_FAILURE);

    };

};
//=================================================================================================================================================================================================================
//outside class functions====================================================================================================================================================================================================
void micro_ros_utility::messages::initialize_odometry_message(nav_msgs__msg__Odometry& message, const std::string& frame_id, const std::string& child_frame_id, const builtin_interfaces__msg__Time& current_time) {
    
    message.header.stamp.sec = current_time.sec;
    message.header.stamp.nanosec = current_time.nanosec;

    message.header.frame_id = micro_ros_string_utilities_set(message.header.frame_id, frame_id.c_str());
    message.child_frame_id = micro_ros_string_utilities_set(message.child_frame_id, child_frame_id.c_str());

    message.pose.pose.position.x = 0.0;
    message.pose.pose.position.y = 0.0;
    message.pose.pose.position.z = 0.0;

    message.pose.pose.orientation.x = 0.0;
    message.pose.pose.orientation.y = 0.0;
    message.pose.pose.orientation.z = 0.0;
    message.pose.pose.orientation.w = 1.0;

    message.twist.twist.linear.x = 0.0;
    message.twist.twist.linear.y = 0.0;
    message.twist.twist.linear.z = 0.0;

    message.twist.twist.angular.x = 0.0;
    message.twist.twist.angular.y = 0.0;
    message.twist.twist.angular.z = 0.0;

    for (int i = 0; i < 36; ++i) {

        message.pose.covariance[i] = (i%7 == 0) ? 0.01 : 0.0;
        message.twist.covariance[i] = (i%7 == 0) ? 0.01 : 0.0;

    };

};

void micro_ros_utility::messages::initialize_imu_message(sensor_msgs__msg__Imu& message, const std::array<double, 3>& angular_velocity_variance, const std::array<double, 3>& linear_acceleration_variance, const std::array<double, 3>& orientation_variance, const std::string& frame_id, const builtin_interfaces__msg__Time& current_time) {
    
    message.linear_acceleration.x = 0.0;
    message.linear_acceleration.y = 0.0;
    message.linear_acceleration.z = 0.0;

    message.angular_velocity.x = 0.0;
    message.angular_velocity.y = 0.0;
    message.angular_velocity.z = 0.0;

    message.orientation.x = 0.0;
    message.orientation.y = 0.0;
    message.orientation.z = 0.0;
    message.orientation.w = 1.0;

    std::fill(message.linear_acceleration_covariance, message.linear_acceleration_covariance + 9, 0.0);
    message.linear_acceleration_covariance[0] = linear_acceleration_variance[0];
    message.linear_acceleration_covariance[4] = linear_acceleration_variance[1];
    message.linear_acceleration_covariance[8] = linear_acceleration_variance[2];

    std::fill(message.angular_velocity_covariance, message.angular_velocity_covariance + 9, 0.0);
    message.angular_velocity_covariance[0] = angular_velocity_variance[0];
    message.angular_velocity_covariance[4] = angular_velocity_variance[1];
    message.angular_velocity_covariance[8] = angular_velocity_variance[2];

    std::fill(message.orientation_covariance, message.orientation_covariance + 9, 0.0);
    message.orientation_covariance[0] = orientation_variance[0];
    message.orientation_covariance[4] = orientation_variance[1];
    message.orientation_covariance[8] = orientation_variance[2];

    message.header.frame_id = micro_ros_string_utilities_set(message.header.frame_id, frame_id.c_str());
    message.header.stamp.nanosec = current_time.nanosec;
    message.header.stamp.sec = current_time.sec;

};

void micro_ros_utility::messages::initialize_magnetic_field_message(sensor_msgs__msg__MagneticField& message, const std::array<double, 3>& variance, const std::string& frame_id, const builtin_interfaces__msg__Time& current_time) {

    message.magnetic_field.x = 0.0; message.magnetic_field.y = 0.0; message.magnetic_field.z = 0.0;

    std::fill(message.magnetic_field_covariance, message.magnetic_field_covariance + 9, 0.0);
    message.magnetic_field_covariance[0] = variance[0];
    message.magnetic_field_covariance[4] = variance[1];
    message.magnetic_field_covariance[8] = variance[2];

    message.header.frame_id = micro_ros_string_utilities_set(message.header.frame_id, frame_id.c_str());
    message.header.stamp.nanosec = current_time.nanosec;
    message.header.stamp.sec = current_time.sec;

};

void micro_ros_utility::messages::initialize_gps_message(sensor_msgs__msg__NavSatFix& message, const std::array<double, 9>& position_covariance_matrix, const std::string& frame_id, const builtin_interfaces__msg__Time& current_time) {

    message.latitude = 0.0;
    message.longitude = 0.0;
    message.altitude = 0.0;

    message.position_covariance_type = sensor_msgs__msg__NavSatFix__COVARIANCE_TYPE_APPROXIMATED;
    std::copy(position_covariance_matrix.begin(), position_covariance_matrix.end(), message.position_covariance);

    message.status.service |= sensor_msgs__msg__NavSatStatus__SERVICE_GPS;
    message.status.service |= sensor_msgs__msg__NavSatStatus__SERVICE_GLONASS;
    message.status.service |= sensor_msgs__msg__NavSatStatus__SERVICE_GALILEO;

    message.header.frame_id = micro_ros_string_utilities_set(message.header.frame_id, frame_id.c_str());
    message.header.stamp.nanosec = current_time.nanosec;
    message.header.stamp.sec = current_time.sec;

};

void micro_ros_utility::print_heap_stats(void) {

    struct mallinfo info = mallinfo();
    printf("Total allocated: %d bytes\n", info.uordblks);
    printf("Total free:      %d bytes\n", info.fordblks);

};