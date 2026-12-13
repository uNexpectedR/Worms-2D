#include "worms_core_impl.h"
#include "worms_host.h"

struct WormsCorePrivate { std::unique_ptr<worms::Host> host; };

WormsCoreImpl::WormsCoreImpl() : d(new WormsCorePrivate) {
    d->host = worms::makeHost(worms::makeDeliveryRoom());
}
WormsCoreImpl::~WormsCoreImpl() { delete d; }

std::string WormsCoreImpl::snapshot() { return d->host->snapshot(); }
std::string WormsCoreImpl::newGame(const std::string& optionsJson) { return d->host->newGame(optionsJson); }
std::string WormsCoreImpl::frame(const std::string& gameId, const std::string& inputJson) { return d->host->frame(gameId, inputJson); }
std::string WormsCoreImpl::abandon(const std::string& gameId) { return d->host->abandon(gameId); }
std::string WormsCoreImpl::leaderboard() { return d->host->leaderboard(); }
std::string WormsCoreImpl::nickname() { return d->host->nickname(); }
std::string WormsCoreImpl::setNickname(const std::string& name) { return d->host->setNickname(name); }
std::string WormsCoreImpl::postScore(const std::string& gameId) { return d->host->postScore(gameId); }
std::string WormsCoreImpl::claim(const std::string& gameId) { return d->host->claim(gameId); }
std::string WormsCoreImpl::claimStatus(const std::string& gameId) { return d->host->claimStatus(gameId); }
