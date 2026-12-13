#include "worms.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace worms {
namespace {

std::string trim(std::string s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) a++;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) b--;
    return s.substr(a, b - a);
}

uint32_t mix(uint32_t s) {
    s ^= s >> 16;
    s *= 0x7feb352du;
    s ^= s >> 15;
    s *= 0x846ca68bu;
    s ^= s >> 16;
    return s;
}

int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

}  // namespace

bool jsonBool(const std::string& j, const char* key, bool fallback) {
    const std::string t = std::string("\"") + key + "\":true";
    const std::string f = std::string("\"") + key + "\":false";
    if (j.find(t) != std::string::npos) return true;
    if (j.find(f) != std::string::npos) return false;
    return fallback;
}

bool emptyObject(const std::string& j) {
    const std::string t = trim(j);
    return t.empty() || t == "{}" || t == "null";
}

int defaultInput(const std::string& inputJson) {
    if (emptyObject(inputJson)) return -1;
    const std::string t = trim(inputJson);
    if (t.empty() || t[0] != '{') return -1;
    int v = kNone;
    if (jsonBool(inputJson, "left", false)) v |= kLeft;
    if (jsonBool(inputJson, "right", false)) v |= kRight;
    if (jsonBool(inputJson, "up", false)) v |= kUp;
    if (jsonBool(inputJson, "down", false)) v |= kDown;
    if (jsonBool(inputJson, "fire", false)) v |= kFire;
    auto p = inputJson.find("\"weapon\":");
    if (p != std::string::npos) {
        size_t q = p + 9;
        while (q < inputJson.size() && std::isspace(static_cast<unsigned char>(inputJson[q]))) q++;
        if (inputJson.compare(q, 4, "true") == 0) v |= kWeaponCycle;
        else if (q < inputJson.size() && inputJson[q] >= '0' && inputJson[q] <= '5') {
            const int n = inputJson[q] - '0';
            v |= (kWeapon0 << n);
        }
    }
    return v;
}

int parseTeam(const std::string& inputJson) {
    auto p = inputJson.find("\"team\":");
    if (p == std::string::npos) return -1;
    p += 7;
    while (p < inputJson.size() && std::isspace(static_cast<unsigned char>(inputJson[p]))) p++;
    if (p >= inputJson.size() || inputJson[p] < '0' || inputJson[p] > '9') return -1;
    const int t = (int)std::strtol(inputJson.c_str() + p, nullptr, 10);
    if (t < 0 || t >= kNTeams) return -1;
    return t;
}

int parseTeams(const std::string& optionsJson, int fallback) {
    auto read = [&](const char* key) -> int {
        const std::string k = std::string("\"") + key + "\":";
        auto p = optionsJson.find(k);
        if (p == std::string::npos) return -1;
        p += k.size();
        while (p < optionsJson.size() && std::isspace(static_cast<unsigned char>(optionsJson[p]))) p++;
        if (p >= optionsJson.size() || optionsJson[p] < '0' || optionsJson[p] > '9') return -1;
        return (int)std::strtol(optionsJson.c_str() + p, nullptr, 10);
    };
    const int teams = read("teams");
    if (teams >= 2) return clampi(teams, 2, kNTeams);
    const int players = read("players");
    if (players == 4) return 4;
    if (players == 2) return 2;
    return clampi(fallback, 2, kNTeams);
}

uint32_t parseSeed(const std::string& optionsJson, uint32_t fallback) {
    auto p = optionsJson.find("\"seed\":");
    if (p == std::string::npos) return fallback;
    return (uint32_t)std::strtoul(optionsJson.c_str() + p + 7, nullptr, 10);
}

std::string parseJsonString(const std::string& j, const char* key) {
    const std::string k = std::string("\"") + key + "\":";
    auto p = j.find(k);
    if (p == std::string::npos) return {};
    p += k.size();
    while (p < j.size() && std::isspace(static_cast<unsigned char>(j[p]))) p++;
    if (p >= j.size() || j[p] != '"') return {};
    p++;
    std::string out;
    while (p < j.size() && j[p] != '"') {
        if (j[p] == '\\' && p + 1 < j.size()) { out += j[p + 1]; p += 2; continue; }
        out += j[p++];
    }
    return out;
}

std::string sanitizeRoom(const std::string& raw) {
    std::string o;
    for (unsigned char c : raw) {
        if (std::isalnum(c) || c == '-' || c == '_') o += (char)c;
        if (o.size() >= 32) break;
    }
    return o;
}

uint32_t seedFromRoom(const std::string& room) {
    uint32_t s = 2166136261u;
    for (unsigned char c : room) {
        s ^= c;
        s *= 16777619u;
    }
    return s ? s : 1u;
}

int parseMap(const std::string& optionsJson) {
    const std::string named = parseJsonString(optionsJson, "map");
    if (named == "random") return -1;
    if (named == "hills") return 0;
    if (named == "islands") return 1;
    if (named == "cliffs") return 2;
    if (named == "cavern") return 3;
    if (named == "mesa") return 4;
    auto p = optionsJson.find("\"map\":");
    if (p == std::string::npos) return 0;
    p += 6;
    while (p < optionsJson.size() && std::isspace(static_cast<unsigned char>(optionsJson[p]))) p++;
    if (p < optionsJson.size() && optionsJson[p] == '"') return named.empty() ? 0 : 0;
    if (p < optionsJson.size() && optionsJson[p] == '-') return -1;
    return clampi((int)std::strtol(optionsJson.c_str() + p, nullptr, 10), 0, kNMaps - 1);
}

const char* weaponName(int w) {
    switch (w) {
        case kGrenade: return "Grenade";
        case kShotgun: return "Shotgun";
        case kFirePunch: return "Fire Punch";
        case kAirStrike: return "Air Strike";
        case kHolyGrenade: return "Holy Grenade";
        default: return "Bazooka";
    }
}

const char* mapName(int m) {
    switch (m) {
        case 1: return "Islands";
        case 2: return "Cliffs";
        case 3: return "Cavern";
        case 4: return "Mesa";
        default: return "Hills";
    }
}

const char* teamName(int t) {
    switch (t) {
        case 1: return "Blue";
        case 2: return "Green";
        case 3: return "Yellow";
        default: return "Red";
    }
}

namespace {
int weaponRadius(int w) {
    switch (w) {
        case kGrenade: return 22;
        case kShotgun: return 11;
        case kFirePunch: return 14;
        case kAirStrike: return 16;
        case kHolyGrenade: return 40;
        default: return kCraterR;
    }
}
int weaponDamage(int w) {
    switch (w) {
        case kGrenade: return 42;
        case kShotgun: return 28;
        case kFirePunch: return 35;
        case kAirStrike: return 32;
        case kHolyGrenade: return 80;
        default: return 50;
    }
}
bool weaponCharges(int w) {
    return w == kBazooka || w == kGrenade || w == kHolyGrenade;
}
bool weaponBounces(int w) { return w == kGrenade || w == kHolyGrenade; }
}  // namespace

bool Game::solid(int x, int y) const {
    if (x < 0 || x >= kW || y < 0) return true;
    if (y >= kH) return true;
    if (y >= kWaterY) return false;
    for (const auto& c : craters_) {
        const float dx = (float)x - c.x, dy = (float)y - c.y;
        if (dx * dx + dy * dy <= c.r * c.r) return false;
    }
    for (const auto& L : ledges_) {
        if ((float)x >= L.x && (float)x < L.x + L.w && (float)y >= L.y && (float)y < L.y + L.h) return true;
    }
    if (y < heights_[x]) return false;
    return true;
}

int Game::surfaceY(int x) const {
    return standY(x, 0);
}

int Game::standY(int x, int nearY) const {
    x = clampi(x, 0, kW - 1);
    int best = -1, bestD = 100000;
    for (int y = 1; y < kWaterY; y++) {
        if (solid(x, y) && !solid(x, y - 1)) {
            const int d = std::abs(y - nearY);
            if (d < bestD) {
                bestD = d;
                best = y;
            }
        }
    }
    return best < 0 ? kH : best;
}

Worm* Game::active() {
    if (activeWorm_ < 0 || activeWorm_ >= (int)worms_.size()) return nullptr;
    return &worms_[(size_t)activeWorm_];
}
const Worm* Game::active() const {
    if (activeWorm_ < 0 || activeWorm_ >= (int)worms_.size()) return nullptr;
    return &worms_[(size_t)activeWorm_];
}

void Game::rollTurnTimer(uint32_t mixv) {
    turnTimer_ = kTurnMin + (int)(mixv % (uint32_t)(kTurnMax - kTurnMin + 1));
}

void Game::reset(uint32_t s, bool practice, int mapId, int nTeams) {
    seed = s ? s : 1u;
    tick_ = 0;
    lastInput_ = kNone;
    craters_.clear();
    ledges_.clear();
    nLevels_ = 2;
    worms_.clear();
    proj_ = Proj{};
    activeTeam_ = 0;
    weapon_ = kBazooka;
    charging_ = false;
    chargePower_ = kChargeMin;
    settled_ = true;
    over_ = false;
    won_ = false;
    winningTeam_ = -1;
    practice_ = practice;
    nTeams_ = practice ? 2 : clampi(nTeams, 2, kNTeams);
    mapId_ = clampi(mapId, 0, kNMaps - 1);
    pendingStrike_ = 0;
    strikeX_ = 0;
    strikeWait_ = 0;
    strikeN_ = 0;
    aiHold_ = 0;
    lastScore_ = 0;
    why_.clear();
    nextId_ = 1;

    uint32_t st = seed;
    auto rnd = [&]() {
        st = mix(st + 0x9E3779B9u);
        return st;
    };
    auto bump = [&](int x) {
        const int a = (int)(mix(seed ^ (uint32_t)x * 374761393u) & 255);
        const int b = (int)(mix(seed ^ (uint32_t)(x + 19) * 668265263u) & 255);
        const int c = (int)(mix(seed ^ (uint32_t)(x * 3 + 7) * 2246822519u) & 127);
        return (a + b) / 8 + c / 6;
    };
    for (int x = 0; x < kW; x++) {
        const float t = (float)x / (float)(kW - 1);
        int h = 180;
        if (mapId_ == 0) {
            h = 150 + bump(x);
        } else if (mapId_ == 1) {
            const float l = std::exp(-((t - 0.22f) * (t - 0.22f)) / 0.018f);
            const float r = std::exp(-((t - 0.78f) * (t - 0.78f)) / 0.018f);
            h = 300 - (int)(150.f * (l + r)) + bump(x) / 2;
        } else if (mapId_ == 2) {
            const float valley = std::exp(-((t - 0.5f) * (t - 0.5f)) / 0.04f);
            h = 95 + (int)(130.f * (1.f - valley)) + bump(x) / 3;
        } else if (mapId_ == 3) {
            const float basin = std::sin(t * kPi);
            h = 70 + (int)(170.f * basin) + bump(x) / 3;
        } else {
            const float edge = t < 0.18f ? (0.18f - t) / 0.18f : (t > 0.82f ? (t - 0.82f) / 0.18f : 0.f);
            h = 130 + (int)(140.f * edge) + bump(x) / 4;
        }
        heights_[x] = clampi(h, 55, 310);
    }
    int tmp[kW];
    const int smooth = mapId_ == 4 ? 10 : 6;
    for (int x = 0; x < kW; x++) {
        int acc = 0, n = 0;
        for (int d = -smooth; d <= smooth; d++) {
            int xx = clampi(x + d, 0, kW - 1);
            acc += heights_[xx];
            n++;
        }
        tmp[x] = acc / n;
    }
    for (int x = 0; x < kW; x++) heights_[x] = tmp[x];

    auto addLedge = [&](int x, int y, int w, int h = 14) {
        x = clampi(x, 12, kW - 60);
        w = clampi(w, 48, kW - x - 12);
        y = clampi(y, 36, kWaterY - 28);
        h = clampi(h, 10, 22);
        const int mid = clampi(x + w / 2, 0, kW - 1);
        if (y + h + 12 >= heights_[mid]) return;
        ledges_.push_back(Ledge{(float)x, (float)y, (float)w, (float)h});
    };
    if (mapId_ == 0) {
        nLevels_ = 2;
        addLedge(80, heights_[120] - 78, 108);
        addLedge(420, heights_[470] - 74, 118);
    } else if (mapId_ == 1) {
        nLevels_ = 2;
        addLedge(90, 118, 96);
        addLedge(430, 114, 100);
    } else if (mapId_ == 2) {
        nLevels_ = 3;
        addLedge(28, 88, 150);
        addLedge(28, 150, 190);
        addLedge(430, 96, 160);
    } else if (mapId_ == 3) {
        nLevels_ = 4;
        addLedge(24, 46, 250, 16);
        addLedge(340, 46, 270, 16);
        addLedge(150, 128, 124);
        addLedge(380, 168, 132);
    } else {
        nLevels_ = 3;
        addLedge(70, 98, 140);
        addLedge(430, 98, 140);
        addLedge(210, 152, 210);
    }

    wind_ = kWindMin + (kWindMax - kWindMin) * ((rnd() & 1023) / 1023.f);
    rollTurnTimer(rnd());

    const int perTeam = nTeams_ >= 4 ? 1 : (2 + (int)(rnd() % 2));  // 1 each in 4P; 2 or 3 in 2P
    auto place = [&](int team, int slot) {
        Worm w;
        w.id = nextId_++;
        w.team = team;
        w.hp = kHp;
        w.aim = 0.15f;
        w.facing = team < (nTeams_ + 1) / 2 ? 1 : -1;
        w.alive = true;
        const int bandW = kW / nTeams_;
        const int band0 = team * bandW + 24;
        const int band1 = (team + 1) * bandW - 24;
        const int span = std::max(20, band1 - band0);
        w.x = (float)(band0 + (span * (slot + 1)) / (perTeam + 1));
        w.y = (float)standY((int)w.x, kWaterY - 16);
        w.grounded = true;
        if (w.y >= kWaterY) {
            w.x = (float)clampi(band0 + span / 2, 24, kW - 24);
            w.y = (float)standY((int)w.x, kWaterY - 16);
        }
        worms_.push_back(w);
    };
    for (int team = 0; team < nTeams_; team++) {
        for (int i = 0; i < perTeam; i++) place(team, i);
    }
    activeWorm_ = 0;
    for (int i = 0; i < (int)worms_.size(); i++) {
        if (worms_[(size_t)i].team == 0 && worms_[(size_t)i].alive) { activeWorm_ = i; break; }
    }
}

void Game::walk(Worm& w, int dir) {
    const int nx = clampi((int)std::lround(w.x + dir * kWalk), 4, kW - 5);
    const int sy = standY(nx, (int)std::lround(w.y));
    if (sy >= kWaterY || sy > (int)w.y + (int)kClimb) {
        w.x = (float)nx;
        w.grounded = false;
        return;
    }
    if (std::abs((float)sy - w.y) <= kClimb) {
        w.x = (float)nx;
        w.y = (float)sy;
        w.vy = 0;
        w.grounded = true;
    }
}

void Game::explode(float x, float y, int weapon) {
    const float rr = (float)weaponRadius(weapon);
    craters_.push_back(Crater{x, y, rr});
    proj_.active = false;
    const float R = rr * 2.f;
    const float dmg0 = (float)weaponDamage(weapon);
    for (auto& w : worms_) {
        if (!w.alive) continue;
        const float dx = w.x - x, dy = w.y - y;
        const float d = std::sqrt(dx * dx + dy * dy);
        if (d > R) continue;
        const float falloff = 1.f - d / R;
        const int dmg = std::max(1, (int)std::lround(dmg0 * falloff));
        w.hp -= dmg;
        const float nx = d > 0.1f ? dx / d : (float)w.facing;
        const float ny = d > 0.1f ? dy / d : -1.f;
        w.vx += nx * 4.f * falloff;
        w.vy += ny * 4.f * falloff - 2.5f * falloff;
        w.grounded = false;
        if (w.hp <= 0) { w.hp = 0; w.alive = false; }
    }
    settled_ = false;
}

void Game::fireShotgun(Worm& w) {
    for (int pellet = 0; pellet < 2; pellet++) {
        const float spread = pellet == 0 ? -0.14f : 0.14f;
        const float ca = std::cos(w.aim + spread), sa = std::sin(w.aim + spread);
        float x = w.x + (float)w.facing * 8.f * ca;
        float y = w.y - 8.f - 8.f * sa;
        bool hit = false;
        for (int d = 0; d < 48; d++) {
            x += (float)w.facing * ca * 2.4f;
            y -= sa * 2.4f;
            if (y >= kWaterY || solid((int)x, (int)y)) {
                explode(x, y, kShotgun);
                hit = true;
                break;
            }
        }
        if (!hit) explode(x, y, kShotgun);
    }
}

void Game::firePunch(Worm& w) {
    explode(w.x + (float)w.facing * 18.f, w.y - 8.f, kFirePunch);
}

void Game::startAirStrike(Worm& w) {
    const float ca = std::cos(w.aim), sa = std::sin(w.aim);
    float x = w.x + (float)w.facing * 70.f * ca;
    x = std::clamp(x, 24.f, (float)kW - 24.f);
    (void)sa;
    pendingStrike_ = 3;
    strikeX_ = x;
    strikeWait_ = 8;
    strikeN_ = 0;
    settled_ = false;
}

void Game::dropStrikeBomb() {
    proj_.active = true;
    proj_.weapon = kAirStrike;
    proj_.x = strikeX_ + (float)(strikeN_ - 1) * 22.f;
    proj_.y = 6.f;
    proj_.vx = wind_ * 10.f;
    proj_.vy = 2.2f;
    proj_.fuse = 0;
    strikeN_++;
    pendingStrike_--;
    strikeWait_ = 9;
}

void Game::fireShot(Worm& w, float power) {
    if (weapon_ == kShotgun) { fireShotgun(w); return; }
    if (weapon_ == kFirePunch) { firePunch(w); return; }
    if (weapon_ == kAirStrike) { startAirStrike(w); return; }
    power = std::clamp(power, kChargeMin, kChargeMax);
    const float speed = 5.5f + 11.f * power;
    const float ca = std::cos(w.aim), sa = std::sin(w.aim);
    proj_.active = true;
    proj_.weapon = weapon_;
    proj_.x = w.x + (float)w.facing * 10.f * ca;
    proj_.y = w.y - 8.f - 10.f * sa;
    proj_.vx = (float)w.facing * ca * speed;
    proj_.vy = -sa * speed;
    if (weapon_ == kGrenade) proj_.fuse = kGrenadeFuse;
    else if (weapon_ == kHolyGrenade) proj_.fuse = kHolyFuse;
    else proj_.fuse = 0;
}

void Game::stepProj() {
    if (!proj_.active) return;
    if (weaponBounces(proj_.weapon) && proj_.fuse > 0) {
        proj_.fuse--;
        if (proj_.fuse <= 0) { explode(proj_.x, proj_.y, proj_.weapon); return; }
    }
    proj_.vy += kGravity;
    if (proj_.weapon == kBazooka || proj_.weapon == kAirStrike) proj_.vx += wind_;
    float nx = proj_.x + proj_.vx;
    float ny = proj_.y + proj_.vy;
    const int steps = 4;
    for (int i = 0; i < steps; i++) {
        const float px = proj_.x + (nx - proj_.x) * (float)(i + 1) / (float)steps;
        const float py = proj_.y + (ny - proj_.y) * (float)(i + 1) / (float)steps;
        if (py >= kWaterY) { proj_.active = false; settled_ = false; return; }
        if (solid((int)px, (int)py)) {
            if (weaponBounces(proj_.weapon)) {
                proj_.x = px - proj_.vx * 0.2f;
                proj_.y = py - proj_.vy * 0.2f;
                const float rest = proj_.weapon == kHolyGrenade ? 0.62f : 0.55f;
                proj_.vy = -proj_.vy * rest;
                proj_.vx *= proj_.weapon == kHolyGrenade ? 0.78f : 0.72f;
                if (std::abs(proj_.vy) < 0.4f) proj_.vy = 0;
                return;
            }
            explode(px, py, proj_.weapon);
            return;
        }
    }
    proj_.x = nx;
    proj_.y = ny;
    if (proj_.x < -20 || proj_.x > kW + 20 || proj_.y < -40) { proj_.active = false; settled_ = false; }
}

void Game::physicsWorms() {
    for (auto& w : worms_) {
        if (!w.alive) continue;
        if (w.grounded) {
            if (!solid((int)w.x, (int)w.y + 1) && !solid((int)w.x, (int)w.y)) {
                w.grounded = false;
            } else {
                w.y = (float)standY((int)w.x, (int)std::lround(w.y));
                w.vx = 0;
                w.vy = 0;
            }
        }
        if (!w.grounded) {
            w.vy += kGravity;
            w.x += w.vx;
            w.y += w.vy;
            w.x = std::clamp(w.x, 4.f, (float)kW - 5);
            if (w.y >= kWaterY) {
                w.y = (float)kWaterY;
                w.hp = 0;
                w.alive = false;
                continue;
            }
            if (solid((int)w.x, (int)w.y)) {
                w.y = (float)standY((int)w.x, (int)std::lround(w.y));
                w.vx = 0;
                w.vy = 0;
                w.grounded = true;
            }
        }
        if (w.y >= kWaterY) { w.hp = 0; w.alive = false; }
    }
}

bool Game::wormsSettled() const {
    if (proj_.active) return false;
    for (const auto& w : worms_) {
        if (!w.alive) continue;
        if (!w.grounded || std::abs(w.vy) > 0.2f || std::abs(w.vx) > 0.2f) return false;
    }
    return true;
}

void Game::nextTurn() {
    charging_ = false;
    chargePower_ = kChargeMin;
    aiHold_ = 0;
    uint32_t st = mix(seed ^ (uint32_t)tick_ * 0x85ebca6bu);
    wind_ = kWindMin + (kWindMax - kWindMin) * ((st & 1023) / 1023.f);
    rollTurnTimer(st >> 10);
    const int n = (int)worms_.size();
    if (n == 0) return;
    const int start = activeWorm_;
    int team = (activeTeam_ + 1) % nTeams_;
    for (int pass = 0; pass < nTeams_; pass++) {
        for (int i = 1; i <= n; i++) {
            const int idx = (start + i) % n;
            if (worms_[(size_t)idx].alive && worms_[(size_t)idx].team == team) {
                activeWorm_ = idx;
                activeTeam_ = team;
                return;
            }
        }
        team = (team + 1) % nTeams_;
    }
}

void Game::checkWin() {
    bool live[kNTeams] = {};
    int nLive = 0, last = -1;
    for (const auto& w : worms_) {
        if (!w.alive) continue;
        const int t = clampi(w.team, 0, kNTeams - 1);
        if (!live[t]) {
            live[t] = true;
            nLive++;
            last = t;
        }
    }
    if (nLive <= 1) {
        over_ = true;
        winningTeam_ = nLive == 1 ? last : -1;
        won_ = winningTeam_ >= 0;
        why_ = winningTeam_ < 0 ? std::string("draw") : (std::string(teamName(winningTeam_)) + " wins");
        int hp = 0;
        for (const auto& w : worms_) if (w.alive && w.team == winningTeam_) hp += w.hp;
        lastScore_ = winningTeam_ < 0 ? 0 : hp;
    }
}

void Game::aiStep() {
    Worm* me = active();
    if (!me || !me->alive) return;
    const Worm* tgt = nullptr;
    float best = 1e9f;
    for (const auto& o : worms_) {
        if (!o.alive || o.team == me->team) continue;
        const float dx = o.x - me->x, dy = o.y - me->y;
        const float d = dx * dx + dy * dy;
        if (d < best) { best = d; tgt = &o; }
    }
    if (!tgt) return;
    const float dx = tgt->x - me->x;
    me->facing = dx >= 0 ? 1 : -1;
    const float ax = std::max(8.f, std::abs(dx));
    const float ay = me->y - tgt->y;  // +up for aim
    const float desired = std::atan2(ay, ax);
    if (me->aim < desired - kAimStep) me->aim = std::min(kAimMax, me->aim + kAimStep);
    else if (me->aim > desired + kAimStep) me->aim = std::max(kAimMin, me->aim - kAimStep);
    else me->aim = desired;
    aiHold_++;
    if (aiHold_ < 10) return;
    if (!charging_) {
        charging_ = true;
        chargePower_ = kChargeMin;
        return;
    }
    if (chargePower_ < 0.7f) {
        chargePower_ = std::min(kChargeMax, chargePower_ + kChargeStep);
        return;
    }
    charging_ = false;
    fireShot(*me, chargePower_);
    settled_ = false;
    aiHold_ = 0;
}

void Game::step(int input) {
    if (input < 0) input = lastInput_;
    const int prev = lastInput_;
    lastInput_ = input;
    tick_++;
    if (over_) return;

    physicsWorms();
    if (proj_.active) stepProj();
    if (!proj_.active && pendingStrike_ > 0) {
        if (strikeWait_ > 0) strikeWait_--;
        else dropStrikeBomb();
    }
    physicsWorms();
    checkWin();
    if (over_) return;

    const bool inFlight = proj_.active || pendingStrike_ > 0 || !wormsSettled();
    Worm* w = active();
    if ((!w || !w->alive) && !inFlight) {
        nextTurn();
        w = active();
        if (!w || !w->alive) return;
    }
    const bool aiTurn = practice_ && activeTeam_ == 1;
    if (aiTurn) input = kNone;  // ignore human move/fire on the AI side

    if (w && w->alive && !inFlight && aiTurn) {
        if (turnTimer_ > 0) turnTimer_--;
        if (turnTimer_ <= 0) nextTurn();
        else aiStep();
    } else if (w && w->alive && !inFlight) {
        if ((input & kWeaponCycle) && !(prev & kWeaponCycle)) weapon_ = (weapon_ + 1) % kNWeapons;
        if (input & kWeapon0) weapon_ = kBazooka;
        if (input & kWeapon1) weapon_ = kGrenade;
        if (input & kWeapon2) weapon_ = kShotgun;
        if (input & kWeapon3) weapon_ = kFirePunch;
        if (input & kWeapon4) weapon_ = kAirStrike;
        if (input & kWeapon5) weapon_ = kHolyGrenade;
        if (input & kUp) w->aim = std::min(kAimMax, w->aim + kAimStep);
        if (input & kDown) w->aim = std::max(kAimMin, w->aim - kAimStep);
        if (!charging_) {
            if (input & kLeft) { w->facing = -1; walk(*w, -1); }
            if (input & kRight) { w->facing = 1; walk(*w, 1); }
            if (turnTimer_ > 0) turnTimer_--;
            if (turnTimer_ <= 0) nextTurn();
        }
    }

    if (!aiTurn && w && w->alive && !proj_.active && pendingStrike_ == 0) {
        const bool fire = (input & kFire) != 0;
        const bool was = (prev & kFire) != 0;
        if (!weaponCharges(weapon_)) {
            if (fire && !was && wormsSettled() && !charging_) {
                fireShot(*w, kChargeMax);
                settled_ = false;
            }
        } else {
            if (fire && !charging_ && wormsSettled()) {
                charging_ = true;
                chargePower_ = kChargeMin;
            }
            if (charging_ && fire) chargePower_ = std::min(kChargeMax, chargePower_ + kChargeStep);
            if (charging_ && was && !fire) {
                charging_ = false;
                fireShot(*w, chargePower_);
                settled_ = false;
            }
        }
    }

    if (!inFlight && !charging_ && !proj_.active && wormsSettled() && !settled_) {
        settled_ = true;
        nextTurn();
    }
}

std::string Game::pictureJson() const {
    std::ostringstream o;
    o << std::fixed << std::setprecision(3);
    o << "\"seed\":" << seed
      << ",\"width\":" << kW << ",\"height\":" << kH
      << ",\"wind\":" << wind_
      << ",\"activeTeam\":" << activeTeam_
      << ",\"activeWorm\":" << (active() ? active()->id : 0)
      << ",\"winningTeam\":" << winningTeam_
      << ",\"turnTimer\":" << turnTimer_
      << ",\"charging\":" << (charging_ ? "true" : "false")
      << ",\"chargePower\":" << chargePower_
      << ",\"weapon\":" << weapon_
      << ",\"weaponName\":\"" << weaponName(weapon_) << "\""
      << ",\"map\":" << mapId_
      << ",\"mapName\":\"" << mapName(mapId_) << "\""
      << ",\"nTeams\":" << nTeams_
      << ",\"nLevels\":" << nLevels_
      << ",\"heights\":[";
    for (int x = 0; x < kW; x++) {
        if (x) o << ",";
        o << heights_[x];
    }
    o << "],\"ledges\":[";
    for (size_t i = 0; i < ledges_.size(); i++) {
        if (i) o << ",";
        o << "{\"x\":" << ledges_[i].x << ",\"y\":" << ledges_[i].y
          << ",\"w\":" << ledges_[i].w << ",\"h\":" << ledges_[i].h << "}";
    }
    o << "],\"craters\":[";
    for (size_t i = 0; i < craters_.size(); i++) {
        if (i) o << ",";
        o << "{\"x\":" << craters_[i].x << ",\"y\":" << craters_[i].y << ",\"r\":" << craters_[i].r << "}";
    }
    o << "],\"worms\":[";
    for (size_t i = 0; i < worms_.size(); i++) {
        const auto& w = worms_[i];
        if (i) o << ",";
        o << "{\"id\":" << w.id << ",\"team\":" << w.team << ",\"x\":" << w.x << ",\"y\":" << w.y
          << ",\"hp\":" << w.hp << ",\"aim\":" << w.aim << ",\"facing\":" << w.facing
          << ",\"alive\":" << (w.alive ? "true" : "false") << "}";
    }
    o << "],\"proj\":{\"active\":" << (proj_.active ? "true" : "false")
      << ",\"x\":" << proj_.x << ",\"y\":" << proj_.y << ",\"weapon\":" << proj_.weapon << "}";
    return o.str();
}

}  // namespace worms
