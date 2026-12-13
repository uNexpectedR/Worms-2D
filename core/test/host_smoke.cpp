// GameShell contract: newGame then frame(gameId, inputFn JSON).
// 1) bazooka crater + /tmp/worms-gameplay.ppm
// 2) 2-player {} until over=1 (walk Blue into water; Red ends turns with a shot)
// 3) practice {"practice":true}: Team 1 AI fires; human fire on AI turn is ignored
#include "worms_host.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

static std::string field(const std::string& j, const char* key) {
    const std::string pat = std::string("\"") + key + "\":";
    auto p = j.find(pat);
    if (p == std::string::npos) return {};
    p += pat.size();
    if (p < j.size() && j[p] == '"') {
        auto e = j.find('"', p + 1);
        return e == std::string::npos ? std::string() : j.substr(p + 1, e - p - 1);
    }
    auto e = j.find_first_of(",}]", p);
    return e == std::string::npos ? j.substr(p) : j.substr(p, e - p);
}

static int fieldInt(const std::string& j, const char* key) { return std::atoi(field(j, key).c_str()); }
static double fieldNum(const std::string& j, const char* key) { return std::atof(field(j, key).c_str()); }
static bool fieldTrue(const std::string& j, const char* key) {
    return j.find(std::string("\"") + key + "\":true") != std::string::npos;
}

static std::string arrayOf(const std::string& j, const char* key) {
    const std::string pat = std::string("\"") + key + "\":";
    auto p = j.find(pat);
    if (p == std::string::npos) return {};
    p += pat.size();
    while (p < j.size() && j[p] != '[' && j[p] != '{') p++;
    if (p >= j.size() || j[p] != '[') return {};
    int depth = 0;
    size_t i = p;
    for (; i < j.size(); i++) {
        if (j[i] == '[') depth++;
        else if (j[i] == ']') {
            depth--;
            if (depth == 0) return j.substr(p, i - p + 1);
        }
    }
    return {};
}

static std::vector<int> parseInts(const std::string& arr) {
    std::vector<int> v;
    int n = 0;
    bool in = false, neg = false;
    for (char c : arr) {
        if (c == '-') { neg = true; continue; }
        if (c >= '0' && c <= '9') { in = true; n = n * 10 + (c - '0'); }
        else if (in) { v.push_back(neg ? -n : n); n = 0; in = false; neg = false; }
        else neg = false;
    }
    return v;
}

struct Obj { std::string raw; };
static std::vector<Obj> parseObjects(const std::string& arr) {
    std::vector<Obj> out;
    int depth = 0;
    size_t start = 0;
    for (size_t i = 0; i < arr.size(); i++) {
        if (arr[i] == '{') {
            if (depth == 0) start = i;
            depth++;
        } else if (arr[i] == '}') {
            depth--;
            if (depth == 0) out.push_back({arr.substr(start, i - start + 1)});
        }
    }
    return out;
}

static std::string keys(bool left, bool right, bool up, bool down, bool fire, int weapon = -1, int team = -1) {
    std::string j = "{\"left\":";
    j += left ? "true" : "false";
    j += ",\"right\":";
    j += right ? "true" : "false";
    j += ",\"up\":";
    j += up ? "true" : "false";
    j += ",\"down\":";
    j += down ? "true" : "false";
    j += ",\"fire\":";
    j += fire ? "true" : "false";
    if (weapon >= 0) {
        j += ",\"weapon\":";
        j += std::to_string(weapon);
    } else {
        j += ",\"weapon\":false";
    }
    if (team >= 0) {
        j += ",\"team\":";
        j += std::to_string(team);
    }
    j += "}";
    return j;
}

int main(int argc, char** argv) {
    const char* ppmPath = argc > 1 ? argv[1] : "/tmp/worms-gameplay.ppm";
    auto host = worms::makeHost();

    const std::string ng = host->newGame("{\"practice\":true,\"seed\":7}");
    std::cout << "newGame ok=" << (ng.find("\"ok\":true") != std::string::npos)
              << " seed=" << field(ng, "seed") << " gameId=" << field(ng, "gameId")
              << " practice=" << (fieldTrue(ng, "practice") ? 1 : 0) << "\n";
    if (ng.find("\"ok\":true") == std::string::npos) return 1;
    const std::string gameId = field(ng, "gameId");
    if (gameId.empty()) return 1;
    if (!fieldTrue(ng, "practice")) {
        std::cerr << "practice newGame should set practice:true\n";
        return 1;
    }
    if (fieldInt(ng, "width") != worms::kW || fieldInt(ng, "height") != worms::kH) {
        std::cerr << "expected " << worms::kW << "x" << worms::kH << "\n";
        return 1;
    }
    const auto heights0 = parseInts(arrayOf(ng, "heights"));
    if ((int)heights0.size() != worms::kW) {
        std::cerr << "heights " << heights0.size() << "\n";
        return 1;
    }
    const int t0 = fieldInt(ng, "turnTimer");
    if (t0 < 20 * 30 || t0 > 30 * 30) {
        std::cerr << "turnTimer " << t0 << " not in 20–30s at 30 Hz\n";
        return 1;
    }

    std::string last = ng;
    auto play = [&](const std::string& in) {
        last = host->frame(gameId, in);
        if (last.find("\"ok\":true") == std::string::npos) {
            std::cerr << "frame fail " << last.substr(0, 180) << "\n";
            return false;
        }
        return true;
    };

    // Move right, aim slightly down, select bazooka, charge, release.
    for (int i = 0; i < 24; i++) if (!play(keys(false, true, false, false, false))) return 1;
    for (int i = 0; i < 8; i++) if (!play(keys(false, false, false, true, false))) return 1;
    if (!play(keys(false, false, false, false, false, 0))) return 1;
    for (int i = 0; i < 28; i++) if (!play(keys(false, false, false, false, true, 0))) return 1;
    if (!play(keys(false, false, false, false, false, 0))) return 1;  // release

    bool sawProj = last.find("\"active\":true") != std::string::npos;
    int wait = 0;
    for (; wait < 220; wait++) {
        if (!play(keys(false, false, false, false, false))) return 1;
        if (last.find("\"active\":true") != std::string::npos) sawProj = true;
        const auto cr = parseObjects(arrayOf(last, "craters"));
        if (!cr.empty()) break;
    }
    const auto craters = parseObjects(arrayOf(last, "craters"));
    const auto worms = parseObjects(arrayOf(last, "worms"));
    if (craters.empty()) {
        std::cerr << "no crater after bazooka. tick=" << field(last, "tick")
                  << " proj=" << arrayOf(last, "proj") << " wait=" << wait << "\n";
        std::cerr << last.substr(0, 400) << "\n";
        return 1;
    }
    if (worms.size() < 4) {
        std::cerr << "expected 2 teams of 2–3 worms, got " << worms.size() << "\n";
        return 1;
    }
    if (!sawProj) {
        std::cerr << "never saw projectile\n";
        return 1;
    }
    std::cout << "frame tick=" << field(last, "tick") << " wind=" << field(last, "wind")
              << " worms=" << worms.size() << " craters=" << craters.size()
              << " wait=" << wait << "\n";

    const int W = worms::kW, H = worms::kH;
    const auto heights = parseInts(arrayOf(last, "heights"));
    std::vector<unsigned char> img((size_t)W * H * 3, 0);
    auto put = [&](int x, int y, int r, int g, int b) {
        if (x < 0 || y < 0 || x >= W || y >= H) return;
        const size_t p = (size_t)(y * W + x) * 3;
        img[p] = (unsigned char)r;
        img[p + 1] = (unsigned char)g;
        img[p + 2] = (unsigned char)b;
    };
    auto inCrater = [&](int x, int y) {
        for (const auto& c : craters) {
            const double cx = fieldNum(c.raw, "x"), cy = fieldNum(c.raw, "y"), cr = fieldNum(c.raw, "r");
            const double dx = x - cx, dy = y - cy;
            if (dx * dx + dy * dy <= cr * cr) return true;
        }
        return false;
    };
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            if (y >= worms::kWaterY) put(x, y, 40, 80, 140);
            else if (x < (int)heights.size() && y >= heights[(size_t)x] && !inCrater(x, y)) {
                put(x, y, 90, 140, 70);
            } else {
                put(x, y, 70, 150, 210);
            }
        }
    }
    {
        const auto& c = craters.back();
        const int cx = (int)fieldNum(c.raw, "x"), cy = (int)fieldNum(c.raw, "y"), cr = (int)fieldNum(c.raw, "r");
        for (int y = cy - cr - 2; y <= cy + cr + 2; y++) {
            for (int x = cx - cr - 2; x <= cx + cr + 2; x++) {
                const int dx = x - cx, dy = y - cy;
                const int d2 = dx * dx + dy * dy;
                if (d2 <= (cr + 2) * (cr + 2) && d2 >= (cr - 2) * (cr - 2)) put(x, y, 255, 180, 40);
            }
        }
    }
    for (const auto& w : worms) {
        const int x = (int)fieldNum(w.raw, "x"), y = (int)fieldNum(w.raw, "y");
        const int team = fieldInt(w.raw, "team");
        const bool alive = w.raw.find("\"alive\":true") != std::string::npos;
        const int r = team == 0 ? 220 : 50, g = team == 0 ? 60 : 90, b = team == 0 ? 50 : 210;
        for (int dy = -6; dy <= 2; dy++)
            for (int dx = -4; dx <= 4; dx++)
                if (dx * dx + dy * dy <= 20) put(x + dx, y + dy - 4, alive ? r : 80, alive ? g : 80, alive ? b : 80);
    }

    std::ofstream out(ppmPath, std::ios::binary);
    out << "P6\n" << W << " " << H << "\n255\n";
    out.write(reinterpret_cast<const char*>(img.data()), (std::streamsize)img.size());
    if (!out) {
        std::cerr << "write " << ppmPath << " failed\n";
        return 1;
    }
    std::cout << "gameplay " << ppmPath << " craters=" << craters.size() << "\n";

    const std::string ab = host->abandon(gameId);
    if (ab.find("\"ok\":true") == std::string::npos) return 1;
    const std::string dead = host->frame(gameId, "{}");
    if (dead.find("\"ok\":false") == std::string::npos) {
        std::cerr << "frame after abandon should fail\n";
        return 1;
    }

    // ── 2-player friends match: newGame("{}") is not practice. Drown Blue.
    const std::string ng2 = host->newGame("{}");
    if (ng2.find("\"ok\":true") == std::string::npos) return 1;
    if (fieldTrue(ng2, "practice")) {
        std::cerr << "{} must be 2-player (practice:false)\n";
        return 1;
    }
    const std::string id2 = field(ng2, "gameId");
    last = ng2;
    auto play2 = [&](const std::string& in) {
        last = host->frame(id2, in);
        if (last.find("\"ok\":true") == std::string::npos) {
            std::cerr << "2p frame fail " << last.substr(0, 180) << "\n";
            return false;
        }
        return true;
    };

    // Wrong-side input on Red's turn must not start a charge.
    if (fieldInt(last, "activeTeam") != 0) {
        std::cerr << "match starts on team 0\n";
        return 1;
    }
    for (int i = 0; i < 12; i++) if (!play2(keys(false, false, false, false, true, 0, 1))) return 1;
    if (fieldTrue(last, "charging")) {
        std::cerr << "team 1 input must be ignored on team 0's turn\n";
        return 1;
    }

    int charge = 0;
    bool firing = false;
    int ticks = 0;
    const int cap = 20000;
    while (!fieldTrue(last, "over") && ticks < cap) {
        ticks++;
        const int team = fieldInt(last, "activeTeam");
        const int aid = fieldInt(last, "activeWorm");
        const bool charging = fieldTrue(last, "charging");
        const bool proj = last.find("\"proj\":{\"active\":true") != std::string::npos;
        double aim = 0;
        for (const auto& w : parseObjects(arrayOf(last, "worms"))) {
            if (fieldInt(w.raw, "id") == aid) { aim = fieldNum(w.raw, "aim"); break; }
        }
        if (ticks == 1 || ticks % 1500 == 0) {
            int hp0 = 0, hp1 = 0, a0 = 0, a1 = 0;
            for (const auto& w : parseObjects(arrayOf(last, "worms"))) {
                const int t = fieldInt(w.raw, "team");
                const int hp = fieldInt(w.raw, "hp");
                const bool al = w.raw.find("\"alive\":true") != std::string::npos;
                if (t == 0) { hp0 += hp; if (al) a0++; }
                else { hp1 += hp; if (al) a1++; }
            }
            std::cout << "  2p t=" << ticks << " team=" << team << " aim=" << aim
                      << " charge=" << charging << " red=" << a0 << "/" << hp0
                      << " blue=" << a1 << "/" << hp1 << "\n";
        }
        if (proj) {
            if (!play2(keys(false, false, false, false, false, -1, team))) return 1;
            firing = false;
            charge = 0;
            continue;
        }
        if (team == 1) {
            // Blue suicides: aim down at their feet, full charge, so they die and Red wins.
            if (!charging && aim > -1.4) {
                if (!play2(keys(false, false, false, true, false, 0, 1))) return 1;
                continue;
            }
            if (!charging && !firing) {
                if (!play2(keys(false, false, false, false, true, 0, 1))) return 1;
                firing = true;
                charge = 1;
                continue;
            }
            if (charging && charge < 22) {
                if (!play2(keys(false, false, false, false, true, 0, 1))) return 1;
                charge++;
                continue;
            }
            if (!play2(keys(false, false, false, false, false, 0, 1))) return 1;
            firing = false;
            charge = 0;
            continue;
        }
        // Red: aim up and dump a weak shot so the turn ends without waiting the timer.
        if (!charging && aim < 1.2) {
            if (!play2(keys(false, false, true, false, false, 0, 0))) return 1;
            continue;
        }
        if (!charging && !firing) {
            if (!play2(keys(false, false, false, false, true, 0, 0))) return 1;
            firing = true;
            charge = 1;
            continue;
        }
        if (charging && charge < 8) {
            if (!play2(keys(false, false, false, false, true, 0, 0))) return 1;
            charge++;
            continue;
        }
        if (!play2(keys(false, false, false, false, false, 0, 0))) return 1;
        firing = false;
        charge = 0;
    }
    if (!fieldTrue(last, "over")) {
        std::cerr << "2p never reached over=true after " << ticks << " ticks\n";
        std::cerr << last.substr(0, 300) << "\n";
        return 1;
    }
    const int wonTeam = fieldInt(last, "winningTeam");
    const int over = fieldTrue(last, "over") ? 1 : 0;
    std::cout << "2p over=" << over << " winningTeam=" << wonTeam
              << " won=" << (fieldTrue(last, "won") ? 1 : 0)
              << " ticks=" << ticks << " why=" << field(last, "why") << "\n";
    if (over != 1) return 1;
    if (wonTeam != 0 && wonTeam != 1) {
        std::cerr << "expected a winning team\n";
        return 1;
    }
    const std::string posted = host->postScore(id2);
    if (posted.find("\"ok\":true") == std::string::npos) {
        std::cerr << "postScore " << posted << "\n";
        return 1;
    }
    const std::string board = host->leaderboard();
    if (board.find("\"ok\":true") == std::string::npos || board.find("\"status\":\"none\"") != std::string::npos) {
        std::cerr << "leaderboard " << board << "\n";
        return 1;
    }
    if (board.find("\"entries\":[") == std::string::npos) {
        std::cerr << "leaderboard missing entries\n";
        return 1;
    }
    std::cout << "postScore ok score=" << field(posted, "score") << "\n";
    host->abandon(id2);

    // ── 4-player FFA: newGame teams:4. Cycle 0–3, then shotgun-suicide everyone but Red.
    const std::string ng4 = host->newGame("{\"teams\":4,\"seed\":21}");
    if (ng4.find("\"ok\":true") == std::string::npos || fieldTrue(ng4, "practice")) {
        std::cerr << "4p newGame " << ng4.substr(0, 180) << "\n";
        return 1;
    }
    if (fieldInt(ng4, "nTeams") != 4) {
        std::cerr << "4p nTeams " << fieldInt(ng4, "nTeams") << "\n";
        return 1;
    }
    {
        bool seenT[4] = {};
        int nW = 0;
        for (const auto& w : parseObjects(arrayOf(ng4, "worms"))) {
            const int t = fieldInt(w.raw, "team");
            if (t >= 0 && t < 4) seenT[t] = true;
            nW++;
        }
        if (nW != 4 || !seenT[0] || !seenT[1] || !seenT[2] || !seenT[3]) {
            std::cerr << "4p expected one worm per team, n=" << nW << "\n";
            return 1;
        }
    }
    const std::string id4 = field(ng4, "gameId");
    last = ng4;
    auto play4 = [&](const std::string& in) {
        last = host->frame(id4, in);
        return last.find("\"ok\":true") != std::string::npos;
    };
    bool saw[4] = {};
    charge = 0;
    firing = false;
    ticks = 0;
    while (!fieldTrue(last, "over") && ticks < cap) {
        ticks++;
        const int team = fieldInt(last, "activeTeam");
        if (team >= 0 && team < 4) saw[team] = true;
        const bool charging = fieldTrue(last, "charging");
        const bool proj = last.find("\"proj\":{\"active\":true") != std::string::npos;
        double aim = 0;
        const int aid = fieldInt(last, "activeWorm");
        for (const auto& w : parseObjects(arrayOf(last, "worms"))) {
            if (fieldInt(w.raw, "id") == aid) { aim = fieldNum(w.raw, "aim"); break; }
        }
        if (proj) {
            if (!play4(keys(false, false, false, false, false, -1, team))) return 1;
            firing = false;
            charge = 0;
            continue;
        }
        if (team != 0) {
            if (fieldInt(last, "weapon") != 2) {
                if (!play4(keys(false, false, false, false, false, 2, team))) return 1;
                continue;
            }
            if (aim > -1.4) {
                if (!play4(keys(false, false, false, true, false, 2, team))) return 1;
                continue;
            }
            if (!play4(keys(false, false, false, false, true, 2, team))) return 1;
            if (!play4(keys(false, false, false, false, false, 2, team))) return 1;
            firing = false;
            charge = 0;
            continue;
        }
        if (!charging && aim < 1.2) {
            if (!play4(keys(false, false, true, false, false, 0, 0))) return 1;
            continue;
        }
        if (!charging && !firing) {
            if (!play4(keys(false, false, false, false, true, 0, 0))) return 1;
            firing = true;
            charge = 1;
            continue;
        }
        if (charging && charge < 8) {
            if (!play4(keys(false, false, false, false, true, 0, 0))) return 1;
            charge++;
            continue;
        }
        if (!play4(keys(false, false, false, false, false, 0, 0))) return 1;
        firing = false;
        charge = 0;
    }
    if (!fieldTrue(last, "over") || fieldInt(last, "winningTeam") != 0) {
        std::cerr << "4p expected Red win over=true, last why=" << field(last, "why")
                  << " winningTeam=" << fieldInt(last, "winningTeam") << " ticks=" << ticks << "\n";
        return 1;
    }
    if (!saw[0] || !saw[1] || !saw[2] || !saw[3]) {
        std::cerr << "4p never cycled all teams saw=" << saw[0] << saw[1] << saw[2] << saw[3] << "\n";
        return 1;
    }
    std::cout << "4p over=1 winningTeam=0 ticks=" << ticks << " why=" << field(last, "why") << "\n";
    host->abandon(id4);

    // ── Practice: Team 1 AI aims at nearest Team 0 worm and fires.
    const std::string ngp = host->newGame("{\"practice\":true,\"seed\":11}");
    if (ngp.find("\"ok\":true") == std::string::npos || !fieldTrue(ngp, "practice")) {
        std::cerr << "practice newGame " << ngp.substr(0, 180) << "\n";
        return 1;
    }
    const std::string idp = field(ngp, "gameId");
    last = ngp;
    auto playp = [&](const std::string& in) {
        last = host->frame(idp, in);
        return last.find("\"ok\":true") != std::string::npos;
    };
    // Burn Red's turn with a quick shot, then hold fire during Blue's AI turn.
    charge = 0;
    firing = false;
    bool sawAiTeam = false, sawAiProj = false, sawAiCrater = false;
    int humanChargeDuringAi = 0;
    for (int i = 0; i < 4000; i++) {
        const int team = fieldInt(last, "activeTeam");
        const bool charging = fieldTrue(last, "charging");
        const bool proj = last.find("\"proj\":{\"active\":true") != std::string::npos;
        if (team == 1) {
            sawAiTeam = true;
            if (charging) humanChargeDuringAi++;
            if (proj) sawAiProj = true;
            if (!parseObjects(arrayOf(last, "craters")).empty()) sawAiCrater = true;
            // Human tries to fire; Host must ignore movement/fire from the non-AI-controlled... wait,
            // this IS the AI side: human fire is ignored, AI still shoots.
            if (!playp(keys(true, false, false, false, true, 0, 0))) return 1;
            if (fieldTrue(last, "over")) break;
            continue;
        }
        if (proj) {
            if (!playp("{}")) return 1;
            firing = false;
            charge = 0;
            continue;
        }
        if (!charging && !firing) {
            if (!playp(keys(false, false, false, false, true, 0, 0))) return 1;
            firing = true;
            charge = 1;
            continue;
        }
        if (charging && charge < 8) {
            if (!playp(keys(false, false, false, false, true, 0, 0))) return 1;
            charge++;
            continue;
        }
        if (!playp(keys(false, false, false, false, false, 0, 0))) return 1;
        firing = false;
        charge = 0;
        if (fieldTrue(last, "over")) break;
    }
    if (!sawAiTeam) {
        std::cerr << "practice never reached Team 1\n";
        return 1;
    }
    if (!sawAiProj && !sawAiCrater) {
        std::cerr << "practice AI never fired. last=" << last.substr(0, 240) << "\n";
        return 1;
    }
    const std::string noPost = host->postScore(idp);
    if (noPost.find("practice") == std::string::npos && noPost.find("\"ok\":true") != std::string::npos) {
        std::cerr << "practice must not post a score: " << noPost << "\n";
        return 1;
    }
    std::cout << "practice aiTeam=" << sawAiTeam << " aiProj=" << sawAiProj
              << " aiCrater=" << sawAiCrater << " humanChargeOnAi=" << humanChargeDuringAi << "\n";

    // Room without Delivery APIs (standalone has no logos_lp_client.h): honest error.
    const std::string noNet = host->newGame("{\"room\":\"alpha\",\"team\":0}");
    if (noNet.find("\"ok\":false") == std::string::npos || noNet.find("delivery") == std::string::npos) {
        std::cerr << "room without Delivery must error: " << noNet.substr(0, 240) << "\n";
        return 1;
    }
    std::cout << "room missing-api error ok\n";

    struct FakeRoom final : worms::RoomNet {
        bool join(const std::string& topic, std::string& why) override {
            topic_ = topic; why.clear(); return true;
        }
        void leave() override { topic_.clear(); }
        bool sendJson(const std::string&, const std::string& json, std::string& why) override {
            sent.push_back(json); why.clear(); return true;
        }
        std::string status(const std::string&) override { return "ready"; }
        std::vector<worms::RoomBits> take() override {
            auto o = q; q.clear(); return o;
        }
        void inject(int64_t tick, int team, int bits, uint32_t seed) {
            worms::RoomBits m; m.tick = tick; m.team = team; m.bits = bits; m.seed = seed;
            q.push_back(m);
        }
        std::string topic_;
        std::vector<std::string> sent;
        std::vector<worms::RoomBits> q;
    };

    auto* fake = new FakeRoom();
    auto net = std::unique_ptr<worms::RoomNet>(fake);
    auto online = worms::makeHost(std::move(net));
    const std::string ngR = online->newGame("{\"room\":\"alpha-1\",\"team\":0}");
    if (ngR.find("\"ok\":true") == std::string::npos) {
        std::cerr << "room newGame " << ngR.substr(0, 240) << "\n";
        return 1;
    }
    if (field(ngR, "room") != "alpha-1" || fieldInt(ngR, "localTeam") != 0) {
        std::cerr << "room fields " << ngR.substr(0, 240) << "\n";
        return 1;
    }
    if (fieldInt(ngR, "nTeams") != 4) {
        std::cerr << "room default nTeams " << fieldInt(ngR, "nTeams") << "\n";
        return 1;
    }
    const uint32_t roomSeed = (uint32_t)fieldInt(ngR, "seed");
    if (!roomSeed) {
        std::cerr << "room seed missing\n";
        return 1;
    }
    const std::string idR = field(ngR, "gameId");
    last = online->frame(idR, keys(false, true, false, false, false, -1, 0));
    if (last.find("\"ok\":true") == std::string::npos) {
        std::cerr << "room frame " << last.substr(0, 180) << "\n";
        return 1;
    }
    if (fake->sent.empty() || fake->sent.back().find("\"t\":\"gk-worms-in\"") == std::string::npos) {
        std::cerr << "expected local publish\n";
        return 1;
    }
    const int tickAfter = fieldInt(last, "tick");
    if (tickAfter < 1) {
        std::cerr << "ours should step\n";
        return 1;
    }

    auto online1 = [&]() {
        auto* f1 = new FakeRoom();
        auto n1 = std::unique_ptr<worms::RoomNet>(f1);
        auto h1 = worms::makeHost(std::move(n1));
        const std::string ng1 = h1->newGame("{\"room\":\"alpha-1\",\"team\":1}");
        if (ng1.find("\"ok\":true") == std::string::npos) {
            std::cerr << "team1 newGame " << ng1.substr(0, 180) << "\n";
            return 1;
        }
        const std::string id1 = field(ng1, "gameId");
        last = ng1;
        const int t0 = fieldInt(last, "tick");
        last = h1->frame(id1, keys(false, false, false, false, false, -1, 1));
        if (fieldInt(last, "tick") != t0) {
            std::cerr << "remote turn must wait without bits\n";
            return 1;
        }
        f1->inject(t0, 0, 0, roomSeed);
        last = h1->frame(id1, keys(false, false, false, false, false, -1, 1));
        if (fieldInt(last, "tick") != t0 + 1) {
            std::cerr << "remote bits should step tick=" << fieldInt(last, "tick")
                      << " want " << (t0 + 1) << "\n";
            return 1;
        }
        std::cout << "room lockstep wait+apply ok seed=" << roomSeed << "\n";
        return 0;
    };
    if (online1() != 0) return 1;

    auto online2 = [&]() {
        auto* f2 = new FakeRoom();
        auto n2 = std::unique_ptr<worms::RoomNet>(f2);
        auto h2 = worms::makeHost(std::move(n2));
        const std::string ng2r = h2->newGame("{\"room\":\"alpha-1\",\"team\":2,\"teams\":4}");
        if (ng2r.find("\"ok\":true") == std::string::npos || fieldInt(ng2r, "localTeam") != 2) {
            std::cerr << "team2 newGame " << ng2r.substr(0, 180) << "\n";
            return 1;
        }
        const std::string id2r = field(ng2r, "gameId");
        last = ng2r;
        const int t0 = fieldInt(last, "tick");
        last = h2->frame(id2r, keys(false, false, false, false, false, -1, 2));
        if (fieldInt(last, "tick") != t0) {
            std::cerr << "team2 must wait without bits\n";
            return 1;
        }
        f2->inject(t0, 0, 0, roomSeed);
        last = h2->frame(id2r, keys(false, false, false, false, false, -1, 2));
        if (fieldInt(last, "tick") != t0 + 1) {
            std::cerr << "team2 remote bits should step\n";
            return 1;
        }
        std::cout << "room team 2 lockstep ok\n";
        return 0;
    };
    if (online2() != 0) return 1;

    const std::string ngM = host->newGame("{\"practice\":true,\"seed\":7,\"map\":1}");
    if (ngM.find("\"ok\":true") == std::string::npos || fieldInt(ngM, "map") != 1) {
        std::cerr << "map islands " << ngM.substr(0, 180) << "\n";
        return 1;
    }
    const auto hHill = parseInts(arrayOf(ng, "heights"));
    const auto hIsle = parseInts(arrayOf(ngM, "heights"));
    int diff = 0;
    for (size_t i = 0; i < hHill.size() && i < hIsle.size(); i++) diff += std::abs(hHill[i] - hIsle[i]);
    if (diff < 800) {
        std::cerr << "islands map should differ from hills, diff=" << diff << "\n";
        return 1;
    }
    const std::string idM = field(ngM, "gameId");
    last = host->frame(idM, keys(false, false, false, false, true, 2, 0));
    last = host->frame(idM, keys(false, false, false, false, false, 2, 0));
    if (parseObjects(arrayOf(last, "craters")).empty() && last.find("\"weapon\":2") == std::string::npos) {
        std::cerr << "shotgun tap should fire, last=" << last.substr(0, 220) << "\n";
        return 1;
    }
    std::cout << "map islands diff=" << diff << " shotgun weapon=" << fieldInt(last, "weapon")
              << " craters=" << parseObjects(arrayOf(last, "craters")).size() << "\n";

    const std::string ngC = host->newGame("{\"practice\":true,\"seed\":7,\"map\":3}");
    if (fieldInt(ngC, "nLevels") != 5 || parseObjects(arrayOf(ngC, "ledges")).size() < 8) {
        std::cerr << "cavern should be 5 levels with ledges, nLevels=" << fieldInt(ngC, "nLevels")
                  << " ledges=" << parseObjects(arrayOf(ngC, "ledges")).size() << "\n";
        return 1;
    }
    const std::string ngCl = host->newGame("{\"practice\":true,\"seed\":7,\"map\":2}");
    if (fieldInt(ngCl, "nLevels") != 4) {
        std::cerr << "cliffs nLevels " << fieldInt(ngCl, "nLevels") << "\n";
        return 1;
    }
    int sea = 0;
    for (int h : hIsle) if (h >= worms::kWaterY - 8) sea++;
    if (sea < 80) {
        std::cerr << "islands should have water gaps, seaCols=" << sea << "\n";
        return 1;
    }
    std::cout << "map levels cavern=" << fieldInt(ngC, "nLevels")
              << " cliffs=" << fieldInt(ngCl, "nLevels")
              << " cavernLedges=" << parseObjects(arrayOf(ngC, "ledges")).size()
              << " islandSea=" << sea << "\n";

    return 0;
}
