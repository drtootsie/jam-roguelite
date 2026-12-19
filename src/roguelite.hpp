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
    FloorGeneral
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
};

inline constexpr std::array<CaptainSpec, 4> kCaptains{{
    {
        CaptainArchetype::Skywalker,
        "SKYWALKER",
        "DUNKER",
        "+48 DUNK RANGE  +6% SPD",
        1.06f, 48.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 20.0f, 1.10f,
        56, 189, 248
    },
    {
        CaptainArchetype::Deadeye,
        "DEADEYE",
        "3PT",
        "+10% GREEN  -55% MISS",
        0.98f, 0.0f, 0.10f, 0.45f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.00f,
        250, 204, 21
    },
    {
        CaptainArchetype::Lockdown,
        "LOCKDOWN",
        "DEFENDER",
        "+18 STEAL/SHOVE/BLK",
        1.04f, 0.0f, 0.0f, 1.0f, 18.0f, 18.0f, 18.0f, 1.0f, 0.0f, 1.05f,
        34, 197, 94
    },
    {
        CaptainArchetype::FloorGeneral,
        "FLOOR GENERAL",
        "PLAYMAKER",
        "+12% SPD  +25% PASS  +90 OOP",
        1.12f, 0.0f, 0.02f, 0.90f, 6.0f, 0.0f, 0.0f, 1.25f, 90.0f, 1.35f,
        168, 85, 247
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

enum class RunPhase {
    Draft,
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

    const CaptainSpec& selectedCaptainSpec() const noexcept {
        return kCaptains[std::clamp(selectedCaptainIndex, 0, 3)];
    }

    const TournamentRoundSpec& currentRoundSpec() const noexcept {
        return kTournamentBracket[std::clamp(currentRound, 0, 3)];
    }

    void moveDraftSelection(int delta) noexcept {
        if (phase != RunPhase::Draft) return;
        selectedCaptainIndex = (selectedCaptainIndex + delta + 4) % 4;
    }

    void confirmDraft() noexcept {
        if (phase != RunPhase::Draft) return;
        captain = selectedCaptainSpec().archetype;
        currentRound = 0;
        roundWon = {false, false, false, false};
        homeScores = {0, 0, 0, 0};
        awayScores = {0, 0, 0, 0};
        matchClock = kTournamentBracket[0].matchDurationSec;
        overtime = false;
        phase = RunPhase::PreMatch;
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
        ++currentRound;
        matchClock = currentRoundSpec().matchDurationSec;
        overtime = false;
        phase = RunPhase::PreMatch;
    }

    void resetRun() noexcept {
        phase = RunPhase::Draft;
        selectedCaptainIndex = 0;
        captain = CaptainArchetype::Skywalker;
        currentRound = 0;
        roundWon = {false, false, false, false};
        homeScores = {0, 0, 0, 0};
        awayScores = {0, 0, 0, 0};
        matchClock = kTournamentBracket[0].matchDurationSec;
        overtime = false;
    }
};

} // namespace jam::roguelite
