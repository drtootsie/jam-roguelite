#pragma once

#include "court_physics.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace jam::game {

enum class Team {
    Home,
    Away
};

enum class ShotTimingResult {
    None,
    Early,
    Green,
    Late
};

struct PlayerInput {
    float moveX = 0.0f;
    float moveY = 0.0f;
    bool turboHeld = false;
    bool passOrStealPressed = false;
    bool shoveOrBlockPressed = false;
    bool shootPressed = false;
    bool shootHeld = false;
    bool alleyOopPressed = false;
};

inline void applyStickDeadzone(float& ax, float& ay, float deadzone = 0.2f) noexcept {
    if (std::fabs(ax) <= deadzone) ax = 0.0f;
    if (std::fabs(ay) <= deadzone) ay = 0.0f;
}

inline void normalizeMove(float& dx, float& dy) noexcept {
    const float len = std::hypot(dx, dy);
    if (len > 1.0f) {
        dx /= len;
        dy /= len;
    }
}

struct PlayerState {
    int id = 0;
    Team team = Team::Home;
    bool isHuman = false;
    jam::court::Vec3 pos{0.0f, 0.0f, 0.0f};
    jam::court::Vec3 vel{0.0f, 0.0f, 0.0f};
    jam::court::Vec2 facing{1.0f, 0.0f};
    float radius = 16.0f;

    float turbo = 100.0f;
    bool turboActive = false;
    bool hasBall = false;
    float dribblePhase = 0.0f;

    float pickupCooldown = 0.0f;
    float stealCooldown = 0.0f;
    float shoveCooldown = 0.0f;
    float stunTimer = 0.0f;
    float stealAnimTimer = 0.0f;
    float shoveAnimTimer = 0.0f;

    // Shot timing meter
    bool shotCharging = false;
    float shotChargeTime = 0.0f;
    float lastShotMeter = 0.0f;
    ShotTimingResult lastShotTiming = ShotTimingResult::None;
    float shotFeedbackTimer = 0.0f;

    // Dunk / Alley-oop state
    bool dunkActive = false;
    bool isAlleyOopDunk = false;
    bool dunkWithTurbo = false;
    float dunkTimer = 0.0f;
    float dunkDuration = 0.42f;
    jam::court::Vec3 dunkStartPos{0.0f, 0.0f, 0.0f};
    jam::court::CourtSide dunkTargetHoop = jam::court::CourtSide::Right;

    // Wave 3: "He's On Fire!" 3-streak multiplier
    int consecutiveBuckets = 0;
    bool onFire = false;
    struct FlameTrailPoint {
        jam::court::Vec3 pos{0.0f, 0.0f, 0.0f};
        float age = 0.0f;
        float maxAge = 0.35f;
        bool active = false;
    };
    std::array<FlameTrailPoint, 10> flameTrail{};
    float flameTrailTimer = 0.0f;

    // Wave 4: Captain & Archetype stat modifiers (neutral defaults)
    float speedMult = 1.0f;
    float dunkRangeBonus = 0.0f;
    float greenWindowBonus = 0.0f;
    float shotMissScale = 1.0f;
    float stealRangeBonus = 0.0f;
    float shoveRangeBonus = 0.0f;
    float blockReachBonus = 0.0f;
    float passSpeedMult = 1.0f;
    float alleyOopRangeBonus = 0.0f;
    float turboRegenMult = 1.0f;
    uint8_t jerseyR = 37;
    uint8_t jerseyG = 99;
    uint8_t jerseyB = 235;

    // Wave 5: Relic modifiers
    bool permanentOnFire = false;
    float rimMagnetScale = 1.0f;
    bool turboShoveRelic = false;
    bool fourPointLineRelic = false;
    bool glassShatterStunRelic = false;
};

struct MatchConfig {
    float walkSpeed = 290.0f;
    float turboSpeed = 450.0f;
    float maxTurbo = 100.0f;
    float turboDrainPerSec = 32.0f;
    float turboRegenPerSec = 20.0f;
    float turboShoveCost = 18.0f;

    float passSpeed = 680.0f;
    float passCooldown = 0.30f;

    float stealRange = 48.0f;
    float stealCooldown = 0.45f;

    float shoveRange = 54.0f;
    float shoveCooldown = 0.65f;
    float shoveStunDuration = 0.85f;
    float shoveImpulse = 380.0f;

    float blockJumpZVel = 320.0f;
    float blockReach = 46.0f;
    float playerGravity = 840.0f;

    float pickupRadius = 28.0f;
    float passCatchRadius = 38.0f;
    float playerMargin = 18.0f;

    // Step 3: Shot timing, dunks, alley-oops & shatter
    float maxShotChargeTime = 0.75f;
    float greenWindowMin = 0.52f;
    float greenWindowMax = 0.78f;
    float shotMissMaxOffset = 22.0f;

    float dunkRange = 155.0f;
    float dunkDuration = 0.42f;
    float dunkTurboDuration = 0.34f;
    float dunkPeakHeight = 148.0f;

    float alleyOopSpeed = 540.0f;
    float alleyOopCatchRadius = 52.0f;
    float alleyOopMaxRange = 460.0f;
    float alleyOopJumpZVel = 340.0f;

    float shatterDuration = 2.50f;
    float rimShakeDuration = 0.50f;
    float celebrationDuration = 1.35f;

    // Wave 3: On Fire, 24s Shot Clock, Goaltending & Buzzer-Beater Slow-Mo
    int onFireStreakThreshold = 3;
    float contestRange = 76.0f;
    float contestMissPenalty = 18.0f;
    float onFireMissScale = 0.35f;

    float shotClockDuration = 24.0f;
    float buzzerBeaterSlowMoScale = 0.35f;
    float shotClockViolationFlashDuration = 1.25f;
};

inline constexpr MatchConfig kDefaultMatchConfig{};

struct ActionEvents {
    bool passed = false;
    bool stolen = false;
    bool shoved = false;
    bool blocked = false;
    bool shotLaunched = false;
    bool scored = false;
    bool dunked = false;
    bool alleyOopLobbed = false;
    bool alleyOopCompleted = false;
    bool backboardShattered = false;
    bool ignitedOnFire = false;
    int onFirePlayerId = -1;
    bool shotClockViolation = false;
    bool goaltendingBlocked = false;
    bool buzzerBeaterSlowMo = false;
    bool glassShatterStunned = false;
    ShotTimingResult shotTiming = ShotTimingResult::None;
    Team scoringTeam = Team::Home;
    int pointsScored = 0;
};

struct MatchState {
    std::array<PlayerState, 4> players{};
    jam::court::BallState ball{};
    int homeScore = 0;
    int awayScore = 0;
    float scoreFlashTimer = 0.0f;
    int passTargetPlayerId = -1;

    bool alleyOopActive = false;
    jam::court::CourtSide alleyOopTargetHoop = jam::court::CourtSide::Right;
    float rimShakeTimer = 0.0f;
    jam::court::CourtSide rimShakeSide = jam::court::CourtSide::Right;
    float celebrationTimer = 0.0f;
    bool lastScoreWasDunk = false;
    bool lastScoreWasAlleyOop = false;
    std::array<bool, 2> backboardShattered{false, false};
    std::array<float, 2> backboardShatterTimer{0.0f, 0.0f};

    // Wave 3: On Fire, Shot Clock & Buzzer-Beater Slow-Mo
    int lastShooterId = -1;
    float shotClock = 24.0f;
    Team possessionTeam = Team::Home;
    float shotClockViolationTimer = 0.0f;
    bool buzzerBeaterActive = false;
    float timeScale = 1.0f;
    std::array<PlayerState::FlameTrailPoint, 10> ballFlameTrail{};
    float ballFlameTrailTimer = 0.0f;

    // Wave 5: Relic match-level flags
    bool fourPointLineActive = false;
};

inline jam::court::CourtSide targetHoopForTeam(Team team) noexcept {
    return (team == Team::Home) ? jam::court::CourtSide::Right : jam::court::CourtSide::Left;
}

inline MatchState createDefaultMatch(const jam::court::CourtSpec& court = jam::court::kDefaultCourt) noexcept {
    MatchState state{};
    const float cy = court.center.y;

    // 0: Human Home P1 (ball handler)
    state.players[0] = PlayerState{0, Team::Home, true, {360.0f, cy, 0.0f}, {}, {1.0f, 0.0f}};
    state.players[0].hasBall = true;

    // 1: AI Home P2 (wing teammate)
    state.players[1] = PlayerState{1, Team::Home, false, {480.0f, cy - 140.0f, 0.0f}, {}, {1.0f, 0.0f}};

    // 2: AI Away P1 (on-ball defender)
    state.players[2] = PlayerState{2, Team::Away, false, {780.0f, cy, 0.0f}, {}, {-1.0f, 0.0f}};

    // 3: AI Away P2 (help defender)
    state.players[3] = PlayerState{3, Team::Away, false, {880.0f, cy + 120.0f, 0.0f}, {}, {-1.0f, 0.0f}};

    state.ball.pos = {state.players[0].pos.x + 16.0f, state.players[0].pos.y + 4.0f, 16.0f};
    return state;
}

inline int findBallHolderIndex(const MatchState& state) noexcept {
    for (int i = 0; i < static_cast<int>(state.players.size()); ++i) {
        if (state.players[i].hasBall) {
            return i;
        }
    }
    return -1;
}

inline int findTeammateIndex(const MatchState& state, int playerIdx) noexcept {
    const Team team = state.players[playerIdx].team;
    for (int i = 0; i < static_cast<int>(state.players.size()); ++i) {
        if (i != playerIdx && state.players[i].team == team) {
            return i;
        }
    }
    return -1;
}

inline int findPlayerIndexById(const MatchState& state, int playerId) noexcept {
    for (int i = 0; i < static_cast<int>(state.players.size()); ++i) {
        if (state.players[i].id == playerId) {
            return i;
        }
    }
    return -1;
}

inline void extinguishStreakById(MatchState& state, int playerId) noexcept {
    const int idx = findPlayerIndexById(state, playerId);
    if (idx >= 0) {
        state.players[idx].consecutiveBuckets = 0;
        if (!state.players[idx].permanentOnFire) {
            state.players[idx].onFire = false;
        }
    }
}

inline void recordScoreForPlayer(MatchState& state, int scorerIdx, ActionEvents& events,
                                 const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    if (scorerIdx < 0 || scorerIdx >= static_cast<int>(state.players.size())) {
        return;
    }
    PlayerState& scorer = state.players[scorerIdx];
    scorer.consecutiveBuckets += 1;
    if (scorer.consecutiveBuckets >= cfg.onFireStreakThreshold && !scorer.onFire) {
        scorer.onFire = true;
        scorer.turbo = cfg.maxTurbo;
        events.ignitedOnFire = true;
        events.onFirePlayerId = scorer.id;
    }
    for (auto& p : state.players) {
        if (p.team != scorer.team) {
            p.consecutiveBuckets = 0;
            if (!p.permanentOnFire) {
                p.onFire = false;
            }
        }
    }
}

template <size_t N>
inline void stepFlameTrail(std::array<PlayerState::FlameTrailPoint, N>& trail, float& spawnTimer,
                           bool emit, const jam::court::Vec3& emitPos,
                           float dt, float spawnInterval = 0.03f, float maxAge = 0.32f) noexcept {
    for (auto& pt : trail) {
        if (!pt.active) continue;
        pt.age += dt;
        if (pt.age >= pt.maxAge) {
            pt.active = false;
        }
    }
    if (!emit) {
        spawnTimer = 0.0f;
        return;
    }
    spawnTimer += dt;
    if (spawnTimer >= spawnInterval) {
        spawnTimer = 0.0f;
        for (size_t i = N - 1; i > 0; --i) {
            trail[i] = trail[i - 1];
        }
        trail[0] = PlayerState::FlameTrailPoint{emitPos, 0.0f, maxAge, true};
    }
}

inline void resetPossessionForTeam(MatchState& state, Team inboundTeam,
                                   const jam::court::CourtSpec& court = jam::court::kDefaultCourt,
                                   const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    const float cy = court.center.y;
    for (auto& p : state.players) {
        p.hasBall = false;
        p.vel = {0.0f, 0.0f, 0.0f};
        p.pos.z = 0.0f;
        p.stunTimer = 0.0f;
        p.pickupCooldown = 0.25f;
        p.shotCharging = false;
        p.shotChargeTime = 0.0f;
        p.dunkActive = false;
        p.isAlleyOopDunk = false;
        p.dunkWithTurbo = false;
        p.dunkTimer = 0.0f;
        p.flameTrail = {};
        p.flameTrailTimer = 0.0f;
    }

    state.players[0].pos = {380.0f, cy, 0.0f};
    state.players[0].facing = {1.0f, 0.0f};
    state.players[1].pos = {500.0f, cy - 135.0f, 0.0f};
    state.players[1].facing = {1.0f, 0.0f};
    state.players[2].pos = {900.0f, cy, 0.0f};
    state.players[2].facing = {-1.0f, 0.0f};
    state.players[3].pos = {780.0f, cy + 135.0f, 0.0f};
    state.players[3].facing = {-1.0f, 0.0f};

    const int inboundIdx = (inboundTeam == Team::Home) ? 0 : 2;
    state.players[inboundIdx].hasBall = true;
    state.players[inboundIdx].pickupCooldown = 0.0f;
    state.passTargetPlayerId = -1;
    state.lastShooterId = -1;
    state.alleyOopActive = false;
    state.possessionTeam = inboundTeam;
    state.shotClock = cfg.shotClockDuration;
    state.buzzerBeaterActive = false;
    state.timeScale = 1.0f;
    state.ball.inFlight = false;
    state.ball.scoredThisShot = false;
    state.ball.rimMagnetScale = 1.0f;
    state.ball.vel = {0.0f, 0.0f, 0.0f};
    state.ballFlameTrail = {};
    state.ballFlameTrailTimer = 0.0f;
    state.ball.pos = {state.players[inboundIdx].pos.x + state.players[inboundIdx].facing.x * 16.0f,
                      state.players[inboundIdx].pos.y + 4.0f, 16.0f};
    for (auto& p : state.players) {
        if (p.permanentOnFire) {
            p.onFire = true;
            p.turbo = cfg.maxTurbo;
        }
    }
}

inline void resetPossessionAfterScore(MatchState& state, Team scoringTeam,
                                      const jam::court::CourtSpec& court = jam::court::kDefaultCourt) noexcept {
    const Team inboundTeam = (scoringTeam == Team::Home) ? Team::Away : Team::Home;
    resetPossessionForTeam(state, inboundTeam, court, kDefaultMatchConfig);
}

inline void applyPlayerMovement(PlayerState& p, const PlayerInput& input, float dt,
                                const jam::court::CourtSpec& court = jam::court::kDefaultCourt,
                                const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    if (dt <= 0.0f) return;

    p.pickupCooldown = std::max(0.0f, p.pickupCooldown - dt);
    p.stealCooldown = std::max(0.0f, p.stealCooldown - dt);
    p.shoveCooldown = std::max(0.0f, p.shoveCooldown - dt);
    p.stealAnimTimer = std::max(0.0f, p.stealAnimTimer - dt);
    p.shoveAnimTimer = std::max(0.0f, p.shoveAnimTimer - dt);
    p.shotFeedbackTimer = std::max(0.0f, p.shotFeedbackTimer - dt);

    if (p.dunkActive) {
        return;
    }

    if (p.stunTimer > 0.0f) {
        p.stunTimer = std::max(0.0f, p.stunTimer - dt);
        p.turboActive = false;
        p.shotCharging = false;
        p.shotChargeTime = 0.0f;
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        const float damp = std::max(0.0f, 1.0f - 6.0f * dt);
        p.vel.x *= damp;
        p.vel.y *= damp;
    } else {
        float dx = input.moveX;
        float dy = input.moveY;
        normalizeMove(dx, dy);
        const float moveLen = std::hypot(dx, dy);

        if (moveLen > 0.1f) {
            p.facing = {dx / moveLen, dy / moveLen};
        }

        if (p.onFire) {
            p.turbo = cfg.maxTurbo;
            p.turboActive = (input.turboHeld && moveLen > 0.05f && !p.shotCharging);
        } else if (input.turboHeld && p.turbo > 1.0f && moveLen > 0.05f && !p.shotCharging) {
            p.turboActive = true;
            p.turbo = std::max(0.0f, p.turbo - cfg.turboDrainPerSec * dt);
        } else {
            p.turboActive = false;
            if (!input.turboHeld) {
                p.turbo = std::min(cfg.maxTurbo, p.turbo + cfg.turboRegenPerSec * p.turboRegenMult * dt);
            }
        }

        const float baseSpeed = p.shotCharging ? (cfg.walkSpeed * 0.20f)
                                               : (p.turboActive ? cfg.turboSpeed : cfg.walkSpeed);
        const float speed = baseSpeed * p.speedMult;
        p.vel.x = dx * speed;
        p.vel.y = dy * speed;
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
    }

    jam::court::clampToCourt(p.pos.x, p.pos.y, cfg.playerMargin, court);

    // Vertical jump / block arc
    if (p.pos.z > 0.0f || p.vel.z > 0.0f) {
        p.pos.z += p.vel.z * dt - 0.5f * cfg.playerGravity * dt * dt;
        p.vel.z -= cfg.playerGravity * dt;
        if (p.pos.z <= 0.0f) {
            p.pos.z = 0.0f;
            p.vel.z = 0.0f;
        }
    }

    const bool movingOrAirborne = (std::hypot(p.vel.x, p.vel.y) > 15.0f || p.pos.z > 2.0f);
    stepFlameTrail(p.flameTrail, p.flameTrailTimer, p.onFire && movingOrAirborne, p.pos, dt, 0.03f, 0.32f);
}

inline bool executePass(MatchState& state, int passerIdx,
                        const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    PlayerState& passer = state.players[passerIdx];
    if (!passer.hasBall || passer.stunTimer > 0.0f) {
        return false;
    }

    const int mateIdx = findTeammateIndex(state, passerIdx);
    if (mateIdx < 0) {
        return false;
    }

    const PlayerState& mate = state.players[mateIdx];
    const float leadX = mate.pos.x + mate.vel.x * 0.14f;
    const float leadY = mate.pos.y + mate.vel.y * 0.14f;
    const float dx = leadX - passer.pos.x;
    const float dy = leadY - passer.pos.y;
    const float dist = std::hypot(dx, dy);
    const float effectivePassSpeed = std::max(100.0f, cfg.passSpeed * passer.passSpeedMult);
    const float flightTime = std::clamp(dist / effectivePassSpeed, 0.10f, 0.65f);

    passer.hasBall = false;
    passer.shotCharging = false;
    passer.shotChargeTime = 0.0f;
    passer.pickupCooldown = cfg.passCooldown;
    state.passTargetPlayerId = mate.id;
    state.alleyOopActive = false;

    state.ball.pos = {passer.pos.x + passer.facing.x * 16.0f, passer.pos.y + 4.0f, 36.0f};
    state.ball.vel.x = (leadX - state.ball.pos.x) / flightTime;
    state.ball.vel.y = (leadY - state.ball.pos.y) / flightTime;
    state.ball.vel.z = 0.5f * jam::court::kDefaultPhysics.gravity * flightTime * 0.65f;
    state.ball.inFlight = false;
    state.ball.scoredThisShot = false;
    return true;
}

inline bool executeSteal(MatchState& state, int stealerIdx,
                         const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    PlayerState& stealer = state.players[stealerIdx];
    if (stealer.hasBall || stealer.stealCooldown > 0.0f || stealer.stunTimer > 0.0f) {
        return false;
    }

    stealer.stealCooldown = cfg.stealCooldown;
    stealer.stealAnimTimer = 0.22f;

    const int holderIdx = findBallHolderIndex(state);
    if (holderIdx >= 0 && state.players[holderIdx].team != stealer.team) {
        PlayerState& holder = state.players[holderIdx];
        const float dist = std::hypot(holder.pos.x - stealer.pos.x, holder.pos.y - stealer.pos.y);
        if (dist <= cfg.stealRange + stealer.stealRangeBonus) {
            holder.hasBall = false;
            holder.pickupCooldown = 0.50f;
            holder.stunTimer = 0.22f;
            stealer.hasBall = true;
            stealer.pickupCooldown = 0.0f;
            state.passTargetPlayerId = -1;
            state.lastShooterId = -1;
            state.ball.inFlight = false;
            if (state.possessionTeam != stealer.team) {
                state.possessionTeam = stealer.team;
                state.shotClock = cfg.shotClockDuration;
            }
            return true;
        }
    }
    return false;
}

inline void executeShoveOrBlock(MatchState& state, int actorIdx, bool turboHeld, ActionEvents& events,
                                const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    PlayerState& actor = state.players[actorIdx];
    if (actor.shoveCooldown > 0.0f || actor.stunTimer > 0.0f) {
        return;
    }

    actor.shoveCooldown = cfg.shoveCooldown;
    actor.shoveAnimTimer = 0.24f;

    // Block attempt if a shot is in flight nearby (Goaltending Chaos: mid-air blocks are legal)
    if (state.ball.inFlight) {
        if (actor.pos.z <= 1.0f) {
            actor.vel.z = cfg.blockJumpZVel;
        }
        const float ballDist = std::hypot(state.ball.pos.x - actor.pos.x, state.ball.pos.y - actor.pos.y);
        if (ballDist <= cfg.blockReach + actor.blockReachBonus && state.ball.pos.z <= actor.pos.z + 135.0f) {
            const bool wasDescending = (state.ball.vel.z < 0.0f);
            state.ball.vel.x = -state.ball.vel.x * 0.55f + actor.facing.x * 140.0f;
            state.ball.vel.y = -state.ball.vel.y * 0.55f + actor.facing.y * 140.0f;
            state.ball.vel.z = 110.0f;
            state.ball.inFlight = false;
            events.blocked = true;
            if (wasDescending) {
                events.goaltendingBlocked = true;
            }
            if (state.lastShooterId >= 0) {
                extinguishStreakById(state, state.lastShooterId);
                state.lastShooterId = -1;
            }
            if (state.buzzerBeaterActive) {
                state.buzzerBeaterActive = false;
                state.timeScale = 1.0f;
            }
            return;
        }
    }

    // Shove nearest opponent in range
    int targetIdx = -1;
    float bestDist = cfg.shoveRange + actor.shoveRangeBonus;
    for (int i = 0; i < static_cast<int>(state.players.size()); ++i) {
        if (state.players[i].team == actor.team) continue;
        const float dist = std::hypot(state.players[i].pos.x - actor.pos.x,
                                      state.players[i].pos.y - actor.pos.y);
        if (dist <= bestDist) {
            bestDist = dist;
            targetIdx = i;
        }
    }

    if (targetIdx < 0) {
        return;
    }

    PlayerState& target = state.players[targetIdx];
    float dx = target.pos.x - actor.pos.x;
    float dy = target.pos.y - actor.pos.y;
    const float dist = std::hypot(dx, dy);
    if (dist > 1e-4f) {
        dx /= dist;
        dy /= dist;
    } else {
        dx = actor.facing.x;
        dy = actor.facing.y;
    }

    float impulse = cfg.shoveImpulse;
    if (actor.turboShoveRelic) {
        impulse *= 1.50f;
    }
    if (turboHeld && (actor.onFire || actor.turboShoveRelic || actor.turbo >= cfg.turboShoveCost)) {
        if (!actor.onFire && !actor.turboShoveRelic) {
            actor.turbo -= cfg.turboShoveCost;
        }
        impulse *= 1.35f;
    }

    target.vel.x = dx * impulse;
    target.vel.y = dy * impulse;
    target.stunTimer = cfg.shoveStunDuration * (actor.turboShoveRelic ? 1.30f : 1.0f);
    target.pickupCooldown = 0.65f;

    if (target.hasBall) {
        target.hasBall = false;
        target.shotCharging = false;
        target.shotChargeTime = 0.0f;
        target.dunkActive = false;
        target.isAlleyOopDunk = false;
        state.passTargetPlayerId = -1;
        state.alleyOopActive = false;
        state.ball.inFlight = false;
        state.ball.pos = {target.pos.x + dx * 18.0f, target.pos.y + dy * 18.0f, 32.0f};
        state.ball.vel = {dx * 165.0f, dy * 165.0f, 185.0f};
    }

    events.shoved = true;
}

inline ShotTimingResult evaluateShotTiming(float meter, const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    if (meter < cfg.greenWindowMin) return ShotTimingResult::Early;
    if (meter > cfg.greenWindowMax) return ShotTimingResult::Late;
    return ShotTimingResult::Green;
}

inline ShotTimingResult evaluateShotTimingForPlayer(float meter, const PlayerState& p,
                                                   const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    const float halfBonus = p.greenWindowBonus * 0.5f;
    const float minW = std::max(0.05f, cfg.greenWindowMin - halfBonus);
    const float maxW = std::min(0.95f, cfg.greenWindowMax + halfBonus);
    if (meter < minW) return ShotTimingResult::Early;
    if (meter > maxW) return ShotTimingResult::Late;
    return ShotTimingResult::Green;
}

inline jam::court::Vec2 computeShotTargetOffset(float meter, jam::court::CourtSide targetHoop,
                                                const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    const ShotTimingResult timing = evaluateShotTiming(meter, cfg);
    if (timing == ShotTimingResult::Green) {
        return jam::court::Vec2{0.0f, 0.0f};
    }

    const float dir = (targetHoop == jam::court::CourtSide::Right) ? 1.0f : -1.0f;
    if (timing == ShotTimingResult::Early) {
        const float errFrac = std::clamp((cfg.greenWindowMin - meter) / std::max(0.01f, cfg.greenWindowMin), 0.0f, 1.0f);
        return jam::court::Vec2{-dir * cfg.shotMissMaxOffset * (0.45f + 0.55f * errFrac), 0.0f};
    }
    const float errFrac = std::clamp((meter - cfg.greenWindowMax) / std::max(0.01f, 1.0f - cfg.greenWindowMax), 0.0f, 1.0f);
    return jam::court::Vec2{dir * cfg.shotMissMaxOffset * (0.45f + 0.55f * errFrac), 0.0f};
}

inline bool canDunk(const PlayerState& p, const jam::court::CourtSpec& court = jam::court::kDefaultCourt,
                    const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    if (!p.hasBall || p.stunTimer > 0.0f || p.dunkActive) {
        return false;
    }
    const auto& hoop = court.hoop(targetHoopForTeam(p.team));
    const float dist = std::hypot(hoop.center.x - p.pos.x, hoop.center.y - p.pos.y);
    return dist <= cfg.dunkRange + p.dunkRangeBonus;
}

inline bool executeDunk(MatchState& state, int dunkerIdx, bool turboHeld, bool isAlleyOop,
                        const jam::court::CourtSpec& court = jam::court::kDefaultCourt,
                        const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    PlayerState& dunker = state.players[dunkerIdx];
    if (!dunker.hasBall || dunker.stunTimer > 0.0f || dunker.dunkActive) {
        return false;
    }

    const jam::court::CourtSide targetHoop = targetHoopForTeam(dunker.team);
    const auto& hoop = court.hoop(targetHoop);
    const float dist = std::hypot(hoop.center.x - dunker.pos.x, hoop.center.y - dunker.pos.y);
    const float effectiveRange = cfg.dunkRange + dunker.dunkRangeBonus;
    const float maxRange = isAlleyOop ? (effectiveRange * 1.45f) : effectiveRange;
    if (dist > maxRange) {
        return false;
    }

    dunker.dunkActive = true;
    dunker.isAlleyOopDunk = isAlleyOop;
    dunker.dunkWithTurbo = turboHeld || dunker.turboActive || isAlleyOop;
    dunker.dunkTimer = 0.0f;
    dunker.dunkDuration = dunker.dunkWithTurbo ? cfg.dunkTurboDuration : cfg.dunkDuration;
    dunker.dunkStartPos = dunker.pos;
    dunker.dunkTargetHoop = targetHoop;
    dunker.shotCharging = false;
    dunker.shotChargeTime = 0.0f;

    const float dx = hoop.center.x - dunker.pos.x;
    const float dy = hoop.center.y - dunker.pos.y;
    const float len = std::hypot(dx, dy);
    if (len > 1e-4f) {
        dunker.facing = {dx / len, dy / len};
    }

    state.passTargetPlayerId = -1;
    state.alleyOopActive = false;
    state.ball.inFlight = false;
    state.ball.scoredThisShot = false;
    return true;
}

inline bool isShotContested(const MatchState& state, int shooterIdx,
                            const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    const PlayerState& shooter = state.players[shooterIdx];
    for (int i = 0; i < static_cast<int>(state.players.size()); ++i) {
        if (state.players[i].team == shooter.team) continue;
        if (state.players[i].stunTimer > 0.0f) continue;
        const float dist = std::hypot(state.players[i].pos.x - shooter.pos.x,
                                      state.players[i].pos.y - shooter.pos.y);
        if (dist <= cfg.contestRange) {
            return true;
        }
    }
    return false;
}

inline bool executeTimedShot(MatchState& state, int shooterIdx, ShotTimingResult timing, float meter,
                             const jam::court::CourtSpec& court = jam::court::kDefaultCourt,
                             const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    PlayerState& shooter = state.players[shooterIdx];
    if (!shooter.hasBall || shooter.stunTimer > 0.0f || shooter.dunkActive) {
        return false;
    }

    shooter.hasBall = false;
    shooter.shotCharging = false;
    shooter.shotChargeTime = 0.0f;
    shooter.lastShotMeter = meter;
    shooter.lastShotTiming = timing;
    shooter.shotFeedbackTimer = 0.90f;
    shooter.pickupCooldown = 0.35f;
    if (shooter.pos.z <= 1.0f) {
        shooter.vel.z = 240.0f;
    }

    const jam::court::CourtSide targetHoop = targetHoopForTeam(shooter.team);
    jam::court::Vec2 offset = computeShotTargetOffset(meter, targetHoop, cfg);
    offset.x *= shooter.shotMissScale;
    const bool contested = isShotContested(state, shooterIdx, cfg);
    if (shooter.onFire) {
        offset.x *= cfg.onFireMissScale;
    } else if (contested) {
        const float dir = (targetHoop == jam::court::CourtSide::Right) ? 1.0f : -1.0f;
        offset.x += -dir * cfg.contestMissPenalty;
    }

    state.passTargetPlayerId = -1;
    state.lastShooterId = shooter.id;
    state.alleyOopActive = false;
    jam::court::CourtSpec shotCourt = court;
    if (state.fourPointLineActive || shooter.fourPointLineRelic) {
        shotCourt.fourPointLineEnabled = true;
    }
    const auto& hoop = shotCourt.hoop(targetHoop);
    const float shotDist = std::hypot(hoop.center.x - shooter.pos.x, hoop.center.y - shooter.pos.y);
    const float halfG = std::max(1.0f, jam::court::kDefaultPhysics.gravity * 0.5f);
    const float flightTime = std::clamp(std::sqrt((72.0f + 1.90f * shotDist) / halfG), 0.95f, 1.65f);
    jam::court::launchShot(state.ball,
                           jam::court::Vec3{shooter.pos.x, shooter.pos.y, 48.0f + shooter.pos.z},
                           targetHoop, flightTime, shotCourt, jam::court::kDefaultPhysics, offset);
    state.ball.rimMagnetScale = shooter.rimMagnetScale;
    return true;
}

inline bool executeShoot(MatchState& state, int shooterIdx,
                         const jam::court::CourtSpec& court = jam::court::kDefaultCourt) noexcept {
    return executeTimedShot(state, shooterIdx, ShotTimingResult::Green, 0.65f, court, kDefaultMatchConfig);
}

inline bool executeAlleyOopLob(MatchState& state, int passerIdx,
                               const jam::court::CourtSpec& court = jam::court::kDefaultCourt,
                               const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    PlayerState& passer = state.players[passerIdx];
    if (!passer.hasBall || passer.stunTimer > 0.0f || passer.dunkActive) {
        return false;
    }

    const int mateIdx = findTeammateIndex(state, passerIdx);
    if (mateIdx < 0) {
        return false;
    }

    PlayerState& mate = state.players[mateIdx];
    if (mate.stunTimer > 0.0f) {
        return false;
    }

    const jam::court::CourtSide targetHoop = targetHoopForTeam(passer.team);
    const auto& hoop = court.hoop(targetHoop);
    const float mateToHoopDist = std::hypot(hoop.center.x - mate.pos.x, hoop.center.y - mate.pos.y);
    if (mateToHoopDist > cfg.alleyOopMaxRange + passer.alleyOopRangeBonus) {
        return false;
    }

    const float lobX = mate.pos.x + (hoop.center.x - mate.pos.x) * 0.35f;
    const float lobY = mate.pos.y + (hoop.center.y - mate.pos.y) * 0.35f;
    const float lobZ = hoop.center.z - 12.0f;

    const float dx = lobX - passer.pos.x;
    const float dy = lobY - passer.pos.y;
    const float dist = std::hypot(dx, dy);
    const float flightTime = std::clamp(dist / cfg.alleyOopSpeed, 0.25f, 0.72f);

    passer.hasBall = false;
    passer.shotCharging = false;
    passer.shotChargeTime = 0.0f;
    passer.pickupCooldown = cfg.passCooldown;
    state.passTargetPlayerId = mate.id;
    state.alleyOopActive = true;
    state.alleyOopTargetHoop = targetHoop;

    state.ball.pos = {passer.pos.x + passer.facing.x * 16.0f, passer.pos.y + 4.0f, 44.0f};
    state.ball.vel.x = (lobX - state.ball.pos.x) / flightTime;
    state.ball.vel.y = (lobY - state.ball.pos.y) / flightTime;
    state.ball.vel.z = (lobZ - state.ball.pos.z + 0.5f * jam::court::kDefaultPhysics.gravity * flightTime * flightTime) / flightTime;
    state.ball.inFlight = false;
    state.ball.scoredThisShot = false;

    if (mate.pos.z <= 1.0f) {
        mate.vel.z = cfg.alleyOopJumpZVel;
    }
    return true;
}

inline PlayerInput computeAiInput(const MatchState& state, int aiIdx,
                                  const jam::court::CourtSpec& court = jam::court::kDefaultCourt) noexcept {
    PlayerInput in{};
    const PlayerState& self = state.players[aiIdx];
    if (self.stunTimer > 0.0f || self.dunkActive) return in;

    const int holderIdx = findBallHolderIndex(state);
    const jam::court::HoopSpec& offenseHoop = court.hoop(targetHoopForTeam(self.team));

    if (self.hasBall) {
        const float dx = offenseHoop.center.x - self.pos.x;
        const float dy = offenseHoop.center.y - self.pos.y;
        const float dist = std::hypot(dx, dy);
        if (dist > 220.0f) {
            in.moveX = dx / dist;
            in.moveY = dy / dist;
            in.turboHeld = (dist > 340.0f && self.turbo > 35.0f);
        } else {
            in.shootPressed = true;
        }
        return in;
    }

    if (holderIdx < 0) {
        // Chase alley-oop lob or loose ball
        const float dx = state.ball.pos.x - self.pos.x;
        const float dy = state.ball.pos.y - self.pos.y;
        const float dist = std::hypot(dx, dy);
        if (dist > 4.0f) {
            in.moveX = dx / dist;
            in.moveY = dy / dist;
        }
        return in;
    }

    const PlayerState& holder = state.players[holderIdx];
    if (holder.team == self.team) {
        // Teammate AI: cut toward offensive wing / dunker spot
        const float wingY = (self.id % 2 == 1) ? (court.center.y - 135.0f) : (court.center.y + 135.0f);
        const float targetX = (self.team == Team::Home) ? 980.0f : 300.0f;
        const float dx = targetX - self.pos.x;
        const float dy = wingY - self.pos.y;
        const float dist = std::hypot(dx, dy);
        if (dist > 14.0f) {
            in.moveX = dx / dist;
            in.moveY = dy / dist;
        }
    } else {
        // Defender AI: track ball-handler at a modest pace
        const float dx = holder.pos.x - self.pos.x;
        const float dy = holder.pos.y - self.pos.y;
        const float dist = std::hypot(dx, dy);
        if (dist > 44.0f) {
            in.moveX = (dx / dist) * 0.72f;
            in.moveY = (dy / dist) * 0.72f;
        }
    }
    return in;
}

inline ActionEvents stepMatch(MatchState& state, const std::array<PlayerInput, 4>& inputs, float dt,
                              const jam::court::CourtSpec& court = jam::court::kDefaultCourt,
                              const MatchConfig& cfg = kDefaultMatchConfig) noexcept {
    ActionEvents events{};
    if (dt <= 0.0f) return events;

    if (state.scoreFlashTimer > 0.0f) {
        state.scoreFlashTimer = std::max(0.0f, state.scoreFlashTimer - dt);
    }
    if (state.shotClockViolationTimer > 0.0f) {
        state.shotClockViolationTimer = std::max(0.0f, state.shotClockViolationTimer - dt);
    }
    if (state.rimShakeTimer > 0.0f) {
        state.rimShakeTimer = std::max(0.0f, state.rimShakeTimer - dt);
    }
    if (state.celebrationTimer > 0.0f) {
        state.celebrationTimer = std::max(0.0f, state.celebrationTimer - dt);
    }
    for (int side = 0; side < 2; ++side) {
        if (state.backboardShatterTimer[side] > 0.0f) {
            state.backboardShatterTimer[side] = std::max(0.0f, state.backboardShatterTimer[side] - dt);
            if (state.backboardShatterTimer[side] <= 0.0f) {
                state.backboardShattered[side] = false;
            }
        }
    }

    // 0. 24-second shot clock & buzzer-beater slow-mo check
    bool anyDunkActive = false;
    for (const auto& p : state.players) {
        if (p.dunkActive) {
            anyDunkActive = true;
            break;
        }
    }

    if (!anyDunkActive && !state.buzzerBeaterActive) {
        state.shotClock = std::max(0.0f, state.shotClock - dt);
        if (state.shotClock <= 0.0f) {
            if (state.ball.inFlight) {
                state.buzzerBeaterActive = true;
                state.timeScale = cfg.buzzerBeaterSlowMoScale;
                events.buzzerBeaterSlowMo = true;
            } else {
                events.shotClockViolation = true;
                state.shotClockViolationTimer = cfg.shotClockViolationFlashDuration;
                const Team newPossession = (state.possessionTeam == Team::Home) ? Team::Away : Team::Home;
                resetPossessionForTeam(state, newPossession, court, cfg);
                return events;
            }
        }
    }

    const float simDt = state.buzzerBeaterActive ? (dt * state.timeScale) : dt;

    // 1. Movement & turbo stamina
    for (int i = 0; i < static_cast<int>(state.players.size()); ++i) {
        applyPlayerMovement(state.players[i], inputs[i], simDt, court, cfg);
    }

    // 2. Player actions (Pass/Steal, Shove/Block, Alley-Oop, Shoot/Dunk)
    for (int i = 0; i < static_cast<int>(state.players.size()); ++i) {
        PlayerState& p = state.players[i];
        const PlayerInput& in = inputs[i];

        if (in.passOrStealPressed) {
            if (p.hasBall && !p.dunkActive) {
                if (executePass(state, i, cfg)) {
                    events.passed = true;
                }
            } else if (!p.hasBall) {
                if (executeSteal(state, i, cfg)) {
                    events.stolen = true;
                }
            }
        }

        if (in.shoveOrBlockPressed) {
            executeShoveOrBlock(state, i, in.turboHeld, events, cfg);
        }

        if (in.alleyOopPressed && p.hasBall && !p.dunkActive) {
            if (executeAlleyOopLob(state, i, court, cfg)) {
                events.alleyOopLobbed = true;
            }
        }

        if (p.hasBall && !p.dunkActive && p.stunTimer <= 0.0f) {
            if (in.shootPressed) {
                if (canDunk(p, court, cfg)) {
                    executeDunk(state, i, in.turboHeld, false, court, cfg);
                } else if (in.shootHeld) {
                    p.shotCharging = true;
                    p.shotChargeTime = 0.0f;
                } else {
                    if (executeTimedShot(state, i, ShotTimingResult::Green, 0.65f, court, cfg)) {
                        events.shotLaunched = true;
                        events.shotTiming = ShotTimingResult::Green;
                    }
                }
            } else if (p.shotCharging) {
                if (in.shootHeld) {
                    p.shotChargeTime += simDt;
                    if (p.shotChargeTime >= cfg.maxShotChargeTime) {
                        const ShotTimingResult timing = evaluateShotTimingForPlayer(1.0f, p, cfg);
                        if (executeTimedShot(state, i, timing, 1.0f, court, cfg)) {
                            events.shotLaunched = true;
                            events.shotTiming = timing;
                        }
                    }
                } else {
                    const float meter = std::clamp(p.shotChargeTime / std::max(0.01f, cfg.maxShotChargeTime), 0.0f, 1.0f);
                    const ShotTimingResult timing = evaluateShotTimingForPlayer(meter, p, cfg);
                    if (executeTimedShot(state, i, timing, meter, court, cfg)) {
                        events.shotLaunched = true;
                        events.shotTiming = timing;
                    }
                }
            }
        } else if (!p.hasBall) {
            p.shotCharging = false;
            p.shotChargeTime = 0.0f;
        }
    }

    // 3. Active Dunk Flight & Slam Resolution
    for (int i = 0; i < static_cast<int>(state.players.size()); ++i) {
        PlayerState& dunker = state.players[i];
        if (!dunker.dunkActive) continue;

        dunker.dunkTimer += simDt;
        const float t = std::clamp(dunker.dunkTimer / std::max(0.01f, dunker.dunkDuration), 0.0f, 1.0f);
        const auto& hoop = court.hoop(dunker.dunkTargetHoop);
        const float approachOffset = (dunker.dunkTargetHoop == jam::court::CourtSide::Right) ? -10.0f : 10.0f;
        const float endX = hoop.center.x + approachOffset;
        const float endY = hoop.center.y;

        dunker.pos.x = dunker.dunkStartPos.x + (endX - dunker.dunkStartPos.x) * t;
        dunker.pos.y = dunker.dunkStartPos.y + (endY - dunker.dunkStartPos.y) * t;
        const float baseZ = dunker.dunkStartPos.z * (1.0f - t) + (hoop.center.z - 18.0f) * t;
        const float arcZ = 4.0f * t * (1.0f - t) * (cfg.dunkPeakHeight - 60.0f);
        dunker.pos.z = baseZ + arcZ;

        state.ball.pos = {dunker.pos.x + (dunker.dunkTargetHoop == jam::court::CourtSide::Right ? 10.0f : -10.0f),
                          dunker.pos.y,
                          dunker.pos.z + 30.0f};
        state.ball.vel = {0.0f, 0.0f, 0.0f};
        state.ball.inFlight = false;
        stepFlameTrail(dunker.flameTrail, dunker.flameTrailTimer, dunker.onFire, dunker.pos, simDt, 0.025f, 0.35f);

        if (dunker.dunkTimer >= dunker.dunkDuration) {
            const Team scoringTeam = dunker.team;
            const bool wasAlleyOop = dunker.isAlleyOopDunk;
            const bool shatterGlass = dunker.dunkWithTurbo || wasAlleyOop || dunker.onFire;
            const jam::court::CourtSide dunkSide = dunker.dunkTargetHoop;

            dunker.dunkActive = false;
            dunker.hasBall = false;
            dunker.vel.z = -90.0f;

            events.dunked = true;
            events.scored = true;
            events.pointsScored = 2;
            events.scoringTeam = scoringTeam;

            if (scoringTeam == Team::Home) {
                state.homeScore += 2;
            } else {
                state.awayScore += 2;
            }

            state.lastScoreWasDunk = true;
            state.lastScoreWasAlleyOop = wasAlleyOop;
            state.scoreFlashTimer = cfg.celebrationDuration;
            state.celebrationTimer = cfg.celebrationDuration;
            state.rimShakeTimer = cfg.rimShakeDuration;
            state.rimShakeSide = dunkSide;

            if (shatterGlass) {
                const int sideIdx = (dunkSide == jam::court::CourtSide::Left) ? 0 : 1;
                state.backboardShattered[sideIdx] = true;
                state.backboardShatterTimer[sideIdx] = cfg.shatterDuration;
                events.backboardShattered = true;
            }

            const bool triggerShatterStun = shatterGlass && dunker.glassShatterStunRelic;
            recordScoreForPlayer(state, i, events, cfg);
            const Team inboundTeam = (scoringTeam == Team::Home) ? Team::Away : Team::Home;
            resetPossessionForTeam(state, inboundTeam, court, cfg);
            if (triggerShatterStun) {
                for (auto& opp : state.players) {
                    if (opp.team != scoringTeam) {
                        opp.stunTimer = 2.50f;
                        opp.pickupCooldown = 0.75f;
                    }
                }
                events.glassShatterStunned = true;
            }
            return events;
        }
    }

    // 4. Ball possession dribble OR free-flight physics + pickup / alley-oop catch
    const int shooterIdxForTrail = findPlayerIndexById(state, state.lastShooterId);
    const bool ballOnFire = state.ball.inFlight && shooterIdxForTrail >= 0 && state.players[shooterIdxForTrail].onFire;
    stepFlameTrail(state.ballFlameTrail, state.ballFlameTrailTimer, ballOnFire, state.ball.pos, simDt, 0.025f, 0.28f);

    const int holderIdx = findBallHolderIndex(state);
    if (holderIdx >= 0) {
        PlayerState& holder = state.players[holderIdx];
        if (!holder.dunkActive) {
            const float moveSpeed = std::hypot(holder.vel.x, holder.vel.y);
            holder.dribblePhase += simDt * (moveSpeed > 20.0f ? 14.0f : 7.0f);
            const float dribbleZ = 10.0f + std::fabs(std::sin(holder.dribblePhase)) * 18.0f;
            state.ball.pos = {holder.pos.x + holder.facing.x * 16.0f,
                              holder.pos.y + holder.facing.y * 6.0f + 4.0f,
                              dribbleZ};
            state.ball.vel = {0.0f, 0.0f, 0.0f};
            state.ball.inFlight = false;
        }
    } else {
        jam::court::CourtSpec effCourt = court;
        if (state.fourPointLineActive) {
            effCourt.fourPointLineEnabled = true;
        }
        const jam::court::StepResult res = jam::court::stepBallPhysics(state.ball, simDt, effCourt);
        if (res.hitRim && !state.buzzerBeaterActive && !res.scored) {
            state.shotClock = cfg.shotClockDuration;
        }
        if (res.scored) {
            events.scored = true;
            events.pointsScored = res.pointsScored;
            events.scoringTeam = (res.scoredHoop == jam::court::CourtSide::Right) ? Team::Home : Team::Away;
            if (events.scoringTeam == Team::Home) {
                state.homeScore += res.pointsScored;
            } else {
                state.awayScore += res.pointsScored;
            }
            state.lastScoreWasDunk = false;
            state.lastScoreWasAlleyOop = false;
            state.scoreFlashTimer = 1.25f;
            state.celebrationTimer = 1.00f;
            const int scorerIdx = findPlayerIndexById(state, state.lastShooterId);
            recordScoreForPlayer(state, scorerIdx, events, cfg);
            const Team inboundTeam = (events.scoringTeam == Team::Home) ? Team::Away : Team::Home;
            resetPossessionForTeam(state, inboundTeam, court, cfg);
            return events;
        }
        if (res.bouncedFloor) {
            state.alleyOopActive = false;
            if (state.lastShooterId >= 0) {
                extinguishStreakById(state, state.lastShooterId);
                state.lastShooterId = -1;
            }
            if (state.buzzerBeaterActive) {
                events.shotClockViolation = true;
                state.shotClockViolationTimer = cfg.shotClockViolationFlashDuration;
                const Team newPossession = (state.possessionTeam == Team::Home) ? Team::Away : Team::Home;
                resetPossessionForTeam(state, newPossession, court, cfg);
                return events;
            }
        }

        // Mid-air alley-oop catch or loose-ball / pass pickup
        for (int i = 0; i < static_cast<int>(state.players.size()); ++i) {
            PlayerState& p = state.players[i];
            if (p.stunTimer > 0.0f || p.pickupCooldown > 0.0f) continue;

            if (state.alleyOopActive && state.passTargetPlayerId == p.id) {
                const float horizDist = std::hypot(state.ball.pos.x - p.pos.x, state.ball.pos.y - p.pos.y);
                const float vertDiff = std::fabs(state.ball.pos.z - (p.pos.z + 36.0f));
                if (p.pos.z >= 10.0f && horizDist <= cfg.alleyOopCatchRadius && vertDiff <= 58.0f) {
                    p.hasBall = true;
                    state.alleyOopActive = false;
                    state.passTargetPlayerId = -1;
                    state.lastShooterId = -1;
                    state.ball.inFlight = false;
                    state.ball.vel = {0.0f, 0.0f, 0.0f};
                    if (executeDunk(state, i, true, true, court, cfg)) {
                        events.alleyOopCompleted = true;
                    }
                    break;
                }
            }

            const float radius = (state.passTargetPlayerId == p.id) ? cfg.passCatchRadius : cfg.pickupRadius;
            if (state.ball.pos.z <= 48.0f &&
                std::hypot(state.ball.pos.x - p.pos.x, state.ball.pos.y - p.pos.y) <= radius) {
                p.hasBall = true;
                state.passTargetPlayerId = -1;
                state.lastShooterId = -1;
                state.alleyOopActive = false;
                state.ball.inFlight = false;
                state.ball.vel = {0.0f, 0.0f, 0.0f};
                if (state.possessionTeam != p.team) {
                    state.possessionTeam = p.team;
                    state.shotClock = cfg.shotClockDuration;
                }
                break;
            }
        }
    }

    return events;
}

} // namespace jam::game
