#pragma once

#include <string>
#include "logos_module_context.h"

struct WormsCorePrivate;

/**
 * WormsCoreImpl - Basecamp module glue. Forwards to worms::Host, one line per method.
 * GameShell calls these names via logos.callModuleAsync (never a blocking call in the view).
 *
 * Module glue rules: every public method returns a JSON string, no default arguments, at most
 * 4 arguments, no trailing comments on declarations.
 */
class WormsCoreImpl : public LogosModuleContext
{
public:
    WormsCoreImpl();
    ~WormsCoreImpl() override;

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
    WormsCorePrivate* d;
};
