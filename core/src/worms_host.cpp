#include "worms_host.h"

#include <cstdlib>
#include <sstream>

namespace worms {
namespace {

bool jsonTrue(const std::string& j, const char* key) {
    return j.find(std::string("\"") + key + "\":true") != std::string::npos;
}

std::string err(const std::string& e) { return std::string("{\"ok\":false,\"error\":\"") + e + "\"}"; }

std::string envelope(const Game& g, const std::string& extra = {}) {
    std::ostringstream o;
    o << "{\"ok\":true"
      << ",\"tick\":" << g.tick()
      << ",\"seconds\":" << (g.tick() / kTickHz)
      << ",\"over\":" << (g.over_ ? "true" : "false")
      << ",\"won\":" << (g.won_ ? "true" : "false")
      << ",\"why\":\"" << g.why_ << "\""
      << ",\"claimBytes\":0"
      << ",\"maxClaimBytes\":3584"
      << ",\"claimable\":" << (g.practice_ ? "false" : "true")
      << ",\"practice\":" << (g.practice_ ? "true" : "false")
      << ",\"proofs\":{\"found\":0,\"need\":0,\"queued\":0,\"digesting\":false,\"hashRate\":0}";
    if (g.over_) o << ",\"check\":{\"state\":\"done\",\"result\":{\"ok\":true}}";
    else o << ",\"check\":{\"state\":\"\"}";
    o << ",\"stage\":{\"w\":" << kW << ",\"h\":" << kH << "},"
      << g.pictureJson()
      << extra
      << "}";
    return o.str();
}

int jsonInt(const std::string& j, const char* key, int fallback) {
    const std::string k = std::string("\"") + key + "\":";
    auto p = j.find(k);
    if (p == std::string::npos) return fallback;
    return (int)std::strtol(j.c_str() + p + (int)k.size(), nullptr, 10);
}

}  // namespace

Host::Host(HostConfig cfg) : cfg_(std::move(cfg)) {
    if (!cfg_.input) cfg_.input = defaultInput;
}

Host::~Host() {
    if (cfg_.room) cfg_.room->leave();
}

std::string Host::roomExtra() const {
    if (room_.empty()) return {};
    std::ostringstream o;
    o << ",\"room\":\"" << room_ << "\",\"localTeam\":" << localTeam_;
    if (cfg_.room) o << ",\"delivery\":\"" << cfg_.room->status(topic_) << "\"";
    return o.str();
}

std::string Host::snapshot() {
    std::lock_guard<std::mutex> l(mu_);
    std::ostringstream o;
    o << "{\"ok\":true,\"game\":\"worms\",\"rulesVersion\":1,\"tickHz\":" << kTickHz;
    if (liveOk_) o << ",\"gameId\":\"" << liveId_ << "\",\"seed\":" << live_.seed;
    o << "}";
    return o.str();
}

std::string Host::newGame(const std::string& optionsJson) {
    std::lock_guard<std::mutex> l(mu_);
    liveOk_ = false;
    if (cfg_.room) cfg_.room->leave();
    room_.clear();
    topic_.clear();
    remoteBits_.clear();
    lastEnvelope_.clear();
    localTeam_ = 0;

    const std::string room = sanitizeRoom(parseJsonString(optionsJson, "room"));
    const bool practice = jsonTrue(optionsJson, "practice");
    uint32_t seed = parseSeed(optionsJson, 0);

    if (!room.empty()) {
        if (!cfg_.room) {
            return err("delivery_module APIs missing at compile (logos_lp_client.h / gk::DeliveryNode)");
        }
        if (practice) return err("room match is not practice");
        topic_ = "/gk-worms/1/room/" + room + "/json";
        std::string why;
        if (!cfg_.room->join(topic_, why)) {
            return err(why.empty() ? "delivery join failed" : why);
        }
        room_ = room;
        const int nTeams = parseTeams(optionsJson, 4);
        localTeam_ = jsonInt(optionsJson, "team", 0);
        if (localTeam_ < 0) localTeam_ = 0;
        if (localTeam_ >= nTeams) localTeam_ = nTeams - 1;
        if (!seed) seed = seedFromRoom(room);
        int mapId = parseMap(optionsJson);
        if (mapId < 0) mapId = (int)(seed % (uint32_t)kNMaps);
        live_.reset(seed, false, mapId, nTeams);
        liveId_ = "w" + std::to_string(nextId_++);
        liveOk_ = true;
        std::ostringstream o;
        o << "{\"ok\":true,\"gameId\":\"" << liveId_ << "\""
          << ",\"params\":{}"
          << ",\"pow\":{\"bits\":0}"
          << ",\"goal\":0"
          << ",\"tickHz\":" << kTickHz
          << ",\"scored\":false"
          << ",\"claimable\":false"
          << ",\"practice\":false"
          << ",\"beacon\":null"
          << ",\"threads\":1"
          << ",\"seed\":" << live_.seed
          << ",\"width\":" << kW << ",\"height\":" << kH
          << ",\"stage\":{\"w\":" << kW << ",\"h\":" << kH << "},"
          << live_.pictureJson()
          << roomExtra()
          << "}";
        return o.str();
    }

    if (!seed) seed = (uint32_t)(0x51EDu ^ (nextId_ * 0x9E3779B9u));
    int mapId = parseMap(optionsJson);
    if (mapId < 0) mapId = (int)(seed % (uint32_t)kNMaps);
    const int nTeams = practice ? 2 : parseTeams(optionsJson, 2);
    live_.reset(seed, practice, mapId, nTeams);
    liveId_ = "w" + std::to_string(nextId_++);
    liveOk_ = true;
    std::ostringstream o;
    o << "{\"ok\":true,\"gameId\":\"" << liveId_ << "\""
      << ",\"params\":{}"
      << ",\"pow\":{\"bits\":0}"
      << ",\"goal\":0"
      << ",\"tickHz\":" << kTickHz
      << ",\"scored\":false"
      << ",\"claimable\":" << (practice ? "false" : "true")
      << ",\"practice\":" << (practice ? "true" : "false")
      << ",\"beacon\":" << (practice ? "null" : "{\"id\":0}")
      << ",\"threads\":1"
      << ",\"seed\":" << live_.seed
      << ",\"width\":" << kW << ",\"height\":" << kH
      << ",\"stage\":{\"w\":" << kW << ",\"h\":" << kH << "},"
      << live_.pictureJson()
      << "}";
    return o.str();
}

std::string Host::frame(const std::string& gameId, const std::string& inputJson) {
    std::lock_guard<std::mutex> l(mu_);
    if (!liveOk_ || liveId_ != gameId) return err("no such game");
    int bits = cfg_.input(inputJson);
    const int side = parseTeam(inputJson);
    if (side >= 0 && side != live_.activeTeam_) bits = kNone;
    if (bits < 0) bits = live_.lastInput_;

    if (!room_.empty() && cfg_.room) {
        for (const auto& m : cfg_.room->take()) {
            if (m.team == localTeam_) continue;
            if (m.seed && m.seed != live_.seed) continue;
            if (m.tick < live_.tick()) continue;
            remoteBits_[m.tick] = m.bits;
        }
        const int64_t tick = live_.tick();
        const bool ours = live_.activeTeam_ == localTeam_;
        if (ours) {
            std::ostringstream msg;
            msg << "{\"t\":\"gk-worms-in\",\"tick\":" << tick
                << ",\"team\":" << localTeam_
                << ",\"bits\":" << bits
                << ",\"seed\":" << live_.seed << "}";
            std::string why;
            cfg_.room->sendJson(topic_, msg.str(), why);
            live_.step(bits);
            lastEnvelope_ = envelope(live_, roomExtra());
            return lastEnvelope_;
        }
        auto it = remoteBits_.find(tick);
        if (it == remoteBits_.end()) {
            if (lastEnvelope_.empty()) lastEnvelope_ = envelope(live_, roomExtra());
            return lastEnvelope_;
        }
        const int remote = it->second;
        remoteBits_.erase(it);
        live_.step(remote);
        lastEnvelope_ = envelope(live_, roomExtra());
        return lastEnvelope_;
    }

    live_.step(bits);
    return envelope(live_);
}

std::string Host::abandon(const std::string& gameId) {
    std::lock_guard<std::mutex> l(mu_);
    if (liveOk_ && liveId_ == gameId) liveOk_ = false;
    if (cfg_.room) cfg_.room->leave();
    room_.clear();
    topic_.clear();
    remoteBits_.clear();
    lastEnvelope_.clear();
    return "{\"ok\":true}";
}

std::string Host::leaderboard() {
    std::lock_guard<std::mutex> l(mu_);
    std::ostringstream o;
    o << "{\"ok\":true,\"status\":" << (board_.empty() ? "\"local\"" : "\"local\"")
      << ",\"unit\":\"hp\",\"lowerIsBetter\":false,\"nickname\":\"" << nick_ << "\",\"entries\":[";
    for (size_t i = 0; i < board_.size() && i < 10; i++) {
        if (i) o << ",";
        o << "{\"rank\":" << (i + 1) << ",\"score\":" << board_[i].score << ",\"ticks\":" << board_[i].ticks
          << ",\"name\":\"" << board_[i].name << "\",\"when\":" << board_[i].when << ",\"mine\":true}";
    }
    o << "],\"count\":" << board_.size() << "}";
    return o.str();
}

std::string Host::nickname() {
    std::lock_guard<std::mutex> l(mu_);
    return std::string("{\"ok\":true,\"name\":\"") + nick_ + "\"}";
}

std::string Host::setNickname(const std::string& name) {
    std::lock_guard<std::mutex> l(mu_);
    nick_ = name.size() > 24 ? name.substr(0, 24) : name;
    return std::string("{\"ok\":true,\"name\":\"") + nick_ + "\"}";
}

std::string Host::postScore(const std::string& gameId) {
    std::lock_guard<std::mutex> l(mu_);
    if (!liveOk_ || liveId_ != gameId) return err("no such game");
    if (live_.practice_) return err("a practice game can't be posted");
    if (!live_.over_) return err("the game isn't over");
    if (live_.winningTeam_ < 0) return err("this game has no score (it wasn't won)");
    Posted p;
    p.score = live_.lastScore_;
    p.ticks = live_.tick();
    p.name = nick_;
    p.when = live_.tick();
    board_.insert(board_.begin(), p);
    std::ostringstream o;
    o << "{\"ok\":true,\"score\":" << p.score << ",\"ticks\":" << p.ticks << ",\"name\":\"" << p.name << "\"}";
    return o.str();
}

std::string Host::claim(const std::string& gameId) {
    (void)gameId;
    return err("claiming isn't available here");
}

std::string Host::claimStatus(const std::string& gameId) {
    (void)gameId;
    return "{\"ok\":true,\"available\":false,\"state\":\"\"}";
}

std::unique_ptr<Host> makeHost(std::unique_ptr<RoomNet> room) {
    HostConfig c;
    c.input = defaultInput;
    c.room = std::move(room);
    return std::make_unique<Host>(std::move(c));
}

}
