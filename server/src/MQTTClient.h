#pragma once
#include <mqtt/async_client.h>
#include <utility>
#include <nlohmann/json.hpp>
#include "TSQueue.h"
#include "crow.h"

struct MQTTMessage
{
    std::string topic;
    std::string payload;
};

using MessageHandler = std::function<void(const MQTTMessage&)>;

class MQTTCallback : public virtual mqtt::callback
{
private:
   MessageHandler m_messageHandler;

public:
    explicit MQTTCallback(MessageHandler messageHandler) : m_messageHandler(std::move(messageHandler))
    {
    }

    void message_arrived(const mqtt::const_message_ptr msg) override
    {
        CROW_LOG_INFO << "[MQTT] Message arrived on topic: " << msg->get_topic();
        CROW_LOG_INFO << "[MQTT] Message payload: " << msg->to_string();
        MQTTMessage message{msg->get_topic(), msg->to_string()};

        if(m_messageHandler)
        {
            m_messageHandler(message);
        }
    }
};


class MQTTClient
{
public:
    MQTTClient(const std::string& brokerAddress, const std::string& clientId, MessageHandler onMessage)
        : m_client(brokerAddress, clientId), m_callback(std::move(onMessage))
    {
    }

    void connect()
    {
        m_client.set_callback(m_callback);

        mqtt::connect_options connOpts;
        connOpts.set_keep_alive_interval(20);
        connOpts.set_clean_session(true);
        connOpts.set_automatic_reconnect(1, 5);

        m_client.connect(connOpts)->wait();
    }

    void subscribe(const std::string& topic, const int qos)
    {
        m_client.subscribe(topic, qos)->wait();
    }


    void publish(const std::string& topic, const std::string& payload)
    {
        m_client.publish(topic, payload)->wait();
    }

    void publish_json(const std::string& topic, const nlohmann::json& payload)
    {
        m_client.publish(topic, payload.dump())->wait();
    }

    void disconnect()
    {
        mqtt::token_ptr disc_token = m_client.disconnect();
        disc_token->wait();
    }

private:
    mqtt::async_client m_client;
    MQTTCallback m_callback;
};
