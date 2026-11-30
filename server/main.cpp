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

using json = nlohmann::json;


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
    TSQueue<MQTTMessage> message_queue;
    std::thread db_thread(db_worker, std::ref(message_queue));

    //MQTT Client
    std::string mqtt_url = Config::get_mqtt_url();
    MQTTClient mqtt_client(mqtt_url, "perun_server", message_queue);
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
    Routes::setup_ws_routes(app);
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
