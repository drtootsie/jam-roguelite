#pragma once

#include "gameplay.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

namespace jam::roguelite {

enum class CaptainArchetype {
    Skywalker,
    Deadeye,
    Lockdown,
    FloorGeneral,
    Shatterer,
    MonstarAce
};

struct CaptainSpec {
    CaptainArchetype archetype;
    const char* name;
    const char* role;
    const char* perkSummary;
    float speedMult;
    float dunkRangeBonus;
    float greenWindowBonus;
    float shotMissScale;
    float stealRangeBonus;
    float shoveRangeBonus;
    float blockReachBonus;
    float passSpeedMult;
    float alleyOopRangeBonus;
    float turboRegenMult;
    uint8_t jerseyR;
    uint8_t jerseyG;
    uint8_t jerseyB;
    int unlockCost;
    bool unlockedByDefault;
};

inline constexpr std::array<CaptainSpec, 6> kCaptains{{
    {
        CaptainArchetype::Skywalker,
        "SKYWALKER",
        "DUNKER",
        "+48 DUNK RANGE  +6% SPD",
        1.06f, 48.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 20.0f, 1.10f,
        56, 189, 248,
        0, true
    },
    {
        CaptainArchetype::Deadeye,
        "DEADEYE",
        "3PT",
        "+10% GREEN  -55% MISS",
        0.98f, 0.0f, 0.10f, 0.45f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.00f,
        250, 204, 21,
        0, true
    },
    {
        CaptainArchetype::Lockdown,
        "LOCKDOWN",
        "DEFENDER",
        "+18 STEAL/SHOVE/BLK",
        1.04f, 0.0f, 0.0f, 1.0f, 18.0f, 18.0f, 18.0f, 1.0f, 0.0f, 1.05f,
        34, 197, 94,
        0, true
    },
    {
        CaptainArchetype::FloorGeneral,
        "FLOOR GENERAL",
        "PLAYMAKER",
        "+12% SPD  +25% PASS  +90 OOP",
        1.12f, 0.0f, 0.02f, 0.90f, 6.0f, 0.0f, 0.0f, 1.25f, 90.0f, 1.35f,
        168, 85, 247,
        0, true
    },
    {
        CaptainArchetype::Shatterer,
        "SHATTERER",
        "ENFORCER",
        "+24 SHV/BLK  +24 DUNK",
        1.05f, 24.0f, 0.0f, 1.0f, 8.0f, 24.0f, 24.0f, 1.0f, 15.0f, 1.15f,
        239, 68, 68,
        150, false
    },
    {
        CaptainArchetype::MonstarAce,
        "MONSTAR ACE",
        "LEGEND",
        "+10% SPD  +8% GRN  +30 DUNK",
        1.10f, 30.0f, 0.08f, 0.65f, 10.0f, 10.0f, 12.0f, 1.15f, 40.0f, 1.25f,
        192, 38, 211,
        300, false
    }
}};

inline constexpr const CaptainSpec& getCaptainSpec(CaptainArchetype archetype) noexcept {
    for (const auto& spec : kCaptains) {
        if (spec.archetype == archetype) {
            return spec;
        }
    }
    return kCaptains[0];
}

inline void applyCaptainToPlayer(jam::game::PlayerState& p, CaptainArchetype archetype) noexcept {
    const CaptainSpec& spec = getCaptainSpec(archetype);
    p.speedMult = spec.speedMult;
    p.dunkRangeBonus = spec.dunkRangeBonus;
    p.greenWindowBonus = spec.greenWindowBonus;
    p.shotMissScale = spec.shotMissScale;
    p.stealRangeBonus = spec.stealRangeBonus;
    p.shoveRangeBonus = spec.shoveRangeBonus;
    p.blockReachBonus = spec.blockReachBonus;
    p.passSpeedMult = spec.passSpeedMult;
    p.alleyOopRangeBonus = spec.alleyOopRangeBonus;
    p.turboRegenMult = spec.turboRegenMult;
    p.jerseyR = spec.jerseyR;
    p.jerseyG = spec.jerseyG;
    p.jerseyB = spec.jerseyB;
}

struct TournamentRoundSpec {
    int roundNumber;
    const char* roundLabel;
    const char* opponentName;
    bool isBoss;
    int targetScoreToWin;
    float matchDurationSec;
    float oppSpeedMult;
    float oppDefenseBonus;
    float oppDunkBonus;
    float oppTurboRegenMult;
    uint8_t oppJerseyR;
    uint8_t oppJerseyG;
    uint8_t oppJerseyB;
};

inline constexpr std::array<TournamentRoundSpec, 4> kTournamentBracket{{
    {
        1,
        "ROUND 1: QUARTERFINALS",
        "BACKYARD BALLERS",
        false,
        11,
        60.0f,
        0.92f,
        0.0f,
        0.0f,
        0.95f,
        249, 115, 22
    },
    {
        2,
        "ROUND 2: SEMIFINALS",
        "STREETLIGHT KINGS",
        false,
        15,
        75.0f,
        1.00f,
        4.0f,
        10.0f,
        1.05f,
        234, 88, 12
    },
    {
        3,
        "ROUND 3: CONF. FINALS",
        "IRON CURTAIN",
        false,
        15,
        75.0f,
        1.07f,
        12.0f,
        16.0f,
        1.15f,
        220, 38, 38
    },
    {
        4,
        "ROUND 4: BOSS FINALS",
        "MONSTAR FIVE",
        true,
        21,
        90.0f,
        1.15f,
        16.0f,
        28.0f,
        1.30f,
        192, 38, 211
    }
}};

enum class RelicId {
    PermanentOnFire = 0,
    DoubleRimMagnet = 1,
    TurboShove = 2,
    FourPointLine = 3,
    GlassShatterStun = 4
};

struct RelicSpec {
    RelicId id;
    const char* name;
    const char* shortTag;
    const char* description;
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

inline constexpr std::array<RelicSpec, 5> kRelics{{
    {
        RelicId::PermanentOnFire,
        "PERMANENT ON FIRE",
        "FIRE",
        "START & STAY ON FIRE ALL MATCH",
        249, 115, 22
    },
    {
        RelicId::DoubleRimMagnet,
        "DOUBLE RIM MAGNET",
        "MAGNET",
        "2X RIM CATCH RADIUS ON SHOTS",
        56, 189, 248
    },
    {
        RelicId::TurboShove,
        "TURBO SHOVE",
        "SHOVE+",
        "SHOVES COST 0 TURBO & +50% FORCE",
        239, 68, 68
    },
    {
        RelicId::FourPointLine,
        "4-POINT LINE",
        "4PT",
        "DEEP SHOTS BEYOND 395PX SCORE 4",
        168, 85, 247
    },
    {
        RelicId::GlassShatterStun,
        "GLASS SHATTER STUN",
        "SHATTER",
        "SHATTERING GLASS STUNS FOES 2.5S",
        34, 211, 238
    }
}};

inline constexpr const RelicSpec& getRelicSpec(RelicId id) noexcept {
    const int idx = static_cast<int>(id);
    if (idx >= 0 && idx < static_cast<int>(kRelics.size())) {
        return kRelics[static_cast<size_t>(idx)];
    }
    return kRelics[0];
}

enum class RunPhase {
    Draft,
    LockerRoom,
    RelicDraft,
    PreMatch,
    Playing,
    RoundVictory,
    Championship,
    Eliminated
};

struct TournamentRun {
    RunPhase phase = RunPhase::Draft;
    int selectedCaptainIndex = 0;
    CaptainArchetype captain = CaptainArchetype::Skywalker;
    int currentRound = 0;
    std::array<bool, 4> roundWon{false, false, false, false};
    std::array<int, 4> homeScores{0, 0, 0, 0};
    std::array<int, 4> awayScores{0, 0, 0, 0};
    float matchClock = kTournamentBracket[0].matchDurationSec;
    bool overtime = false;

    std::array<bool, 6> unlockedCaptains{true, true, true, true, false, false};
    std::array<bool, 5> ownedRelics{false, false, false, false, false};
    std::array<RelicId, 3> relicChoices{
        RelicId::PermanentOnFire,
        RelicId::DoubleRimMagnet,
        RelicId::TurboShove
    };
    int selectedRelicIndex = 0;
    uint32_t relicSeed = 1337u;

    const CaptainSpec& selectedCaptainSpec() const noexcept {
        return kCaptains[std::clamp(selectedCaptainIndex, 0, static_cast<int>(kCaptains.size()) - 1)];
    }

    const TournamentRoundSpec& currentRoundSpec() const noexcept {
        return kTournamentBracket[std::clamp(currentRound, 0, 3)];
    }

    bool hasRelic(RelicId id) const noexcept {
        const int idx = static_cast<int>(id);
        if (idx < 0 || idx >= static_cast<int>(ownedRelics.size())) return false;
        return ownedRelics[static_cast<size_t>(idx)];
    }

    int ownedRelicCount() const noexcept {
        int count = 0;
        for (bool owned : ownedRelics) {
            if (owned) ++count;
        }
        return count;
    }

    void syncUnlockedCaptains(const std::array<bool, 6>& unlocked) noexcept {
        unlockedCaptains = unlocked;
        unlockedCaptains[0] = true;
        if (!unlockedCaptains[std::clamp(selectedCaptainIndex, 0, static_cast<int>(kCaptains.size()) - 1)]) {
            selectedCaptainIndex = 0;
        }
    }

    void moveDraftSelection(int delta) noexcept {
        if (phase != RunPhase::Draft || delta == 0) return;
        const int total = static_cast<int>(kCaptains.size());
        const int step = (delta > 0) ? 1 : -1;
        int idx = std::clamp(selectedCaptainIndex, 0, total - 1);
        for (int tries = 0; tries < total; ++tries) {
            idx = (idx + step + total) % total;
            if (unlockedCaptains[static_cast<size_t>(idx)]) {
                selectedCaptainIndex = idx;
                return;
            }
        }
    }

    void confirmDraft() noexcept {
        if (phase != RunPhase::Draft) return;
        if (!unlockedCaptains[std::clamp(selectedCaptainIndex, 0, static_cast<int>(kCaptains.size()) - 1)]) {
            return;
        }
        captain = selectedCaptainSpec().archetype;
        currentRound = 0;
        roundWon = {false, false, false, false};
        homeScores = {0, 0, 0, 0};
        awayScores = {0, 0, 0, 0};
        ownedRelics = {false, false, false, false, false};
        selectedRelicIndex = 0;
        matchClock = kTournamentBracket[0].matchDurationSec;
        overtime = false;
        phase = RunPhase::PreMatch;
    }

    void generateRelicChoices() noexcept {
        std::array<RelicId, 5> pool{};
        int poolCount = 0;
        for (int i = 0; i < static_cast<int>(kRelics.size()); ++i) {
            if (!ownedRelics[static_cast<size_t>(i)]) {
                pool[static_cast<size_t>(poolCount++)] = kRelics[static_cast<size_t>(i)].id;
            }
        }
        if (poolCount == 0) {
            relicChoices = {RelicId::PermanentOnFire, RelicId::DoubleRimMagnet, RelicId::TurboShove};
            selectedRelicIndex = 0;
            return;
        }

        // Deterministic Fisher-Yates shuffle using LCG on relicSeed
        uint32_t rng = relicSeed ^ (static_cast<uint32_t>(currentRound + 1) * 2654435761u);
        for (int i = poolCount - 1; i > 0; --i) {
            rng = rng * 1664525u + 1013904223u;
            const int j = static_cast<int>((rng >> 16) % static_cast<uint32_t>(i + 1));
            std::swap(pool[static_cast<size_t>(i)], pool[static_cast<size_t>(j)]);
        }

        for (int k = 0; k < 3; ++k) {
            relicChoices[static_cast<size_t>(k)] = pool[static_cast<size_t>(k % poolCount)];
        }
        selectedRelicIndex = 0;
    }

    void moveRelicSelection(int delta) noexcept {
        if (phase != RunPhase::RelicDraft) return;
        selectedRelicIndex = (selectedRelicIndex + delta + 3) % 3;
    }

    RelicId confirmRelicDraft() noexcept {
        const RelicId chosen = relicChoices[std::clamp(selectedRelicIndex, 0, 2)];
        if (phase != RunPhase::RelicDraft) {
            return chosen;
        }
        ownedRelics[static_cast<size_t>(chosen)] = true;
        if (currentRound < 3) {
            ++currentRound;
        }
        matchClock = currentRoundSpec().matchDurationSec;
        overtime = false;
        phase = RunPhase::PreMatch;
        return chosen;
    }

    void applyRelicsToMatch(jam::game::MatchState& match) const noexcept {
        const bool permFire = hasRelic(RelicId::PermanentOnFire);
        const bool doubleMagnet = hasRelic(RelicId::DoubleRimMagnet);
        const bool turboShove = hasRelic(RelicId::TurboShove);
        const bool fourPoint = hasRelic(RelicId::FourPointLine);
        const bool shatterStun = hasRelic(RelicId::GlassShatterStun);

        match.fourPointLineActive = fourPoint;
        for (int idx : {0, 1}) {
            auto& p = match.players[static_cast<size_t>(idx)];
            p.permanentOnFire = permFire;
            if (permFire) {
                p.onFire = true;
                p.turbo = jam::game::kDefaultMatchConfig.maxTurbo;
            }
            p.rimMagnetScale = doubleMagnet ? 2.0f : 1.0f;
            p.turboShoveRelic = turboShove;
            p.fourPointLineRelic = fourPoint;
            p.glassShatterStunRelic = shatterStun;
        }
    }

    void startCurrentMatch(jam::game::MatchState& match,
                           const jam::court::CourtSpec& court = jam::court::kDefaultCourt) noexcept {
        match = jam::game::createDefaultMatch(court);
        applyCaptainToPlayer(match.players[0], captain);

        // Home AI teammate gets a complementary tint
        const CaptainSpec& cap = selectedCaptainSpec();
        match.players[1].jerseyR = static_cast<uint8_t>(std::max(20, cap.jerseyR - 35));
        match.players[1].jerseyG = static_cast<uint8_t>(std::max(20, cap.jerseyG - 35));
        match.players[1].jerseyB = static_cast<uint8_t>(std::max(20, cap.jerseyB - 35));

        const TournamentRoundSpec& round = currentRoundSpec();
        for (int idx : {2, 3}) {
            auto& opp = match.players[idx];
            opp.speedMult = round.oppSpeedMult;
            opp.stealRangeBonus = round.oppDefenseBonus;
            opp.shoveRangeBonus = round.oppDefenseBonus;
            opp.blockReachBonus = round.oppDefenseBonus;
            opp.dunkRangeBonus = round.oppDunkBonus;
            opp.turboRegenMult = round.oppTurboRegenMult;
            opp.jerseyR = round.oppJerseyR;
            opp.jerseyG = round.oppJerseyG;
            opp.jerseyB = round.oppJerseyB;
        }

        applyRelicsToMatch(match);
        matchClock = round.matchDurationSec;
        overtime = false;
        phase = RunPhase::Playing;
    }

    jam::game::ActionEvents stepTournamentMatch(
        jam::game::MatchState& match,
        const std::array<jam::game::PlayerInput, 4>& inputs,
        float dt,
        const jam::court::CourtSpec& court = jam::court::kDefaultCourt,
        const jam::game::MatchConfig& cfg = jam::game::kDefaultMatchConfig) noexcept {
        if (phase != RunPhase::Playing) {
            return {};
        }

        const jam::game::ActionEvents events = jam::game::stepMatch(match, inputs, dt, court, cfg);
        const float simDt = match.buzzerBeaterActive ? (dt * match.timeScale) : dt;
        matchClock = std::max(0.0f, matchClock - simDt);

        const TournamentRoundSpec& round = currentRoundSpec();
        const bool clockExpired = (matchClock <= 0.0f) && !match.ball.inFlight;
        const bool homeHitTarget = match.homeScore >= round.targetScoreToWin;
        const bool awayHitTarget = match.awayScore >= round.targetScoreToWin;

        if (homeHitTarget || (clockExpired && match.homeScore > match.awayScore)) {
            roundWon[currentRound] = true;
            homeScores[currentRound] = match.homeScore;
            awayScores[currentRound] = match.awayScore;
            phase = (currentRound == 3) ? RunPhase::Championship : RunPhase::RoundVictory;
        } else if (awayHitTarget || (clockExpired && match.awayScore > match.homeScore)) {
            roundWon[currentRound] = false;
            homeScores[currentRound] = match.homeScore;
            awayScores[currentRound] = match.awayScore;
            phase = RunPhase::Eliminated;
        } else if (clockExpired && match.homeScore == match.awayScore) {
            overtime = true;
            matchClock = 15.0f;
        }

        return events;
    }

    void advanceToNextRound() noexcept {
        if (phase != RunPhase::RoundVictory || currentRound >= 3) {
            return;
        }
        relicSeed = relicSeed * 1664525u + 1013904223u;
        generateRelicChoices();
        phase = RunPhase::RelicDraft;
    }

    void openLockerRoom() noexcept {
        if (phase == RunPhase::Draft || phase == RunPhase::Championship || phase == RunPhase::Eliminated) {
            phase = RunPhase::LockerRoom;
        }
    }

    void closeLockerRoom() noexcept {
        if (phase == RunPhase::LockerRoom) {
            phase = RunPhase::Draft;
        }
    }

    void resetRun() noexcept {
        phase = RunPhase::Draft;
        selectedCaptainIndex = 0;
        captain = CaptainArchetype::Skywalker;
        currentRound = 0;
        roundWon = {false, false, false, false};
        homeScores = {0, 0, 0, 0};
        awayScores = {0, 0, 0, 0};
        ownedRelics = {false, false, false, false, false};
        selectedRelicIndex = 0;
        matchClock = kTournamentBracket[0].matchDurationSec;
        overtime = false;
    }
};

} // namespace jam::roguelite
