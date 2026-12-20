#pragma once
#include <string>
#include <vector>

class BrokerClient {
public:
    virtual ~BrokerClient() = default;

    virtual bool publish(const std::string& topic, const std::string& message) = 0;

    virtual std::vector<std::string> consume_all(const std::string& topic) = 0;
};