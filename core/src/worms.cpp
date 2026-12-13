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
        else if (q < inputJson.size() && inputJson[q] == '0') v |= kWeapon0;
        else if (q < inputJson.size() && inputJson[q] == '1') v |= kWeapon1;
    }
    return v;
}

int parseTeam(const std::string& inputJson) {
    if (inputJson.find("\"team\":0") != std::string::npos) return 0;
    if (inputJson.find("\"team\":1") != std::string::npos) return 1;
    return -1;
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

bool Game::solid(int x, int y) const {
    if (x < 0 || x >= kW || y < 0) return true;
    if (y >= kH) return true;
    if (y >= kWaterY) return false;
    if (y < heights_[x]) return false;
    for (const auto& c : craters_) {
        const float dx = (float)x - c.x, dy = (float)y - c.y;
        if (dx * dx + dy * dy <= c.r * c.r) return false;
    }
    return true;
}

int Game::surfaceY(int x) const {
    x = clampi(x, 0, kW - 1);
    for (int y = 0; y < kWaterY; y++) if (solid(x, y)) return y;
    return kH;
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

void Game::reset(uint32_t s, bool practice) {
    seed = s ? s : 1u;
    tick_ = 0;
    lastInput_ = kNone;
    craters_.clear();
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
    aiHold_ = 0;
    lastScore_ = 0;
    why_.clear();
    nextId_ = 1;

    uint32_t st = seed;
    auto rnd = [&]() {
        st = mix(st + 0x9E3779B9u);
        return st;
    };
    for (int x = 0; x < kW; x++) {
        const int a = (int)(mix(seed ^ (uint32_t)x * 374761393u) & 255);
        const int b = (int)(mix(seed ^ (uint32_t)(x + 19) * 668265263u) & 255);
        const int c = (int)(mix(seed ^ (uint32_t)(x * 3 + 7) * 2246822519u) & 127);
        heights_[x] = 140 + (a + b) / 6 + c / 4;  // ~140–240
        heights_[x] = clampi(heights_[x], 90, 280);
    }
    // Smooth so walking is possible.
    int tmp[kW];
    for (int x = 0; x < kW; x++) {
        int acc = 0, n = 0;
        for (int d = -6; d <= 6; d++) {
            int xx = clampi(x + d, 0, kW - 1);
            acc += heights_[xx];
            n++;
        }
        tmp[x] = acc / n;
    }
    for (int x = 0; x < kW; x++) heights_[x] = tmp[x];

    wind_ = kWindMin + (kWindMax - kWindMin) * ((rnd() & 1023) / 1023.f);
    rollTurnTimer(rnd());

    const int perTeam = 2 + (int)(rnd() % 2);  // 2 or 3
    auto place = [&](int team, int slot) {
        Worm w;
        w.id = nextId_++;
        w.team = team;
        w.hp = kHp;
        w.aim = 0.15f;
        w.facing = team == 0 ? 1 : -1;
        w.alive = true;
        const int band0 = team == 0 ? 40 : kW / 2 + 40;
        const int band1 = team == 0 ? kW / 2 - 40 : kW - 40;
        const int span = std::max(20, band1 - band0);
        w.x = (float)(band0 + (span * (slot + 1)) / (perTeam + 1));
        w.y = (float)surfaceY((int)w.x);
        w.grounded = true;
        if (w.y >= kWaterY) {
            w.x = team == 0 ? 80.f : (float)(kW - 80);
            w.y = (float)surfaceY((int)w.x);
        }
        worms_.push_back(w);
    };
    for (int i = 0; i < perTeam; i++) place(0, i);
    for (int i = 0; i < perTeam; i++) place(1, i);
    activeWorm_ = 0;
    for (int i = 0; i < (int)worms_.size(); i++) {
        if (worms_[(size_t)i].team == 0 && worms_[(size_t)i].alive) { activeWorm_ = i; break; }
    }
}

void Game::walk(Worm& w, int dir) {
    const int nx = clampi((int)std::lround(w.x + dir * kWalk), 4, kW - 5);
    const int sy = surfaceY(nx);
    if (sy >= kWaterY) {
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

void Game::fireShot(Worm& w, float power) {
    power = std::clamp(power, kChargeMin, kChargeMax);
    // aim +up (screen y grows down). facing right, aim 0 → horizontal.
    const float speed = 5.5f + 11.f * power;
    const float ca = std::cos(w.aim), sa = std::sin(w.aim);
    proj_.active = true;
    proj_.weapon = weapon_;
    proj_.x = w.x + (float)w.facing * 10.f * ca;
    proj_.y = w.y - 8.f - 10.f * sa;
    proj_.vx = (float)w.facing * ca * speed;
    proj_.vy = -sa * speed;
    proj_.fuse = weapon_ == kGrenade ? kGrenadeFuse : 0;
}

void Game::explode(float x, float y) {
    craters_.push_back(Crater{x, y, (float)kCraterR});
    proj_.active = false;
    const float R = (float)kCraterR * 2.f;
    for (auto& w : worms_) {
        if (!w.alive) continue;
        const float dx = w.x - x, dy = w.y - y;
        const float d = std::sqrt(dx * dx + dy * dy);
        if (d > R) continue;
        const float falloff = 1.f - d / R;
        const int dmg = std::max(1, (int)std::lround(50.f * falloff));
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

void Game::stepProj() {
    if (!proj_.active) return;
    if (proj_.weapon == kGrenade && proj_.fuse > 0) {
        proj_.fuse--;
        if (proj_.fuse <= 0) { explode(proj_.x, proj_.y); return; }
    }
    proj_.vy += kGravity;
    if (proj_.weapon == kBazooka) proj_.vx += wind_;
    float nx = proj_.x + proj_.vx;
    float ny = proj_.y + proj_.vy;
    // Substep against terrain.
    const int steps = 4;
    for (int i = 0; i < steps; i++) {
        const float px = proj_.x + (nx - proj_.x) * (float)(i + 1) / (float)steps;
        const float py = proj_.y + (ny - proj_.y) * (float)(i + 1) / (float)steps;
        if (py >= kWaterY) { proj_.active = false; settled_ = false; return; }
        if (solid((int)px, (int)py)) {
            if (proj_.weapon == kBazooka) { explode(px, py); return; }
            // Grenade bounce on uncarved ground.
            proj_.x = px - proj_.vx * 0.2f;
            proj_.y = py - proj_.vy * 0.2f;
            proj_.vy = -proj_.vy * 0.55f;
            proj_.vx *= 0.72f;
            if (std::abs(proj_.vy) < 0.4f) proj_.vy = 0;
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
                w.y = (float)surfaceY((int)w.x);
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
                w.y = (float)surfaceY((int)w.x);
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
    int team = 1 - activeTeam_;
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 1; i <= n; i++) {
            const int idx = (start + i) % n;
            if (worms_[(size_t)idx].alive && worms_[(size_t)idx].team == team) {
                activeWorm_ = idx;
                activeTeam_ = team;
                return;
            }
        }
        team = 1 - team;
    }
}

void Game::checkWin() {
    bool t0 = false, t1 = false;
    for (const auto& w : worms_) {
        if (!w.alive) continue;
        if (w.team == 0) t0 = true;
        else t1 = true;
    }
    if (!t0 || !t1) {
        over_ = true;
        if (t0 && !t1) winningTeam_ = 0;
        else if (t1 && !t0) winningTeam_ = 1;
        else winningTeam_ = -1;
        won_ = winningTeam_ >= 0;
        why_ = winningTeam_ < 0 ? "draw" : (winningTeam_ == 0 ? "Red wins" : "Blue wins");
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
    physicsWorms();
    checkWin();
    if (over_) return;

    const bool inFlight = proj_.active || !wormsSettled();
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
        if ((input & kWeaponCycle) && !(prev & kWeaponCycle)) weapon_ = 1 - weapon_;
        if (input & kWeapon0) weapon_ = kBazooka;
        if (input & kWeapon1) weapon_ = kGrenade;
        if (input & kUp) w->aim = std::min(kAimMax, w->aim + kAimStep);
        if (input & kDown) w->aim = std::max(kAimMin, w->aim - kAimStep);
        if (!charging_) {
            if (input & kLeft) { w->facing = -1; walk(*w, -1); }
            if (input & kRight) { w->facing = 1; walk(*w, 1); }
            if (turnTimer_ > 0) turnTimer_--;
            if (turnTimer_ <= 0) nextTurn();
        }
    }

    if (!aiTurn && w && w->alive && !proj_.active) {
        const bool fire = (input & kFire) != 0;
        const bool was = (prev & kFire) != 0;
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
      << ",\"heights\":[";
    for (int x = 0; x < kW; x++) {
        if (x) o << ",";
        o << heights_[x];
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
