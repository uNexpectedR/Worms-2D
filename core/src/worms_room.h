#pragma once
// Logos Delivery room for two-client Worms. Implemented with gk::DeliveryNode
// (delivery_module) when the Logos SDK is on the include path.

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace worms {

struct RoomBits {
    int64_t tick = 0;
    int team = 0;
    int bits = 0;
    uint32_t seed = 0;
};

class RoomNet {
public:
    virtual ~RoomNet() = default;
    virtual bool join(const std::string& topic, std::string& why) = 0;
    virtual void leave() = 0;
    virtual bool sendJson(const std::string& topic, const std::string& json, std::string& why) = 0;
    virtual std::string status(const std::string& topic) = 0;
    virtual std::vector<RoomBits> take() = 0;
};

std::unique_ptr<RoomNet> makeDeliveryRoom();

}
