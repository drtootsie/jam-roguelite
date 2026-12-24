#pragma once

#include "gameplay.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace jam::meta {

enum class CourtThemeId {
    ClassicHardwood = 0,
    BlacktopNight = 1,
    NeonCyberdome = 2,
    MonstarArena = 3
};

struct CourtThemeSpec {
    CourtThemeId id;
    const char* name;
    const char* subtitle;
    int unlockCost;
    bool unlockedByDefault;
    uint8_t surroundR, surroundG, surroundB;
    uint8_t plankEvenR, plankEvenG, plankEvenB;
    uint8_t plankOddR, plankOddG, plankOddB;
    uint8_t plankLineR, plankLineG, plankLineB;
    uint8_t keyR, keyG, keyB;
    uint8_t lineR, lineG, lineB;
};

inline constexpr std::array<CourtThemeSpec, 4> kCourtThemes{{
    {
        CourtThemeId::ClassicHardwood,
        "CLASSIC HARDWOOD",
        "WARM MAPLE / ROYAL KEY",
        0, true,
        16, 24, 40,
        198, 148, 90,
        184, 134, 78,
        164, 116, 64,
        30, 58, 138,
        248, 250, 252
    },
    {
        CourtThemeId::BlacktopNight,
        "BLACKTOP NIGHT",
        "STREET ASPHALT / NEON ORANGE",
        100, false,
        9, 13, 22,
        46, 52, 64,
        38, 44, 56,
        28, 32, 42,
        154, 52, 18,
        251, 146, 60
    },
    {
        CourtThemeId::NeonCyberdome,
        "NEON CYBERDOME",
        "MIDNIGHT SLATE / CYAN GLOW",
        200, false,
        6, 18, 36,
        19, 36, 62,
        15, 29, 52,
        12, 74, 110,
        14, 116, 144,
        34, 211, 238
    },
    {
        CourtThemeId::MonstarArena,
        "MONSTAR ARENA",
        "OBSIDIAN FLOOR / GOLD TRIM",
        350, false,
        18, 8, 28,
        42, 22, 64,
        33, 17, 52,
        88, 28, 135,
        126, 34, 206,
        250, 204, 21
    }
}};

enum class AchievementId {
    FirstBucket = 0,
    ShatterKing = 1,
    BullyBall = 2,
    HeIsOnFire = 3,
    RelicCollector = 4,
    MonstarSlayer = 5
};

struct AchievementSpec {
    AchievementId id;
    const char* key;
    const char* title;
    const char* desc;
    int rewardBucks;
};

inline constexpr std::array<AchievementSpec, 6> kAchievements{{
    {AchievementId::FirstBucket, "first_bucket", "FIRST BUCKET", "SCORE YOUR FIRST BASKET", 25},
    {AchievementId::ShatterKing, "shatter_king", "SHATTER KING", "SHATTER A GLASS BACKBOARD", 40},
    {AchievementId::BullyBall, "bully_ball", "BULLY BALL", "LAND 5 SHOVES", 40},
    {AchievementId::HeIsOnFire, "he_is_on_fire", "HE IS ON FIRE!", "IGNITE A 3-BUCKET STREAK", 50},
    {AchievementId::RelicCollector, "relic_collector", "RELIC COLLECTOR", "DRAFT YOUR FIRST RELIC", 50},
    {AchievementId::MonstarSlayer, "monstar_slayer", "MONSTAR SLAYER", "WIN THE 4-ROUND TOURNAMENT", 150}
}};

struct ToastNotification {
    std::string title;
    std::string subtitle;
    uint8_t r = 250;
    uint8_t g = 204;
    uint8_t b = 21;
    float timer = 3.2f;
};

struct ToastQueue {
    std::vector<ToastNotification> queue{};

    void push(const std::string& title, const std::string& subtitle,
              uint8_t r = 250, uint8_t g = 204, uint8_t b = 21, float duration = 3.2f) {
        queue.push_back(ToastNotification{title, subtitle, r, g, b, duration});
    }

    void update(float dt) noexcept {
        if (dt <= 0.0f || queue.empty()) return;
        queue.front().timer -= dt;
        if (queue.front().timer <= 0.0f) {
            queue.erase(queue.begin());
        }
    }

    bool hasActive() const noexcept {
        return !queue.empty();
    }

    const ToastNotification* active() const noexcept {
        return queue.empty() ? nullptr : &queue.front();
    }
};

struct MetaProfile {
    int bucks = 0;
    int totalBuckets = 0;
    int totalDunks = 0;
    int totalThreePointers = 0;
    int totalFourPointers = 0;
    int totalGlassShatters = 0;
    int totalShoves = 0;
    int totalRelicsDrafted = 0;
    int totalChampionships = 0;

    std::array<bool, 6> unlockedCaptains{true, true, true, true, false, false};
    std::array<bool, 4> unlockedCourts{true, false, false, false};
    std::array<bool, 6> unlockedAchievements{false, false, false, false, false, false};
    int selectedCourtIndex = 0;

    bool isCaptainUnlocked(int idx) const noexcept {
        if (idx < 0 || idx >= static_cast<int>(unlockedCaptains.size())) return false;
        return unlockedCaptains[static_cast<size_t>(idx)];
    }

    bool isCourtUnlocked(int idx) const noexcept {
        if (idx < 0 || idx >= static_cast<int>(unlockedCourts.size())) return false;
        return unlockedCourts[static_cast<size_t>(idx)];
    }

    bool isAchievementUnlocked(AchievementId id) const noexcept {
        const int idx = static_cast<int>(id);
        if (idx < 0 || idx >= static_cast<int>(unlockedAchievements.size())) return false;
        return unlockedAchievements[static_cast<size_t>(idx)];
    }

    const CourtThemeSpec& activeCourtTheme() const noexcept {
        const int idx = std::clamp(selectedCourtIndex, 0, static_cast<int>(kCourtThemes.size()) - 1);
        if (!unlockedCourts[static_cast<size_t>(idx)]) {
            return kCourtThemes[0];
        }
        return kCourtThemes[static_cast<size_t>(idx)];
    }

    bool purchaseCaptain(int idx, int cost, const char* captainName, ToastQueue* toasts = nullptr) {
        if (idx < 0 || idx >= static_cast<int>(unlockedCaptains.size())) return false;
        if (unlockedCaptains[static_cast<size_t>(idx)]) return false;
        if (bucks < cost) return false;
        bucks -= cost;
        unlockedCaptains[static_cast<size_t>(idx)] = true;
        if (toasts) {
            toasts->push("CAPTAIN UNLOCKED!", captainName ? captainName : "NEW CAPTAIN", 56, 189, 248);
        }
        return true;
    }

    bool purchaseOrSelectCourt(int idx, ToastQueue* toasts = nullptr) {
        if (idx < 0 || idx >= static_cast<int>(kCourtThemes.size())) return false;
        const auto& spec = kCourtThemes[static_cast<size_t>(idx)];
        if (unlockedCourts[static_cast<size_t>(idx)]) {
            selectedCourtIndex = idx;
            if (toasts) {
                toasts->push("COURT EQUIPPED", spec.name, spec.lineR, spec.lineG, spec.lineB, 2.2f);
            }
            return true;
        }
        if (bucks < spec.unlockCost) return false;
        bucks -= spec.unlockCost;
        unlockedCourts[static_cast<size_t>(idx)] = true;
        selectedCourtIndex = idx;
        if (toasts) {
            toasts->push("COURT UNLOCKED!", spec.name, spec.lineR, spec.lineG, spec.lineB);
        }
        return true;
    }

    bool unlockAchievement(AchievementId id, ToastQueue* toasts = nullptr) {
        const int idx = static_cast<int>(id);
        if (idx < 0 || idx >= static_cast<int>(kAchievements.size())) return false;
        if (unlockedAchievements[static_cast<size_t>(idx)]) return false;

        unlockedAchievements[static_cast<size_t>(idx)] = true;
        const auto& spec = kAchievements[static_cast<size_t>(idx)];
        bucks += spec.rewardBucks;
        if (toasts) {
            std::string sub = std::string(spec.title) + "  +$" + std::to_string(spec.rewardBucks);
            toasts->push("ACHIEVEMENT UNLOCKED!", sub, 250, 204, 21);
        }
        return true;
    }

    bool recordMatchEvents(const jam::game::ActionEvents& ev, ToastQueue* toasts = nullptr) {
        bool changed = false;
        if (ev.scored && ev.scoringTeam == jam::game::Team::Home) {
            ++totalBuckets;
            bucks += ev.pointsScored * 5;
            if (ev.dunked) ++totalDunks;
            if (ev.pointsScored == 3) ++totalThreePointers;
            if (ev.pointsScored == 4) ++totalFourPointers;
            changed = true;
            if (totalBuckets >= 1) {
                unlockAchievement(AchievementId::FirstBucket, toasts);
            }
        }
        if (ev.backboardShattered) {
            ++totalGlassShatters;
            bucks += 15;
            changed = true;
            unlockAchievement(AchievementId::ShatterKing, toasts);
        }
        if (ev.shoved) {
            ++totalShoves;
            bucks += 4;
            changed = true;
            if (totalShoves >= 5) {
                unlockAchievement(AchievementId::BullyBall, toasts);
            }
        }
        if (ev.ignitedOnFire && ev.onFirePlayerId == 0) {
            bucks += 20;
            changed = true;
            unlockAchievement(AchievementId::HeIsOnFire, toasts);
        }
        return changed;
    }

    void recordRoundVictory(int roundNumber) noexcept {
        bucks += 30 + roundNumber * 15;
    }

    void recordRelicDrafted(ToastQueue* toasts = nullptr) {
        ++totalRelicsDrafted;
        unlockAchievement(AchievementId::RelicCollector, toasts);
    }

    void recordChampionship(ToastQueue* toasts = nullptr) {
        ++totalChampionships;
        bucks += 100;
        unlockAchievement(AchievementId::MonstarSlayer, toasts);
    }

    std::string serialize() const {
        std::ostringstream out;
        out << "version=1\n";
        out << "bucks=" << bucks << "\n";
        out << "totalBuckets=" << totalBuckets << "\n";
        out << "totalDunks=" << totalDunks << "\n";
        out << "totalThreePointers=" << totalThreePointers << "\n";
        out << "totalFourPointers=" << totalFourPointers << "\n";
        out << "totalGlassShatters=" << totalGlassShatters << "\n";
        out << "totalShoves=" << totalShoves << "\n";
        out << "totalRelicsDrafted=" << totalRelicsDrafted << "\n";
        out << "totalChampionships=" << totalChampionships << "\n";
        out << "selectedCourtIndex=" << selectedCourtIndex << "\n";
        out << "captains=";
        for (size_t i = 0; i < unlockedCaptains.size(); ++i) {
            out << (unlockedCaptains[i] ? '1' : '0');
        }
        out << "\ncourts=";
        for (size_t i = 0; i < unlockedCourts.size(); ++i) {
            out << (unlockedCourts[i] ? '1' : '0');
        }
        out << "\nachievements=";
        for (size_t i = 0; i < unlockedAchievements.size(); ++i) {
            out << (unlockedAchievements[i] ? '1' : '0');
        }
        out << "\n";
        return out.str();
    }

    static MetaProfile deserialize(const std::string& data) {
        MetaProfile p{};
        std::istringstream in(data);
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            const size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            const std::string key = line.substr(0, eq);
            const std::string val = line.substr(eq + 1);
            auto parseIntSafe = [&val](int fallback) -> int {
                try {
                    return std::stoi(val);
                } catch (...) {
                    return fallback;
                }
            };
            if (key == "bucks") p.bucks = std::max(0, parseIntSafe(0));
            else if (key == "totalBuckets") p.totalBuckets = std::max(0, parseIntSafe(0));
            else if (key == "totalDunks") p.totalDunks = std::max(0, parseIntSafe(0));
            else if (key == "totalThreePointers") p.totalThreePointers = std::max(0, parseIntSafe(0));
            else if (key == "totalFourPointers") p.totalFourPointers = std::max(0, parseIntSafe(0));
            else if (key == "totalGlassShatters") p.totalGlassShatters = std::max(0, parseIntSafe(0));
            else if (key == "totalShoves") p.totalShoves = std::max(0, parseIntSafe(0));
            else if (key == "totalRelicsDrafted") p.totalRelicsDrafted = std::max(0, parseIntSafe(0));
            else if (key == "totalChampionships") p.totalChampionships = std::max(0, parseIntSafe(0));
            else if (key == "selectedCourtIndex") {
                p.selectedCourtIndex = std::clamp(parseIntSafe(0), 0, static_cast<int>(kCourtThemes.size()) - 1);
            } else if (key == "captains") {
                for (size_t i = 0; i < p.unlockedCaptains.size() && i < val.size(); ++i) {
                    if (val[i] == '1') p.unlockedCaptains[i] = true;
                }
            } else if (key == "courts") {
                for (size_t i = 0; i < p.unlockedCourts.size() && i < val.size(); ++i) {
                    if (val[i] == '1') p.unlockedCourts[i] = true;
                }
            } else if (key == "achievements") {
                for (size_t i = 0; i < p.unlockedAchievements.size() && i < val.size(); ++i) {
                    if (val[i] == '1') p.unlockedAchievements[i] = true;
                }
            }
        }
        p.unlockedCaptains[0] = true;
        p.unlockedCaptains[1] = true;
        p.unlockedCaptains[2] = true;
        p.unlockedCaptains[3] = true;
        p.unlockedCourts[0] = true;
        if (!p.isCourtUnlocked(p.selectedCourtIndex)) {
            p.selectedCourtIndex = 0;
        }
        return p;
    }

    static bool isJsonPath(const std::string& path) noexcept {
        return path.size() >= 5 && path.compare(path.size() - 5, 5, ".json") == 0;
    }

    std::string serializeJson() const {
        std::ostringstream out;
        out << "{\n";
        out << "  \"version\": 1,\n";
        out << "  \"bucks\": " << bucks << ",\n";
        out << "  \"totalBuckets\": " << totalBuckets << ",\n";
        out << "  \"totalDunks\": " << totalDunks << ",\n";
        out << "  \"totalThreePointers\": " << totalThreePointers << ",\n";
        out << "  \"totalFourPointers\": " << totalFourPointers << ",\n";
        out << "  \"totalGlassShatters\": " << totalGlassShatters << ",\n";
        out << "  \"totalShoves\": " << totalShoves << ",\n";
        out << "  \"totalRelicsDrafted\": " << totalRelicsDrafted << ",\n";
        out << "  \"totalChampionships\": " << totalChampionships << ",\n";
        out << "  \"selectedCourtIndex\": " << selectedCourtIndex << ",\n";
        out << "  \"unlockedCaptains\": [";
        for (size_t i = 0; i < unlockedCaptains.size(); ++i) {
            if (i > 0) out << ", ";
            out << (unlockedCaptains[i] ? "true" : "false");
        }
        out << "],\n";
        out << "  \"unlockedCourts\": [";
        for (size_t i = 0; i < unlockedCourts.size(); ++i) {
            if (i > 0) out << ", ";
            out << (unlockedCourts[i] ? "true" : "false");
        }
        out << "],\n";
        out << "  \"achievements\": {\n";
        for (size_t i = 0; i < kAchievements.size(); ++i) {
            out << "    \"" << kAchievements[i].key << "\": "
                << (unlockedAchievements[i] ? "true" : "false");
            if (i + 1 < kAchievements.size()) out << ",";
            out << "\n";
        }
        out << "  }\n";
        out << "}\n";
        return out.str();
    }

    static MetaProfile deserializeJson(const std::string& data) {
        MetaProfile p{};

        auto skipWs = [&data](size_t pos) -> size_t {
            while (pos < data.size() &&
                   (data[pos] == ' ' || data[pos] == '\t' || data[pos] == '\n' || data[pos] == '\r')) {
                ++pos;
            }
            return pos;
        };

        auto findKeyColon = [&data, &skipWs](const std::string& key, size_t startPos = 0) -> size_t {
            const std::string needle = "\"" + key + "\"";
            size_t pos = startPos;
            while (pos < data.size()) {
                pos = data.find(needle, pos);
                if (pos == std::string::npos) return std::string::npos;
                size_t after = skipWs(pos + needle.size());
                if (after < data.size() && data[after] == ':') {
                    return skipWs(after + 1);
                }
                pos += needle.size();
            }
            return std::string::npos;
        };

        auto parseIntField = [&data, &findKeyColon](const std::string& key, int fallback) -> int {
            const size_t valPos = findKeyColon(key);
            if (valPos == std::string::npos) return fallback;
            size_t endPos = valPos;
            if (endPos < data.size() && data[endPos] == '-') ++endPos;
            while (endPos < data.size() && data[endPos] >= '0' && data[endPos] <= '9') ++endPos;
            if (endPos == valPos) return fallback;
            try {
                return std::stoi(data.substr(valPos, endPos - valPos));
            } catch (...) {
                return fallback;
            }
        };

        auto parseBoolField = [&data, &findKeyColon](const std::string& key, size_t startPos, bool fallback) -> bool {
            const size_t valPos = findKeyColon(key, startPos);
            if (valPos == std::string::npos) return fallback;
            if (data.compare(valPos, 4, "true") == 0) return true;
            if (data.compare(valPos, 5, "false") == 0) return false;
            return fallback;
        };

        auto parseBoolArray = [&data, &findKeyColon, &skipWs](const std::string& key, auto& arr) {
            size_t pos = findKeyColon(key);
            if (pos == std::string::npos || pos >= data.size() || data[pos] != '[') return;
            ++pos;
            size_t idx = 0;
            while (pos < data.size() && idx < arr.size()) {
                pos = skipWs(pos);
                if (pos >= data.size() || data[pos] == ']') break;
                if (data.compare(pos, 4, "true") == 0) {
                    arr[idx++] = true;
                    pos += 4;
                } else if (data.compare(pos, 5, "false") == 0) {
                    arr[idx++] = false;
                    pos += 5;
                } else if (data[pos] == ',') {
                    ++pos;
                } else {
                    ++pos;
                }
            }
        };

        p.bucks = std::max(0, parseIntField("bucks", 0));
        p.totalBuckets = std::max(0, parseIntField("totalBuckets", 0));
        p.totalDunks = std::max(0, parseIntField("totalDunks", 0));
        p.totalThreePointers = std::max(0, parseIntField("totalThreePointers", 0));
        p.totalFourPointers = std::max(0, parseIntField("totalFourPointers", 0));
        p.totalGlassShatters = std::max(0, parseIntField("totalGlassShatters", 0));
        p.totalShoves = std::max(0, parseIntField("totalShoves", 0));
        p.totalRelicsDrafted = std::max(0, parseIntField("totalRelicsDrafted", 0));
        p.totalChampionships = std::max(0, parseIntField("totalChampionships", 0));
        p.selectedCourtIndex = std::clamp(parseIntField("selectedCourtIndex", 0), 0, static_cast<int>(kCourtThemes.size()) - 1);

        parseBoolArray("unlockedCaptains", p.unlockedCaptains);
        parseBoolArray("unlockedCourts", p.unlockedCourts);

        const size_t achPos = findKeyColon("achievements");
        if (achPos != std::string::npos) {
            for (size_t i = 0; i < kAchievements.size(); ++i) {
                p.unlockedAchievements[i] = parseBoolField(kAchievements[i].key, achPos, false);
            }
        }

        p.unlockedCaptains[0] = true;
        p.unlockedCaptains[1] = true;
        p.unlockedCaptains[2] = true;
        p.unlockedCaptains[3] = true;
        p.unlockedCourts[0] = true;
        if (!p.isCourtUnlocked(p.selectedCourtIndex)) {
            p.selectedCourtIndex = 0;
        }
        return p;
    }

    bool saveToFile(const std::string& path) const {
        if (path.empty()) return false;
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out.is_open()) return false;
        const std::string data = isJsonPath(path) ? serializeJson() : serialize();
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
        return out.good();
    }

    static MetaProfile loadFromFile(const std::string& path) {
        if (path.empty()) return MetaProfile{};
        std::ifstream in(path, std::ios::binary);
        if (!in.is_open()) return MetaProfile{};
        std::ostringstream ss;
        ss << in.rdbuf();
        const std::string content = ss.str();
        for (char c : content) {
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') continue;
            if (c == '{') return deserializeJson(content);
            break;
        }
        return deserialize(content);
    }
};

} // namespace jam::meta
