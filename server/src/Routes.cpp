#include "Routes.h"
#include "Config.hpp"
#include <pqxx/pqxx>


void Routes::setup_http_routes(crow::SimpleApp& app, MQTTClient& mqtt_client)
{
    //WEATHER STATION ENDPOINTS
    {
        //GET: /api/temperatures - GET ALL TEMPERATURES
        CROW_ROUTE(app, "/api/temperatures")([]()
        {
            try
            {
                pqxx::connection conn(Config::get_db_url());
                pqxx::work txn(conn);

                pqxx::result results = txn.exec("SELECT * FROM sensor_data ORDER BY time DESC LIMIT 10");

                nlohmann::json j = nlohmann::json::array();

                for (auto row : results)
                {
                    j.push_back({
                        {"time", row["time"].as<std::string>()},
                        {"topic", row["topic"].as<std::string>()},
                        {"temperature", row["temperature"].as<double>()},
                        {"humidity", row["humidity"].as<double>()}
                    });
                }

                auto res = crow::response(j.dump());
                res.add_header("Content-Type", "application/json");
                return res;
            }
            catch (const std::exception& e)
            {
                return crow::response(500, std::string("ERROR | Database error when fetching records"));
            }
        });


        //POST: /api/temperature/measure - FORCE MEASURE WHEN ENTERING DASHBOARD
        CROW_ROUTE(app, "/api/temperatures/measure").methods(crow::HTTPMethod::POST)(
            [&mqtt_client](const crow::request& req)
            {
                try
                {
                    mqtt_client.publish("server/weather/measure", "MEASURE");
                    return crow::response(202, "measurement triggered");
                }
                catch (const mqtt::exception& e)
                {
                    CROW_LOG_WARNING << "[MQTT ERROR] WEATHER MEASURE ERROR: " << e.what();
                }
                catch (const std::exception& e)
                {
                    CROW_LOG_WARNING << "[OTHER ERROR] WEATHER MEASURE ERROR: " << e.what();
                    return crow::response(500, std::string("ERROR | Measurement failed."));
                }
            });
    }

    //LIGHT ENDPOINTS
    {
        //GET: /api/light/state - GET LIGHT STRIP STATE ON/OFF
        CROW_ROUTE(app, "/api/light/state")([&mqtt_client]()
        {
            try
            {
                mqtt_client.publish("server/light/state", "STATE");
                return crow::response(200, std::string("STATUS"));
            }
            catch (const mqtt::exception& e)
            {
                CROW_LOG_WARNING << "[MQTT ERROR] LIGHT STATE ERROR: " << e.what();
            }
            catch (const std::exception& e)
            {
                CROW_LOG_WARNING << "[OTHER ERROR] LIGHT STATE ERROR: " << e.what();
                return crow::response(500, std::string("ERROR | Failed to get light status."));
            }
        });

        //GET /api/light - GET LIGHT STATUSES FOR LOG
        CROW_ROUTE(app, "/api/light")([]()
        {
            try
            {
                pqxx::connection conn(Config::get_db_url());
                pqxx::work txn(conn);

                pqxx::result results = txn.exec("SELECT * from light_log ORDER BY time DESC");
                nlohmann::json j = nlohmann::json::array();

                for (const auto& row : results)
                {
                    j.push_back({
                        {"time", row["time"].as<std::string>()},
                        {"state", row["state"].as<std::string>()}
                    });
                }

                auto res = crow::response(j.dump());
                res.add_header("Content-type", "application/json");

                return res;
            }
            catch (const std::exception& e)
            {
                return crow::response(500, std::string("ERROR | Failed to fetch light logs."));
            }
        });

        //POST: /api/light - SWITCH LIGHT STATE OFF/ON AND SAVE LOG
        CROW_ROUTE(app, "/api/light").methods(crow::HTTPMethod::POST)([&mqtt_client](const crow::request& req)
        {
            try
            {
                nlohmann::json body = nlohmann::json::parse(req.body);

                std::string result_state = body["state"].get<std::string>() == "set_off" ? "OFF" : "ON";
                auto light_type = body["type"].get<std::string>();
                auto r_color = body["R"].get<int>();
                auto g_color = body["G"].get<int>();
                auto b_color = body["B"].get<int>();

                if (r_color > 255 || g_color > 255 || b_color > 255 || r_color < 0 || g_color < 0 || b_color < 0)
                {
                    return crow::response(400, std::string("ERROR | Invalid color."));
                }

                CROW_LOG_INFO << "LIGHT SWITCH | State: " << result_state << "\tType: " << light_type;
                CROW_LOG_INFO << "R: " << r_color << " G: " << g_color << " B: " << b_color;


                //Send pure string
                //mqtt_client.publish("/light/switch", "MSG: " + result_state + " TYPE: " + light_type);

                //Send json
                mqtt_client.publish_json("server/light/switch", body);


                crow::response res = crow::response(200, "light switched");
                return res;
            }
            catch (const mqtt::exception& e)
            {
                CROW_LOG_WARNING << "[MQTT ERROR] LIGHT SWITCH ERROR: " << e.what();
            }
            catch (const nlohmann::json::parse_error& e)
            {
                CROW_LOG_WARNING << "[DB JSON PARSE ERROR] LIGHT SWITCH ERROR: " << e.what();
                return crow::response(400, std::string("ERROR | JSON parse error"));
            }
            catch (const std::exception& e)
            {
                CROW_LOG_WARNING << "[OTHER ERROR] LIGHT SWITCH ERROR: " << e.what();
            }
            return crow::response(500, std::string("ERROR | Failed to switch light on."));
        });
    }


    //LOCK ENDPOINTS
    {
        //GET: /api/lock/state - GET CURRENT STATE OF LOCK
        CROW_ROUTE(app, "/api/lock/state")([&mqtt_client]()
        {
            try
            {
                mqtt_client.publish("server/lock/state", "STATE");
                return crow::response(200, "state triggered");
            }
            catch (const mqtt::exception& e)
            {
                CROW_LOG_WARNING << "[MQTT ERROR] LOCK STATE ERROR: " << e.what();
            }

        });


        //POST: /api/lock/unlock - UNLOCK LOCK FOR A PERIOD OF TIME e.g. 3s
        CROW_ROUTE(app, "/api/lock/unlock").methods(crow::HTTPMethod::POST)([&mqtt_client]()
        {
            try
            {
                mqtt_client.publish("server/lock/unlock", "UNLOCK");
                return crow::response(202, "Unlock triggered");
            }
            catch (const mqtt::exception& e)
            {
                CROW_LOG_WARNING << "[MQTT ERROR] LOCK UNLOCK ERROR: " << e.what();
            }
        });
    }
};

void Routes::setup_ws_routes(crow::SimpleApp& app, WSManager& ws_manager, HomeState& home_state,
                             MQTTClient& mqtt_client)
{
    CROW_WEBSOCKET_ROUTE(app, "/ws")
         .onopen([&ws_manager, &home_state](crow::websocket::connection& conn)
                                    {
                                        ws_manager.add_connection(&conn);
                                        conn.send_text(home_state.to_json().dump());
                                    })
         .onclose([&ws_manager](crow::websocket::connection& conn, const std::string& reason, uint16_t)
                                    {
                                        ws_manager.remove_connection(&conn);
                                    })
        .onmessage([&mqtt_client](crow::websocket::connection& conn, const std::string& message, bool is_binary)
                                    {
                                        //CROW_LOG_INFO << "Message received: " << message;
                                        const nlohmann::json json_msg = nlohmann::json::parse(message);
                                        const auto msg_type = json_msg.at("type");

                                        if (msg_type == "LIGHT_CHANGE")
                                        {
                                            try
                                            {
                                                mqtt_client.publish_json("server/light/change", json_msg.at("payload"));
                                            }
                                            catch (const mqtt::exception& e)
                                            {
                                                CROW_LOG_WARNING << "[MQTT ERROR] LIGHT CHANGE ERROR: " << e.what();
                                            }
                                            catch (nlohmann::json::parse_error& e)
                                            {
                                                CROW_LOG_WARNING << "[JSON ERROR] LIGHT CHANGE ERROR: " << e.what();
                                            }
                                        }
                                    });
};
