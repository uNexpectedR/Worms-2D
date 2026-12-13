#include "worms_room.h"
#include <cstdlib>

#if __has_include("logos_lp_client.h") && __has_include("delivery_node.h")
#define WORMS_HAS_DELIVERY 1
#else
#define WORMS_HAS_DELIVERY 0
#endif

#if WORMS_HAS_DELIVERY
#include "delivery_node.h"
#include <mutex>
#include <sstream>

namespace worms {
namespace {

class DeliveryRoom final : public RoomNet {
public:
    DeliveryRoom() = default;
    ~DeliveryRoom() override { leave(); }

    bool join(const std::string& topic, std::string& why) override {
        leave();
        topic_ = topic;
        auto& n = gk::DeliveryNode::get("worms_core");
        handle_ = n.join(topic, [this](const std::string&, std::vector<unsigned char> bytes) {
            onBytes(std::move(bytes));
        });
        n.history(topic, 0, [this](const std::string&, std::vector<unsigned char> bytes) {
            onBytes(std::move(bytes));
        });
        why.clear();
        return true;
    }

    void leave() override {
        if (!handle_) return;
        gk::DeliveryNode::get("worms_core").leave(handle_);
        handle_ = 0;
        topic_.clear();
    }

    bool sendJson(const std::string& topic, const std::string& json, std::string& why) override {
        const std::vector<unsigned char> bytes(json.begin(), json.end());
        return gk::DeliveryNode::get("worms_core").send(topic, bytes, why);
    }

    std::string status(const std::string& topic) override {
        std::string st;
        if (gk::DeliveryNode::get("worms_core").up(topic, st)) return "ready";
        return st.empty() ? "joining" : st;
    }

    std::vector<RoomBits> take() override {
        std::lock_guard<std::mutex> l(mu_);
        std::vector<RoomBits> out;
        out.swap(q_);
        return out;
    }

private:
    void onBytes(std::vector<unsigned char> bytes) {
        const std::string s(bytes.begin(), bytes.end());
        if (s.find("\"t\":\"gk-worms-in\"") == std::string::npos) return;
        RoomBits m;
        auto num = [&](const char* key) -> int64_t {
            const std::string k = std::string("\"") + key + "\":";
            auto p = s.find(k);
            if (p == std::string::npos) return 0;
            return std::strtoll(s.c_str() + p + (int)k.size(), nullptr, 10);
        };
        m.tick = num("tick");
        m.team = (int)num("team");
        m.bits = (int)num("bits");
        m.seed = (uint32_t)num("seed");
        std::lock_guard<std::mutex> l(mu_);
        q_.push_back(m);
    }

    std::mutex mu_;
    std::vector<RoomBits> q_;
    std::string topic_;
    uint64_t handle_ = 0;
};

}  // namespace

std::unique_ptr<RoomNet> makeDeliveryRoom() {
    return std::make_unique<DeliveryRoom>();
}

}
#else
namespace worms {
std::unique_ptr<RoomNet> makeDeliveryRoom() { return nullptr; }
}
#endif
