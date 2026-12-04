#pragma once

#include "TSQueue.h"
#include "MQTTClient.h"

class DBWorker {
public:
    explicit DBWorker(TSQueue<MQTTMessage>& queue);
    void run();

private:
    TSQueue<MQTTMessage>& m_queue;
};