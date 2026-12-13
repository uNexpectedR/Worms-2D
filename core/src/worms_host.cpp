#include "worms_host.h"

#include <sstream>

namespace worms {
namespace {

bool jsonTrue(const std::string& j, const char* key) {
    return j.find(std::string("\"") + key + "\":true") != std::string::npos;
}

std::string err(const std::string& e) { return std::string("{\"ok\":false,\"error\":\"") + e + "\"}"; }

std::string envelope(const Game& g) {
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
      << "}";
    return o.str();
}

}  // namespace

Host::Host(HostConfig cfg) : cfg_(std::move(cfg)) {
    if (!cfg_.input) cfg_.input = defaultInput;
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
    const uint32_t seed = parseSeed(optionsJson, (uint32_t)(0x51EDu ^ (nextId_ * 0x9E3779B9u)));
    const bool practice = jsonTrue(optionsJson, "practice");
    live_.reset(seed, practice);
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
    live_.step(bits);
    return envelope(live_);
}

std::string Host::abandon(const std::string& gameId) {
    std::lock_guard<std::mutex> l(mu_);
    if (liveOk_ && liveId_ == gameId) liveOk_ = false;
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

std::unique_ptr<Host> makeHost() {
    HostConfig c;
    c.input = defaultInput;
    return std::make_unique<Host>(std::move(c));
}

}
