#pragma once
#include <chrono>
#include <condition_variable>
#include <ctime>
#include <mutex>
#include <stop_token>
#include <string>
#include <nlohmann/json.hpp>

#include "HomeState.hpp"
#include "MQTTClient.h"


class ScreenPublisher
{
public:
    static constexpr auto TOPIC = "server/screen/data";
    static constexpr auto INTERVAL = std::chrono::seconds(10);
    static constexpr int BRIGHTNESS = 100; // zmiana jasności jeszcze niezaimplementowana
    static constexpr auto TIME_OFFSET = std::chrono::hours(1); // kontener działa w UTC, ekran ma pokazywać czas lokalny

    ScreenPublisher(MQTTClient& mqtt_client, const HomeState& home_state)
        : m_mqtt_client(mqtt_client), m_home_state(home_state)
    {
    }

    void run(std::stop_token stop_token)
    {
        std::mutex mutex;
        std::condition_variable_any cv;
        std::unique_lock lock(mutex);

        while (!stop_token.stop_requested())
        {
            publish();
            cv.wait_for(lock, stop_token, INTERVAL, [] { return false; });
        }
    }

private:
    MQTTClient& m_mqtt_client;
    const HomeState& m_home_state;

    static std::string current_time()
    {
        const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now() + TIME_OFFSET);
        std::tm local{};
        gmtime_r(&now, &local);
        char buf[6];
        std::strftime(buf, sizeof(buf), "%H:%M", &local);
        return buf;
    }

    void publish() const
    {
        const WeatherState weather = m_home_state.get_weather();

        const nlohmann::json payload = {
            {"temperature", weather.temperature ? nlohmann::json(*weather.temperature) : nlohmann::json(nullptr)},
            {"humidity", weather.humidity ? nlohmann::json(*weather.humidity) : nlohmann::json(nullptr)},
            {"time", current_time()},
            {"brightness", BRIGHTNESS}
        };

        try
        {
            m_mqtt_client.publish_json(TOPIC, payload);
        }
        catch (const mqtt::exception& e)
        {
            CROW_LOG_WARNING << "[SCREEN PUBLISHER] Publish failed: " << e.what();
        }
    }
};
