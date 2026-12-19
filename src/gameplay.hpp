#pragma once

#include "court_physics.hpp"

#include <algorithm>
#include <array>
#include <cmath>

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

inline void resetPossessionAfterScore(MatchState& state, Team scoringTeam,
                                      const jam::court::CourtSpec& court = jam::court::kDefaultCourt) noexcept {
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
    }

    state.players[0].pos = {380.0f, cy, 0.0f};
    state.players[0].facing = {1.0f, 0.0f};
    state.players[1].pos = {500.0f, cy - 135.0f, 0.0f};
    state.players[1].facing = {1.0f, 0.0f};
    state.players[2].pos = {900.0f, cy, 0.0f};
    state.players[2].facing = {-1.0f, 0.0f};
    state.players[3].pos = {780.0f, cy + 135.0f, 0.0f};
    state.players[3].facing = {-1.0f, 0.0f};

    const int inboundIdx = (scoringTeam == Team::Home) ? 2 : 0;
    state.players[inboundIdx].hasBall = true;
    state.players[inboundIdx].pickupCooldown = 0.0f;
    state.passTargetPlayerId = -1;
    state.alleyOopActive = false;
    state.ball.inFlight = false;
    state.ball.scoredThisShot = false;
    state.ball.vel = {0.0f, 0.0f, 0.0f};
    state.ball.pos = {state.players[inboundIdx].pos.x + state.players[inboundIdx].facing.x * 16.0f,
                      state.players[inboundIdx].pos.y + 4.0f, 16.0f};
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

        if (input.turboHeld && p.turbo > 1.0f && moveLen > 0.05f && !p.shotCharging) {
            p.turboActive = true;
            p.turbo = std::max(0.0f, p.turbo - cfg.turboDrainPerSec * dt);
        } else {
            p.turboActive = false;
            if (!input.turboHeld) {
                p.turbo = std::min(cfg.maxTurbo, p.turbo + cfg.turboRegenPerSec * dt);
            }
        }

        const float speed = p.shotCharging ? (cfg.walkSpeed * 0.20f)
                                           : (p.turboActive ? cfg.turboSpeed : cfg.walkSpeed);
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
    const float flightTime = std::clamp(dist / cfg.passSpeed, 0.12f, 0.65f);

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
        if (dist <= cfg.stealRange) {
            holder.hasBall = false;
            holder.pickupCooldown = 0.50f;
            holder.stunTimer = 0.22f;
            stealer.hasBall = true;
            stealer.pickupCooldown = 0.0f;
            state.passTargetPlayerId = -1;
            state.ball.inFlight = false;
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

    // Block attempt if a shot is in flight nearby
    if (state.ball.inFlight) {
        if (actor.pos.z <= 1.0f) {
            actor.vel.z = cfg.blockJumpZVel;
        }
        const float ballDist = std::hypot(state.ball.pos.x - actor.pos.x, state.ball.pos.y - actor.pos.y);
        if (ballDist <= cfg.blockReach && state.ball.pos.z <= actor.pos.z + 135.0f) {
            state.ball.vel.x = -state.ball.vel.x * 0.55f + actor.facing.x * 140.0f;
            state.ball.vel.y = -state.ball.vel.y * 0.55f + actor.facing.y * 140.0f;
            state.ball.vel.z = 110.0f;
            state.ball.inFlight = false;
            events.blocked = true;
            return;
        }
    }

    // Shove nearest opponent in range
    int targetIdx = -1;
    float bestDist = cfg.shoveRange;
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
    if (turboHeld && actor.turbo >= cfg.turboShoveCost) {
        actor.turbo -= cfg.turboShoveCost;
        impulse *= 1.35f;
    }

    target.vel.x = dx * impulse;
    target.vel.y = dy * impulse;
    target.stunTimer = cfg.shoveStunDuration;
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
    return dist <= cfg.dunkRange;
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
    const float maxRange = isAlleyOop ? (cfg.dunkRange * 1.45f) : cfg.dunkRange;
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
    const jam::court::Vec2 offset = computeShotTargetOffset(meter, targetHoop, cfg);
    state.passTargetPlayerId = -1;
    state.alleyOopActive = false;
    jam::court::launchShot(state.ball,
                           jam::court::Vec3{shooter.pos.x, shooter.pos.y, 48.0f + shooter.pos.z},
                           targetHoop, 0.85f, court, jam::court::kDefaultPhysics, offset);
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
    if (mateToHoopDist > cfg.alleyOopMaxRange) {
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

    // 1. Movement & turbo stamina
    for (int i = 0; i < static_cast<int>(state.players.size()); ++i) {
        applyPlayerMovement(state.players[i], inputs[i], dt, court, cfg);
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
                    p.shotChargeTime += dt;
                    if (p.shotChargeTime >= cfg.maxShotChargeTime) {
                        const ShotTimingResult timing = evaluateShotTiming(1.0f, cfg);
                        if (executeTimedShot(state, i, timing, 1.0f, court, cfg)) {
                            events.shotLaunched = true;
                            events.shotTiming = timing;
                        }
                    }
                } else {
                    const float meter = std::clamp(p.shotChargeTime / std::max(0.01f, cfg.maxShotChargeTime), 0.0f, 1.0f);
                    const ShotTimingResult timing = evaluateShotTiming(meter, cfg);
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

        dunker.dunkTimer += dt;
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

        if (dunker.dunkTimer >= dunker.dunkDuration) {
            const Team scoringTeam = dunker.team;
            const bool wasAlleyOop = dunker.isAlleyOopDunk;
            const bool shatterGlass = dunker.dunkWithTurbo || wasAlleyOop;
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

            resetPossessionAfterScore(state, scoringTeam, court);
            return events;
        }
    }

    // 4. Ball possession dribble OR free-flight physics + pickup / alley-oop catch
    const int holderIdx = findBallHolderIndex(state);
    if (holderIdx >= 0) {
        PlayerState& holder = state.players[holderIdx];
        if (!holder.dunkActive) {
            const float moveSpeed = std::hypot(holder.vel.x, holder.vel.y);
            holder.dribblePhase += dt * (moveSpeed > 20.0f ? 14.0f : 7.0f);
            const float dribbleZ = 10.0f + std::fabs(std::sin(holder.dribblePhase)) * 18.0f;
            state.ball.pos = {holder.pos.x + holder.facing.x * 16.0f,
                              holder.pos.y + holder.facing.y * 6.0f + 4.0f,
                              dribbleZ};
            state.ball.vel = {0.0f, 0.0f, 0.0f};
            state.ball.inFlight = false;
        }
    } else {
        const jam::court::StepResult res = jam::court::stepBallPhysics(state.ball, dt, court);
        if (res.bouncedFloor) {
            state.alleyOopActive = false;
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
            resetPossessionAfterScore(state, events.scoringTeam, court);
            return events;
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
                state.alleyOopActive = false;
                state.ball.inFlight = false;
                state.ball.vel = {0.0f, 0.0f, 0.0f};
                break;
            }
        }
    }

    return events;
}

} // namespace jam::game
