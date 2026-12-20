#pragma once
#include "broker_client.h"
#include <mutex>
#include <string>

class RabbitMqBrokerClient : public BrokerClient {
public:
    RabbitMqBrokerClient(const std::string& host,
                         int port,
                         const std::string& user,
                         const std::string& password,
                         const std::string& vhost = "/");
    ~RabbitMqBrokerClient() override;

    bool publish(const std::string& topic, const std::string& message) override;
    std::vector<std::string> consume_all(const std::string& topic) override;

private:
    struct Impl;
    Impl* impl_;
    std::mutex mtx_;
};