#pragma once
#include <string>
#include <optional>
#include <mutex>
#include <nlohmann/json.hpp>
#include <iostream>

struct LightState
{
    std::string state = "UNKNOWN";
    std::string type = "SOLID";
    unsigned int R = 0;
    unsigned int G = 0;
    unsigned int B = 0;
    std::string last_update_time = "never";

    void set_led(const std::string& _state, const std::string& _type, const unsigned int r, const unsigned g,
                 const unsigned b)
    {
        this->state = _state;
        this->type = _type;
        this->R = r;
        this->G = g;
        this->B = b;
    }
};


struct WeatherState
{
    std::optional<double> temperature = std::nullopt;
    std::optional<double> humidity = std::nullopt;
    std::string last_update_time = "never";

    void set_weather(const double temp, const double hum)
    {
        this->temperature = temp;
        this->humidity = hum;
    }
};

struct LockState
{
    std::string state = "UNKNOWN";
    std::string last_update_time = "never";

    void set_lock(const std::string& s)
    {
        this->state = s;
        //this->last_update_time = last_update_time;
    }
};


struct HomeState
{
    LightState light_state;
    WeatherState weather_state;
    LockState lock_state;

    //mutable dla print_state() const
    mutable std::mutex mutex;

    void set_led(const std::string& state, const std::string& type, const unsigned int r, const unsigned int g,
                 const unsigned int b)
    {
        std::lock_guard<std::mutex> lock(mutex);
        light_state.set_led(state, type, r, g, b);
    }

    void set_weather(const double temp, const double hum)
    {
        std::lock_guard<std::mutex> lock(mutex);
        //std::string current_time = get_current_time();
        weather_state.set_weather(temp, hum);
    }

    WeatherState get_weather() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        return weather_state;
    }

    void set_lock(const std::string& state)
    {
        std::lock_guard<std::mutex> lock(mutex);
        //std::string current_time = get_current_time();
        lock_state.set_lock(state);
    }

    void print_state() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        std::cout << "Light: " << light_state.state << " (" << light_state.type << ") "
            << "RGB(" << light_state.R << "," << light_state.G << "," << light_state.B << ")\n"
            << "Weather: "
            << (weather_state.temperature ? std::to_string(*weather_state.temperature) : "N/A") << "C, "
            << (weather_state.humidity ? std::to_string(*weather_state.humidity) : "N/A") << "%\n"
            << "Lock: " << lock_state.state << std::endl;
    }

    nlohmann::json to_json() const
    {
        std::lock_guard<std::mutex> lock(mutex);

        return {
            {"type", "INIT_STATE"},
            {"payload", {
                {"lock", {
                    {"state", lock_state.state},
                    {"last_update_time", lock_state.last_update_time}
                }},
                {"light", {
                    {"state", light_state.state},
                    {"type", light_state.type},
                    {"R", light_state.R},
                    {"G", light_state.G},
                    {"B", light_state.B},
                    {"last_update_time", light_state.last_update_time}
                }},
                {"weather", {
                    {"temperature", weather_state.temperature ? nlohmann::json(*weather_state.temperature) : nlohmann::json(nullptr)},
                    {"humidity", weather_state.humidity ? nlohmann::json(*weather_state.humidity) : nlohmann::json(nullptr)},
                    {"last_update_time", weather_state.last_update_time}
                }}
            }}
        };
    }
};
