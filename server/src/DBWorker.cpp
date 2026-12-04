#include "DBWorker.h"
#include "Config.hpp"
#include <iostream>
#include <thread>
#include <chrono>
#include <pqxx/pqxx>
#include <nlohmann/json.hpp>
#include "crow.h"

using json = nlohmann::json;

namespace {
    void handle_sensor_data(pqxx::connection& connection, MQTTMessage& msg)
    {
        auto payload = json::parse(msg.payload);
        double temperature = payload["temperature"].get<double>();
        double humidity = payload["humidity"].get<double>();

        pqxx::work txn{connection};
        txn.exec_prepared("insert_sensor_data", msg.topic, temperature, humidity);
        txn.commit();
        CROW_LOG_INFO << "[WEATHER] Inserted into database: " << msg.topic << " - " << payload.dump();
    }

    void handle_light_state(pqxx::connection& connection, MQTTMessage& msg)
    {
        auto payload = json::parse(msg.payload);
        auto state = payload["state"].get<std::string>();

        pqxx::work txn(connection);
        txn.exec_prepared("insert_light_log", state);
        txn.commit();
        CROW_LOG_INFO << "[LIGHT] Inserted into database" << msg.topic << " - " << payload.dump();
    }
}


DBWorker::DBWorker(TSQueue<MQTTMessage>& queue) : m_queue(queue){};
void DBWorker::run(){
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
                    std::optional<MQTTMessage> message = m_queue.pop();

                    if (!message)
                    {
                        CROW_LOG_INFO << "[DB THREAD] Queue is shutting down, exiting db_worker.";
                        running = false;
                        break;
                    }
                    CROW_LOG_INFO << "[DB THREAD] Processing message from queue: " << message->topic;

                    if (message->topic == "device/weather/temperature")
                    {
                        handle_sensor_data(conn, *message);
                    }
                    else if (message->topic == "device/light/state")
                    {
                        handle_light_state(conn, *message);
                    }else
                    {
                        CROW_LOG_WARNING << "[DB THREAD] Unknown message from queue / Not implemented functionality: " << message->topic ;
                    }
                }
                catch (const json::parse_error& e)
                {
                    CROW_LOG_WARNING << "[DB JSON PARSE ERROR] " << e.what();
                }
                catch (const pqxx::broken_connection& e)
                {
                    CROW_LOG_WARNING << "[DB BROKEN CONNECTION] " << e.what();
                    break;
                }
                catch (const pqxx::sql_error& e)
                {
                    CROW_LOG_WARNING << "[DB SQL ERROR] " << e.what();
                    CROW_LOG_WARNING << "Query was: " << e.query();
                } catch (const std::exception& e)
                {
                    CROW_LOG_WARNING << "[DB ERROR] " << e.what();
                }
            }
        }
        catch (const std::exception& e)
        {
            CROW_LOG_WARNING << "[DB CONNECTION ERROR] " << e.what();
            CROW_LOG_WARNING << "Retrying in 5 seconds...";
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
};