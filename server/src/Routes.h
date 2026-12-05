#pragma once
#include "crow.h"
#include "MQTTClient.h"
#include "WSManager.hpp"
#include "HomeState.hpp"

namespace Routes{
    void setup_http_routes(crow::SimpleApp& app, MQTTClient& mqtt_client);
    void setup_ws_routes(crow::SimpleApp& app, WSManager& ws_manager, HomeState& home_state, MQTTClient& mqtt_client);
};