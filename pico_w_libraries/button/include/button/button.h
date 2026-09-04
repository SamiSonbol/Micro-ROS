#pragma once

#include <iostream>

#include <pico/stdlib.h>


namespace Button {

    class Button_Base {

        protected:
        const uint GPIO_pin;

        public:
        virtual bool is_pressed() const = 0;
        void wait_till_pressed() const;
        void wait_while_pressed() const;
        uint get_GPIO_pin() const;

        protected:
        Button_Base(const uint& GPIO_pin);


    };

    class Button_On_Low_Signal : public Button_Base {

        public:
        bool is_pressed() const;
        Button_On_Low_Signal(const uint& GPIO_pin);


    };

    class Button_On_High_Signal : public Button_Base {

        public:
        bool is_pressed() const;
        Button_On_High_Signal(const uint& GPIO_pin);

    };

};
