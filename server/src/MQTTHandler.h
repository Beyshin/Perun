#pragma once
#include "TSQueue.h"
#include "WSManager.hpp"
#include "HomeState.hpp"
#include "MQTTClient.h"

class MQTTHandler {
  WSManager& m_ws_manager;
    HomeState& m_home_state;
    TSQueue<MQTTMessage>& m_queue;
  public:
    MQTTHandler(TSQueue<MQTTMessage>& queue, WSManager& ws_manager, HomeState& home_state);
    void handle_message(const MQTTMessage& msg) const;
};