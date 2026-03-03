#include "wifi_chip_controller/wifi_chip_controller.h"

std::string wifi_chip_controller::initialize_driver(const uint32_t& CYW43_COUNTRY) {

    int result = cyw43_arch_init_with_country(CYW43_COUNTRY);
    if (result != 0) {

        return "Driver creation failed " + std::to_string(result);

    };

    return "Driver initialized correctly!";

};

std::string wifi_chip_controller::connect_to_wifi(const std::string& ssid, const std::string& password, const uint32_t& timout_ms, const bool& power_saving_mode) {
    
    cyw43_arch_enable_sta_mode();

    //turn off power save mode for more stable behavior
    if(!power_saving_mode) { cyw43_wifi_pm(&cyw43_state, CYW43_PERFORMANCE_PM); };

    int result = cyw43_arch_wifi_connect_timeout_ms(ssid.c_str(), password.c_str(), CYW43_AUTH_WPA2_AES_PSK, timout_ms);
    if (result != 0) {

        return "Connecting to " + ssid + " failed " + std::to_string(result);

    };

    return "Connected to WiFi " + ssid + "!";

};

std::string wifi_chip_controller::get_ip_address() {

    netif* netif = cyw43_state.netif;

    if (netif_is_up(netif)) {

        ip4_addr_t ip = netif->ip_addr;
        return ip4addr_ntoa(&ip);

    } else {

        printf("WARNING: Network interface is down, no IP address assigned yet! Empty std::string returned!\n");
        return "";

    };

};

void wifi_chip_controller::power_on_chip_LED(bool power_state) {

    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, power_state);
    this->led_state = power_state;
  
};
void wifi_chip_controller::initialize_on_chip_LED_blinking_behaviour(const uint32_t& delay_ms) {

    this->delay_ms = delay_ms;
    this->last_toggle_time = to_ms_since_boot(get_absolute_time());

};
void wifi_chip_controller::blink_on_chip_LED() {

    uint32_t now = to_ms_since_boot(get_absolute_time());
    if ((now - this->last_toggle_time) >= this->delay_ms) {

        this->led_state = !this->led_state;
        power_on_chip_LED(this->led_state);
        this->last_toggle_time = now;
        
    };

};

void wifi_chip_controller::shutdown() {

    cyw43_arch_deinit();

};
wifi_chip_controller::wifi_chip_controller() :

    led_state(false),
    last_toggle_time(0),
    delay_ms(0) {

};