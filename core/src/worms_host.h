#pragma once
// Module surface GameShell talks to: same method names and JSON as gk::Host
// (newGame / frame / abandon). Input mapping is HostConfig::input.

#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include "worms.h"

namespace worms {

struct HostConfig {
    // View's input JSON -> bit flags (>= 0), or -1 = keep the last one.
    std::function<int(const std::string& inputJson)> input;
};

class Host {
public:
    explicit Host(HostConfig cfg);
    ~Host() = default;

    std::string snapshot();
    std::string newGame(const std::string& optionsJson);
    std::string frame(const std::string& gameId, const std::string& inputJson);
    std::string abandon(const std::string& gameId);
    std::string leaderboard();
    std::string nickname();
    std::string setNickname(const std::string& name);
    std::string postScore(const std::string& gameId);
    std::string claim(const std::string& gameId);
    std::string claimStatus(const std::string& gameId);

private:
    HostConfig cfg_;
    std::mutex mu_;
    std::string liveId_;
    Game live_;
    bool liveOk_ = false;
    std::string nick_;
    int nextId_ = 1;
    struct Posted { int64_t score = 0, ticks = 0, when = 0; std::string name; };
    std::vector<Posted> board_;
};

std::unique_ptr<Host> makeHost();

}
