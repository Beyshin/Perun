#include <iostream>
#include <cstdlib>
#include <string>
#include <thread>
#include <pqxx/pqxx>
#include <nlohmann/json.hpp>

#include "crow.h"
#include "MQTTClient.h"
#include "Config.hpp"
#include "Routes.hpp"
#include "HomeState.hpp"

using json = nlohmann::json;

void on_mqtt_message(TSQueue<MQTTMessage>& message_queue, const MQTTMessage& msg, WSManager& ws_manager, HomeState& home_state)
{
    try
    {
        if (msg.topic == "sensor/temperature")
        {
            auto data = nlohmann::json::parse(msg.payload);
            double temp = data.at("temperature").get<double>();
            double hum  = data.at("humidity").get<double>();

            home_state.set_weather(temp, hum);

            ws_manager.broadcast(nlohmann::json{
                {"type", "WEATHER_STATE"},
                {"payload", {
                    {"temperature", temp},
                    {"humidity", hum}
                }}
            }.dump());

            message_queue.push(msg);
        }
        else if (msg.topic == "device/lock/state")
        {
            auto data = nlohmann::json::parse(msg.payload);
            const auto state = data.at("state").get<std::string>();

            home_state.set_lock(state);

            ws_manager.broadcast(nlohmann::json{
                {"type", "LOCK_STATE"},
                {"payload", {
                    {"state", state}
                }}
            }.dump());

            message_queue.push(msg);
        }
        else if (msg.topic == "device/light/state")
        {
            auto body = nlohmann::json::parse(msg.payload);

            auto result_state = body.at("state").get<std::string>();
            auto light_type = body.at("type").get<std::string>();
            auto r_color = body.at("R").get<std::string>();
            auto g_color = body.at("G").get<std::string>();
            auto b_color = body.at("B").get<std::string>();

            home_state.set_led(result_state, light_type, r_color, g_color, b_color);

            ws_manager.broadcast(nlohmann::json{
                {"type", "LIGHT_STATE"},
                {"payload", {
                    {"state", result_state},
                    {"type", light_type},
                    {"R", r_color},
                    {"G", g_color},
                    {"B", b_color}
                }}
            }.dump());

            message_queue.push(msg);
        }

        home_state.print_state();
    }
    catch (const std::exception& e)
    {
        std::cerr << "[MQTT HANDLER ERROR] Topic: " << msg.topic
                  << " | " << e.what() << std::endl;
    }
}

void handle_sensor_data(pqxx::connection& connection, MQTTMessage& msg)
{
    auto payload = json::parse(msg.payload);
    double temperature = payload["temperature"].get<double>();
    double humidity = payload["humidity"].get<double>();

    pqxx::work txn{connection};
    txn.exec_prepared("insert_sensor_data", msg.topic, temperature, humidity);
    txn.commit();
    std::cout << "[WEATHER] Inserted into database: " << msg.topic << " - " << payload.dump() << std::endl;
}

void handle_light_state(pqxx::connection& connection, MQTTMessage& msg)
{
    auto payload = json::parse(msg.payload);
    auto state = payload["state"].get<std::string>();

    pqxx::work txn(connection);
    txn.exec_prepared("insert_light_log", state);
    txn.commit();
    std::cout << "[LIGHT] Inserted into database" << msg.topic << " - " << payload.dump() << std::endl;
}


void db_worker(TSQueue<MQTTMessage>& message_queue)
{
    bool running = true;
    while (running)
    {
        try
        {
            std::string conn_str = Config::get_db_url();
            pqxx::connection conn(conn_str);

            conn.prepare("insert_sensor_data",
                         "INSERT INTO sensor_data (time, topic, temperature, humidity) VALUES (NOW(), $1, $2, $3)");
            conn.prepare("insert_light_log", "INSERT INTO light_log (time, state) VALUES (NOW(), $1)");

            while (true)
            {
                try
                {
                    std::optional<MQTTMessage> message = message_queue.pop();

                    if (!message)
                    {
                        std::cout << "[DB THREAD] Queue is shutting down, exiting db_worker." << std::endl;
                        running = false;
                        break;
                    }
                    std::cout << "[DB THREAD] Processing message from queue: " << message->topic << " - ";

                    if (message->topic == "sensor/temperature")
                    {
                        handle_sensor_data(conn, *message);
                    }
                    else if (message->topic == "device/light/state")
                    {
                        handle_light_state(conn, *message);
                    }else
                    {
                        std::cout << "[DB THREAD] Unknown message from queue / Not implemented functionality: " << message->topic << std::endl;
                    }
                }
                catch (const json::parse_error& e)
                {
                    std::cerr << "[DB JSON PARSE ERROR] " << e.what() << std::endl;
                }
                catch (const pqxx::broken_connection& e)
                {
                    std::cerr << "[DB BROKEN CONNECTION] " << e.what() << std::endl;
                    break;
                }
                catch (const pqxx::sql_error& e)
                {
                    std::cerr << "[DB SQL ERROR] " << e.what() << std::endl;
                    std::cerr << "Query was: " << e.query() << std::endl;
                } catch (const std::exception& e)
                {
                    std::cerr << "[DB ERROR] " << e.what() << std::endl;
                }
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "[DB CONNECTION ERROR] " << e.what() << std::endl;
            std::cerr << "Retrying in 5 seconds..." << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
}

int main(int argc, char** argv)
{

    HomeState home_state;
    WSManager ws_manager;
    TSQueue<MQTTMessage> message_queue;
    std::thread db_thread(db_worker, std::ref(message_queue));

    //MQTT Client
    std::string mqtt_url = Config::get_mqtt_url();
    MQTTClient mqtt_client(mqtt_url, "perun_server", [&](const MQTTMessage& msg)
    {
        on_mqtt_message(message_queue, const_cast<MQTTMessage&>(msg), ws_manager, home_state);
    });
    while (true)
    {
        try
        {
            mqtt_client.connect();
            break;
        }
        catch (const mqtt::exception& e)
        {
            std::cerr << "[MQTT CONNECTION ERROR] " << e.what() << std::endl;
            std::cerr << "Retrying in 5 seconds..." << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
    mqtt_client.subscribe("sensor/temperature", 1);
    mqtt_client.subscribe("device/light/state", 1);

    //HTTP & WS
    crow::SimpleApp app;
    Routes::setup_http_routes(app, mqtt_client);
    Routes::setup_ws_routes(app, ws_manager, home_state);
    app.port(18080).multithreaded().run();


    //SHUTDOWN
    std::cout << "[SERVER] Shutting down..." << std::endl;
    message_queue.shutdown();
    if (db_thread.joinable())
    {
        db_thread.join();
    }


    mqtt_client.disconnect();

    return 0;
}
