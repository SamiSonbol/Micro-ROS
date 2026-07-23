#include "button/button.h"

Button::Button_Base::Button_Base(const uint& GPIO_pin) : GPIO_pin(GPIO_pin) {

    gpio_set_function(this->GPIO_pin, GPIO_FUNC_SIO);
    gpio_set_dir(this->GPIO_pin, GPIO_IN);

};
void Button::Button_Base::wait_till_pressed() const {

    while(!this->is_pressed()) {};

};
void Button::Button_Base::wait_while_pressed() const {

    while(this->is_pressed()) {};

};
uint Button::Button_Base::get_GPIO_pin() const {

    return this->GPIO_pin;

};

Button::Button_On_Low_Signal::Button_On_Low_Signal(const uint& GPIO_pin) : Button_Base(GPIO_pin) {

    //we pull up on the pin so the pi pico always reads high when the button is not pressed
    gpio_pull_up(this->GPIO_pin);

};
bool Button::Button_On_Low_Signal::is_pressed() const {

    //since the button is here pressed when low or no voltage is detected, we return true when the gpio doesnt return anything
    return !gpio_get(this->GPIO_pin);

};


Button::Button_On_High_Signal::Button_On_High_Signal(const uint& GPIO_pin) : Button_Base(GPIO_pin) {

    //we pull down on the pin so the pi pico always reads low when the button is not pressed
    gpio_pull_down(this->GPIO_pin);

};
bool Button::Button_On_High_Signal::is_pressed() const {

    //since the button is here pressed when high voltage is detected, we return true when the gpio returns true
    return gpio_get(this->GPIO_pin);

};