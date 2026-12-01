#pragma once

#include "crow.h"

class WSManager
{
    private:
        std::vector<crow::websocket::connection*> connections;
    public:
        WSManager() = default;

        void add_connection(crow::websocket::connection* conn)
        {
            std::cout << "[WS MANAGER] Adding connection: " << conn->get_remote_ip() << std::endl;
            connections.push_back(conn);
        }

        void remove_connection(crow::websocket::connection* conn)
        {
            std::cout << "[WS MANAGER] Removing connection: " << conn->get_remote_ip() << std::endl;
            connections.erase(std::remove(connections.begin(), connections.end(), conn), connections.end());
        }

        void broadcast(const std::string& message)
        {
            std::cout << "[WS MANAGER] Broadcasting message to " << connections.size() << " connections." << std::endl;
            for (auto conn : connections)
            {
                conn->send_text(message);
            }
        }

};