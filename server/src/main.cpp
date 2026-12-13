#include <iostream>
#include <string>
#include <thread>
#include <nlohmann/json.hpp>

#include "crow.h"
#include "MQTTClient.h"
#include "Config.hpp"
#include "Routes.h"
#include "HomeState.hpp"
#include "MQTTHandler.h"
#include "DBWorker.h"
#include "ScreenPublisher.hpp"

using json = nlohmann::json;


int main(int argc, char** argv)
{

    HomeState home_state;
    WSManager ws_manager;
    TSQueue<MQTTMessage> message_queue;
    DBWorker db_worker(message_queue);
    std::thread db_thread(&DBWorker::run, &db_worker);

    //MQTT Client
    std::string mqtt_url = Config::get_mqtt_url();
    MQTTHandler mqtt_handler(message_queue, ws_manager, home_state);
    MQTTClient mqtt_client(mqtt_url, "perun_server", [&](const MQTTMessage& msg)
    {
        mqtt_handler.handle_message(msg);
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
    mqtt_client.subscribe("device/weather/temperature", 1);
    mqtt_client.subscribe("device/light/state", 1);
    mqtt_client.subscribe("device/lock/state", 1);

    //Screen
    ScreenPublisher screen_publisher(mqtt_client, home_state);
    std::jthread screen_thread([&](std::stop_token st) { screen_publisher.run(st); });
    //HTTP & WS
    crow::SimpleApp app;
    Routes::setup_http_routes(app, mqtt_client);
    Routes::setup_ws_routes(app, ws_manager, home_state, mqtt_client);
    app.port(18080).multithreaded().run();


    //SHUTDOWN
    CROW_LOG_INFO << "[SERVER] Shutting down...";
    screen_thread.request_stop();
    screen_thread.join();
    message_queue.shutdown();
    if (db_thread.joinable())
    {
        db_thread.join();
    }


    mqtt_client.disconnect();

    return 0;
}
