#pragma once
#include <unordered_map>
#include <string>
#include <memory>
#include <stdexcept>
#include <any>

class DiContainer {
public:
    template <typename T>
    void register_instance(const std::string& name, std::shared_ptr<T> instance) {
        services_[name] = std::static_pointer_cast<void>(instance);
    }

    template <typename T>
    std::shared_ptr<T> resolve(const std::string& name) const {
        auto it = services_.find(name);
        if (it == services_.end())
            throw std::runtime_error("DiContainer: service not found: " + name);
        return std::static_pointer_cast<T>(it->second);
    }

    bool has(const std::string& name) const {
        return services_.find(name) != services_.end();
    }

private:
    std::unordered_map<std::string, std::shared_ptr<void>> services_;
};