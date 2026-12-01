#pragma once
#include <string>


struct LightState
{
    std::string state;
    std::string type;
    std::string R;
    std::string G;
    std::string B;
    std::string last_update_time;

    void set_led(std::string is_on, const std::string& type, std::string r, std::string g, std::string b)
    {
        this->state = state;
        this->type = type;
        this->R = r;
        this->G = g;
        this->B = b;
    }
};


struct WeatherState
{
    double temperature;
    double humidity;
    std::string last_update_time;

    void set_weather(double temp, double hum)
    {
        this->temperature = temp;
        this->humidity = hum;
    }
};

struct LockState
{
    std::string state;
    std::string last_update_time;

    void set_lock(const std::string& state)
    {
        this->state = state;
        this->last_update_time = last_update_time;
    }
};



struct HomeState
{
    LightState light_state;
    WeatherState weather_state;
    LockState lock_state;

    void set_led(const std::string& state, const std::string& type, const std::string& r, const std::string& g, const std::string& b)
    {
        light_state.set_led(state, type, r, g, b);
    }

    void set_weather(double temp, double hum)
    {
        //std::string current_time = get_current_time();
        weather_state.set_weather(temp, hum);
    }

    void set_lock(const std::string& state)
    {
        //std::string current_time = get_current_time();
        lock_state.set_lock(state);
    }

    void print_state()
    {
        std::cout << "Light State: " << light_state.state << ", Type: " << light_state.type
                  << ", R: " << light_state.R << ", G: " << light_state.G << ", B: " << light_state.B
                  << ", Last Update: " << light_state.last_update_time << std::endl;

        std::cout << "Weather State: Temperature: " << weather_state.temperature
                  << ", Humidity: " << weather_state.humidity
                  << ", Last Update: " << weather_state.last_update_time << std::endl;

        std::cout << "Lock State: " << lock_state.state
                  << ", Last Update: " << lock_state.last_update_time << std::endl;
    }
};