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

struct PlayerInput {
    float moveX = 0.0f;
    float moveY = 0.0f;
    bool turboHeld = false;
    bool passOrStealPressed = false;
    bool shoveOrBlockPressed = false;
    bool shootPressed = false;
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
};

inline constexpr MatchConfig kDefaultMatchConfig{};

struct ActionEvents {
    bool passed = false;
    bool stolen = false;
    bool shoved = false;
    bool blocked = false;
    bool shotLaunched = false;
    bool scored = false;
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
        p.stunTimer = 0.0f;
        p.pickupCooldown = 0.25f;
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

    if (p.stunTimer > 0.0f) {
        p.stunTimer = std::max(0.0f, p.stunTimer - dt);
        p.turboActive = false;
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

        if (input.turboHeld && p.turbo > 1.0f && moveLen > 0.05f) {
            p.turboActive = true;
            p.turbo = std::max(0.0f, p.turbo - cfg.turboDrainPerSec * dt);
        } else {
            p.turboActive = false;
            if (!input.turboHeld) {
                p.turbo = std::min(cfg.maxTurbo, p.turbo + cfg.turboRegenPerSec * dt);
            }
        }

        const float speed = p.turboActive ? cfg.turboSpeed : cfg.walkSpeed;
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
    passer.pickupCooldown = cfg.passCooldown;
    state.passTargetPlayerId = mate.id;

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
        state.passTargetPlayerId = -1;
        state.ball.inFlight = false;
        state.ball.pos = {target.pos.x + dx * 18.0f, target.pos.y + dy * 18.0f, 32.0f};
        state.ball.vel = {dx * 165.0f, dy * 165.0f, 185.0f};
    }

    events.shoved = true;
}

inline bool executeShoot(MatchState& state, int shooterIdx,
                         const jam::court::CourtSpec& court = jam::court::kDefaultCourt) noexcept {
    PlayerState& shooter = state.players[shooterIdx];
    if (!shooter.hasBall || shooter.stunTimer > 0.0f) {
        return false;
    }

    shooter.hasBall = false;
    shooter.pickupCooldown = 0.35f;
    if (shooter.pos.z <= 1.0f) {
        shooter.vel.z = 240.0f;
    }

    const jam::court::CourtSide targetHoop = targetHoopForTeam(shooter.team);
    state.passTargetPlayerId = -1;
    jam::court::launchShot(state.ball,
                           jam::court::Vec3{shooter.pos.x, shooter.pos.y, 48.0f + shooter.pos.z},
                           targetHoop, 0.85f, court);
    return true;
}

inline PlayerInput computeAiInput(const MatchState& state, int aiIdx,
                                  const jam::court::CourtSpec& court = jam::court::kDefaultCourt) noexcept {
    PlayerInput in{};
    const PlayerState& self = state.players[aiIdx];
    if (self.stunTimer > 0.0f) return in;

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
        // Chase loose ball if closest on team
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
        // Teammate AI: space to offensive wing
        const float wingY = (self.id % 2 == 1) ? (court.center.y - 150.0f) : (court.center.y + 150.0f);
        const float targetX = (self.team == Team::Home) ? 920.0f : 360.0f;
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

    // 1. Movement & turbo stamina
    for (int i = 0; i < static_cast<int>(state.players.size()); ++i) {
        applyPlayerMovement(state.players[i], inputs[i], dt, court, cfg);
    }

    // 2. Player actions (Pass/Steal, Shove/Block, Shoot)
    for (int i = 0; i < static_cast<int>(state.players.size()); ++i) {
        const PlayerInput& in = inputs[i];
        if (in.passOrStealPressed) {
            if (state.players[i].hasBall) {
                if (executePass(state, i, cfg)) {
                    events.passed = true;
                }
            } else {
                if (executeSteal(state, i, cfg)) {
                    events.stolen = true;
                }
            }
        }
        if (in.shoveOrBlockPressed) {
            executeShoveOrBlock(state, i, in.turboHeld, events, cfg);
        }
        if (in.shootPressed) {
            if (executeShoot(state, i, court)) {
                events.shotLaunched = true;
            }
        }
    }

    // 3. Ball possession dribble OR free-flight physics + pickup
    const int holderIdx = findBallHolderIndex(state);
    if (holderIdx >= 0) {
        PlayerState& holder = state.players[holderIdx];
        const float moveSpeed = std::hypot(holder.vel.x, holder.vel.y);
        holder.dribblePhase += dt * (moveSpeed > 20.0f ? 14.0f : 7.0f);
        const float dribbleZ = 10.0f + std::fabs(std::sin(holder.dribblePhase)) * 18.0f;
        state.ball.pos = {holder.pos.x + holder.facing.x * 16.0f,
                          holder.pos.y + holder.facing.y * 6.0f + 4.0f,
                          dribbleZ};
        state.ball.vel = {0.0f, 0.0f, 0.0f};
        state.ball.inFlight = false;
    } else {
        const jam::court::StepResult res = jam::court::stepBallPhysics(state.ball, dt, court);
        if (res.scored) {
            events.scored = true;
            events.pointsScored = res.pointsScored;
            events.scoringTeam = (res.scoredHoop == jam::court::CourtSide::Right) ? Team::Home : Team::Away;
            if (events.scoringTeam == Team::Home) {
                state.homeScore += res.pointsScored;
            } else {
                state.awayScore += res.pointsScored;
            }
            state.scoreFlashTimer = 1.25f;
            resetPossessionAfterScore(state, events.scoringTeam, court);
            return events;
        }

        // Loose-ball / pass pickup
        for (auto& p : state.players) {
            if (p.stunTimer > 0.0f || p.pickupCooldown > 0.0f) continue;
            const float radius = (state.passTargetPlayerId == p.id) ? cfg.passCatchRadius : cfg.pickupRadius;
            if (state.ball.pos.z <= 48.0f &&
                std::hypot(state.ball.pos.x - p.pos.x, state.ball.pos.y - p.pos.y) <= radius) {
                p.hasBall = true;
                state.passTargetPlayerId = -1;
                state.ball.inFlight = false;
                state.ball.vel = {0.0f, 0.0f, 0.0f};
                break;
            }
        }
    }

    return events;
}

} // namespace jam::game
