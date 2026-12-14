#pragma once
// 2D Worms rules at 30 Hz. Terrain is a seeded heightmap plus circular craters.
// HostConfig::input maps view JSON to bits; -1 repeats the last input (gamekit Host).

#include <cstdint>
#include <string>
#include <vector>

namespace worms {

constexpr int kTickHz = 30;
constexpr int kW = 1280;  // tight classic Worms screen (islands/caves, drag-pan)
constexpr int kH = 640;
constexpr int kWaterY = kH - 16;
constexpr int kCraterR = 28;
constexpr int kSpawnGap = 72;
constexpr int kHp = 100;
constexpr int kTurnMin = 20 * kTickHz;
constexpr int kTurnMax = 30 * kTickHz;
constexpr float kPi = 3.14159265f;
constexpr float kAimMin = -kPi / 2.f;
constexpr float kAimMax = kPi / 2.f;
constexpr float kAimStep = 0.045f;
constexpr float kGravity = 0.20f;
constexpr float kWalk = 2.4f;
constexpr float kClimb = 16.f;
constexpr float kWindMin = -0.15f;
constexpr float kWindMax = 0.15f;
constexpr float kChargeMin = 0.1f;
constexpr float kChargeMax = 1.0f;
constexpr float kChargeStep = 0.03f;
constexpr int kGrenadeFuse = 3 * kTickHz;
constexpr int kHolyFuse = 5 * kTickHz;
constexpr int kNWeapons = 6;
constexpr int kBazooka = 0;
constexpr int kGrenade = 1;
constexpr int kShotgun = 2;
constexpr int kFirePunch = 3;
constexpr int kAirStrike = 4;
constexpr int kHolyGrenade = 5;
constexpr int kNMaps = 5;
constexpr int kNTeams = 2;  // 1P practice and 2P hot-seat / online only

// JSON {left,right,up,down,fire,weapon} -> bits. weapon true = cycle; 0–5 = set.
constexpr int kNone = 0;
constexpr int kLeft = 1 << 0;
constexpr int kRight = 1 << 1;
constexpr int kUp = 1 << 2;
constexpr int kDown = 1 << 3;
constexpr int kFire = 1 << 4;
constexpr int kWeaponCycle = 1 << 5;
constexpr int kWeapon0 = 1 << 6;
constexpr int kWeapon1 = 1 << 7;
constexpr int kWeapon2 = 1 << 8;
constexpr int kWeapon3 = 1 << 9;
constexpr int kWeapon4 = 1 << 10;
constexpr int kWeapon5 = 1 << 11;

struct Worm {
    int id = 0;
    int team = 0;
    float x = 0, y = 0, vx = 0, vy = 0;
    int hp = kHp;
    float aim = 0;
    int facing = 1;  // +1 right, -1 left
    bool alive = true;
    bool grounded = true;
};

struct Crater {
    float x = 0, y = 0, r = (float)kCraterR;
};

struct Ledge {
    float x = 0, y = 0, w = 48, h = 14;
};

struct Proj {
    bool active = false;
    float x = 0, y = 0, vx = 0, vy = 0;
    int weapon = 0;
    int fuse = 0;
};

struct Game {
    uint32_t seed = 1;
    int64_t tick_ = 0;
    int lastInput_ = kNone;
    int heights_[kW]{};
    std::vector<Crater> craters_;
    std::vector<Ledge> ledges_;
    int nLevels_ = 2;
    std::vector<Worm> worms_;
    Proj proj_;
    int activeTeam_ = 0;
    int activeWorm_ = 0;  // index in worms_
    int turnTimer_ = kTurnMin;
    int weapon_ = kBazooka;
    bool charging_ = false;
    float chargePower_ = kChargeMin;
    float wind_ = 0;
    bool settled_ = true;
    bool over_ = false;
    bool won_ = false;  // team 0 still standing (GameShell boolean)
    int winningTeam_ = -1;
    bool practice_ = false;
    int nTeams_ = 2;
    int mapId_ = 0;
    int pendingStrike_ = 0;
    float strikeX_ = 0;
    int strikeWait_ = 0;
    int strikeN_ = 0;
    int aiHold_ = 0;
    int lastScore_ = 0;
    std::string why_;
    int nextId_ = 1;

    void reset(uint32_t seed, bool practice, int mapId = 0, int nTeams = 2);
    void step(int input);
    int64_t tick() const { return tick_; }
    std::string pictureJson() const;  // extra fields (no wrapping { } ok — full object)

    bool solid(int x, int y) const;
    int surfaceY(int x) const;
    int standY(int x, int nearY) const;
    Worm* active();
    const Worm* active() const;
    void walk(Worm& w, int dir);
    void fireShot(Worm& w, float power);
    void explode(float x, float y, int weapon);
    void fireShotgun(Worm& w);
    void firePunch(Worm& w);
    void startAirStrike(Worm& w);
    void dropStrikeBomb();
    void stepProj();
    void physicsWorms();
    void nextTurn();
    void checkWin();
    bool wormsSettled() const;
    void aiStep();
    void rollTurnTimer(uint32_t mixv);
};

int defaultInput(const std::string& inputJson);
int parseTeam(const std::string& inputJson);
uint32_t parseSeed(const std::string& optionsJson, uint32_t fallback);
std::string parseJsonString(const std::string& j, const char* key);
std::string sanitizeRoom(const std::string& raw);
uint32_t seedFromRoom(const std::string& room);
int parseMap(const std::string& optionsJson);
int parseTeams(const std::string& optionsJson, int fallback);
const char* weaponName(int w);
const char* mapName(int m);
const char* teamName(int t);

}
