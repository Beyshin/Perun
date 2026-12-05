#include "MQTTHandler.h"
#include <nlohmann/json.hpp>

MQTTHandler::MQTTHandler(TSQueue<MQTTMessage>& queue, WSManager& ws_manager, HomeState& home_state) : m_queue(queue), m_ws_manager(ws_manager), m_home_state(home_state) {};

void MQTTHandler::handle_message(const MQTTMessage& msg) const
{
   try
    {
        if (msg.topic == "device/weather/temperature")
        {
            auto data = nlohmann::json::parse(msg.payload);
            double temp = data.at("temperature").get<double>();
            double hum  = data.at("humidity").get<double>();

            m_home_state.set_weather(temp, hum);

            m_ws_manager.broadcast(nlohmann::json{
                {"type", "WEATHER_STATE"},
                {"payload", {
                    {"temperature", temp},
                    {"humidity", hum}
                }}
            }.dump());

            m_queue.push(msg);
        }
        else if (msg.topic == "device/lock/state")
        {
            auto data = nlohmann::json::parse(msg.payload);
            const auto state = data.at("state").get<std::string>();

            m_home_state.set_lock(state);

            m_ws_manager.broadcast(nlohmann::json{
                {"type", "LOCK_STATE"},
                {"payload", {
                    {"state", state}
                }}
            }.dump());

            m_queue.push(msg);
        }
        else if (msg.topic == "device/light/state")
        {
            auto body = nlohmann::json::parse(msg.payload);

            auto result_state = body.at("state").get<std::string>();
            auto light_type = body.at("type").get<std::string>();
            auto r_color = body.at("R").get<unsigned int>();
            auto g_color = body.at("G").get<unsigned int>();
            auto b_color = body.at("B").get<unsigned int>();

            m_home_state.set_led(result_state, light_type, r_color, g_color, b_color);

            m_ws_manager.broadcast(nlohmann::json{
                {"type", "LIGHT_STATE"},
                {"payload", {
                    {"state", result_state},
                    {"type", light_type},
                    {"R", r_color},
                    {"G", g_color},
                    {"B", b_color}
                }}
            }.dump());

            m_queue.push(msg);
        }

        m_home_state.print_state();
    }
    catch (const std::exception& e)
    {
        CROW_LOG_WARNING << "[MQTT HANDLER ERROR] Topic: " << msg.topic
                  << " | " << e.what();
    }
}
