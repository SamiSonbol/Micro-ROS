#pragma once

#include <iostream>

#include "lwip/netif.h"
#include "lwip/ip4_addr.h"
#include <pico/cyw43_driver.h>
#include <pico/cyw43_arch.h>

class wifi_chip_controller {

    private:

    bool led_state;
    uint32_t last_toggle_time;
    uint32_t delay_ms;

    public:

    void turn_LED_on();
    void turn_LED_off();
    void initialize_on_chip_LED_blinking_behaviour(const uint32_t& delay_ms);
    void blink_on_chip_LED();

    std::string initialize_driver(const uint32_t& CYW43_COUNTRY);
    std::string connect_to_wifi(const std::string& ssid, const std::string& password, const uint32_t& timout_ms, const bool& power_saving_mode = false);
    std::string get_ip_address();

    void shutdown();
    wifi_chip_controller(const bool& power_LED_on, const uint32_t& CYW43_COUNTRY);

};
