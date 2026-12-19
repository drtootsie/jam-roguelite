#pragma once

#include <algorithm>
#include <cmath>

namespace jam::court {

inline constexpr float kLogicalWidth = 1280.0f;
inline constexpr float kLogicalHeight = 720.0f;

enum class CourtSide {
    Left,
    Right
};

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct RectF {
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;

    constexpr float width() const noexcept { return right - left; }
    constexpr float height() const noexcept { return bottom - top; }
    constexpr bool contains(float x, float y) const noexcept {
        return x >= left && x <= right && y >= top && y <= bottom;
    }
};

struct HoopSpec {
    Vec3 center{};
    float rimRadius = 14.0f;
    float backboardX = 0.0f;
    float backboardHalfWidth = 36.0f;
    float backboardBottomZ = 108.0f;
    float backboardTopZ = 156.0f;
};

struct CourtSpec {
    RectF bounds{60.0f, 60.0f, 1220.0f, 660.0f};
    RectF leftKey{60.0f, 264.0f, 288.0f, 456.0f};
    RectF rightKey{992.0f, 264.0f, 1220.0f, 456.0f};

    Vec2 center{640.0f, 360.0f};
    float centerCircleRadius = 72.0f;
    float freeThrowCircleRadius = 72.0f;

    // 3PT arc centered at hoop (23.75 ft scaled) with 22 ft corner-3 straightaways
    float threePtRadius = 285.0f;
    float threePtCornerHalfSpan = 264.0f;

    // Wave 5: 4-Point Line relic extension
    float fourPointRadius = 395.0f;
    bool fourPointLineEnabled = false;

    HoopSpec leftHoop{
        {124.0f, 360.0f, 120.0f},
        14.0f,
        108.0f,
        36.0f,
        108.0f,
        156.0f
    };

    HoopSpec rightHoop{
        {1156.0f, 360.0f, 120.0f},
        14.0f,
        1172.0f,
        36.0f,
        108.0f,
        156.0f
    };

    constexpr const HoopSpec& hoop(CourtSide side) const noexcept {
        return side == CourtSide::Left ? leftHoop : rightHoop;
    }

    constexpr const RectF& key(CourtSide side) const noexcept {
        return side == CourtSide::Left ? leftKey : rightKey;
    }
};

inline constexpr CourtSpec kDefaultCourt{};

inline float threePtCornerBreakOffset(const CourtSpec& court = kDefaultCourt) noexcept {
    const float r = court.threePtRadius;
    const float c = court.threePtCornerHalfSpan;
    const float diff = r * r - c * c;
    return diff > 0.0f ? std::sqrt(diff) : 0.0f;
}

inline void clampToCourt(float& x, float& y, float margin = 0.0f,
                         const CourtSpec& court = kDefaultCourt) noexcept {
    const float minX = court.bounds.left + margin;
    const float maxX = court.bounds.right - margin;
    const float minY = court.bounds.top + margin;
    const float maxY = court.bounds.bottom - margin;
    x = std::clamp(x, minX, maxX);
    y = std::clamp(y, minY, maxY);
}

inline Vec2 clampedToCourt(float x, float y, float margin = 0.0f,
                           const CourtSpec& court = kDefaultCourt) noexcept {
    clampToCourt(x, y, margin, court);
    return Vec2{x, y};
}

inline bool isInBounds(float x, float y, float margin = 0.0f,
                       const CourtSpec& court = kDefaultCourt) noexcept {
    return x >= court.bounds.left + margin &&
           x <= court.bounds.right - margin &&
           y >= court.bounds.top + margin &&
           y <= court.bounds.bottom - margin;
}

inline bool isInKey(float x, float y, CourtSide side,
                    const CourtSpec& court = kDefaultCourt) noexcept {
    return court.key(side).contains(x, y);
}

inline bool isThreePointer(float x, float y, CourtSide targetHoop,
                           const CourtSpec& court = kDefaultCourt) noexcept {
    const HoopSpec& hoop = court.hoop(targetHoop);
    const float dy = std::abs(y - hoop.center.y);
    const float dx = (targetHoop == CourtSide::Right)
                         ? (hoop.center.x - x)
                         : (x - hoop.center.x);

    const float cornerDx = threePtCornerBreakOffset(court);
    if (dx <= cornerDx) {
        return dy >= court.threePtCornerHalfSpan;
    }

    const float distSq = dx * dx + dy * dy;
    return distSq >= court.threePtRadius * court.threePtRadius;
}

inline bool isThreePointer(float x, float y, bool targetRightHoop,
                           const CourtSpec& court = kDefaultCourt) noexcept {
    return isThreePointer(x, y, targetRightHoop ? CourtSide::Right : CourtSide::Left, court);
}

inline bool isFourPointer(float x, float y, CourtSide targetHoop,
                          const CourtSpec& court = kDefaultCourt) noexcept {
    const HoopSpec& hoop = court.hoop(targetHoop);
    const float dy = std::abs(y - hoop.center.y);
    const float dx = (targetHoop == CourtSide::Right)
                         ? (hoop.center.x - x)
                         : (x - hoop.center.x);
    if (dx <= 0.0f) {
        return false;
    }
    const float distSq = dx * dx + dy * dy;
    return distSq >= court.fourPointRadius * court.fourPointRadius;
}

inline int shotPointValue(float x, float y, CourtSide targetHoop,
                          const CourtSpec& court = kDefaultCourt) noexcept {
    if (court.fourPointLineEnabled && isFourPointer(x, y, targetHoop, court)) {
        return 4;
    }
    return isThreePointer(x, y, targetHoop, court) ? 3 : 2;
}

struct PhysicsConfig {
    float gravity = 720.0f;
    float floorRestitution = 0.72f;
    float floorFriction = 0.88f;
    float backboardRestitution = 0.65f;
    float rimRestitution = 0.55f;
    float wallRestitution = 0.75f;
    float rimTubeRadius = 2.0f;
};

inline constexpr PhysicsConfig kDefaultPhysics{};

struct BallState {
    Vec3 pos{640.0f, 360.0f, 10.0f};
    Vec3 vel{0.0f, 0.0f, 0.0f};
    float radius = 10.0f;

    bool inFlight = false;
    CourtSide targetHoop = CourtSide::Right;
    Vec2 shotOrigin{640.0f, 360.0f};
    int shotPoints = 2;
    bool scoredThisShot = false;
    float rimMagnetScale = 1.0f;
};

struct StepResult {
    bool bouncedFloor = false;
    bool hitBackboard = false;
    bool hitRim = false;
    bool scored = false;
    CourtSide scoredHoop = CourtSide::Right;
    int pointsScored = 0;
};

inline void launchShot(BallState& ball, const Vec3& origin, CourtSide targetHoop,
                       float flightTime = 0.85f,
                       const CourtSpec& court = kDefaultCourt,
                       const PhysicsConfig& cfg = kDefaultPhysics,
                       Vec2 targetOffset = Vec2{0.0f, 0.0f}) noexcept {
    const HoopSpec& hoop = court.hoop(targetHoop);
    const float t = std::max(flightTime, 0.1f);

    ball.pos = origin;
    ball.vel.x = (hoop.center.x + targetOffset.x - origin.x) / t;
    ball.vel.y = (hoop.center.y + targetOffset.y - origin.y) / t;
    ball.vel.z = (hoop.center.z - origin.z + 0.5f * cfg.gravity * t * t) / t;

    ball.inFlight = true;
    ball.targetHoop = targetHoop;
    ball.shotOrigin = Vec2{origin.x, origin.y};
    ball.shotPoints = shotPointValue(origin.x, origin.y, targetHoop, court);
    ball.scoredThisShot = false;
}

namespace detail {

inline bool resolveBackboardCollision(BallState& ball, const Vec3& prevPos,
                                      const HoopSpec& hoop,
                                      const PhysicsConfig& cfg) noexcept {
    const float minY = hoop.center.y - hoop.backboardHalfWidth - ball.radius;
    const float maxY = hoop.center.y + hoop.backboardHalfWidth + ball.radius;
    const float minZ = hoop.backboardBottomZ - ball.radius;
    const float maxZ = hoop.backboardTopZ + ball.radius;

    if (ball.pos.y < minY || ball.pos.y > maxY ||
        ball.pos.z < minZ || ball.pos.z > maxZ) {
        return false;
    }

    const float planeX = hoop.backboardX;
    if (prevPos.x <= planeX && ball.pos.x + ball.radius >= planeX && ball.vel.x > 0.0f) {
        ball.pos.x = planeX - ball.radius;
        ball.vel.x = -ball.vel.x * cfg.backboardRestitution;
        return true;
    }
    if (prevPos.x >= planeX && ball.pos.x - ball.radius <= planeX && ball.vel.x < 0.0f) {
        ball.pos.x = planeX + ball.radius;
        ball.vel.x = -ball.vel.x * cfg.backboardRestitution;
        return true;
    }
    return false;
}

inline bool resolveRimCollision(BallState& ball, const HoopSpec& hoop,
                                const PhysicsConfig& cfg) noexcept {
    const float dx = ball.pos.x - hoop.center.x;
    const float dy = ball.pos.y - hoop.center.y;
    const float horizDist = std::hypot(dx, dy);

    float rimPtX = hoop.center.x + hoop.rimRadius;
    float rimPtY = hoop.center.y;
    if (horizDist > 1e-5f) {
        const float inv = hoop.rimRadius / horizDist;
        rimPtX = hoop.center.x + dx * inv;
        rimPtY = hoop.center.y + dy * inv;
    }

    const float rx = ball.pos.x - rimPtX;
    const float ry = ball.pos.y - rimPtY;
    const float rz = ball.pos.z - hoop.center.z;
    const float dist = std::sqrt(rx * rx + ry * ry + rz * rz);
    const float minDist = ball.radius + cfg.rimTubeRadius;

    if (dist >= minDist || dist <= 1e-5f) {
        return false;
    }

    const float nx = rx / dist;
    const float ny = ry / dist;
    const float nz = rz / dist;
    const float penetration = minDist - dist;
    ball.pos.x += nx * penetration;
    ball.pos.y += ny * penetration;
    ball.pos.z += nz * penetration;

    const float vn = ball.vel.x * nx + ball.vel.y * ny + ball.vel.z * nz;
    if (vn < 0.0f) {
        const float impulse = (1.0f + cfg.rimRestitution) * vn;
        ball.vel.x -= impulse * nx;
        ball.vel.y -= impulse * ny;
        ball.vel.z -= impulse * nz;
    }
    return true;
}

inline bool checkBasketScore(BallState& ball, const Vec3& prevPos,
                             const HoopSpec& hoop) noexcept {
    if (ball.scoredThisShot || ball.vel.z >= 0.0f) {
        return false;
    }
    if (prevPos.z < hoop.center.z || ball.pos.z > hoop.center.z) {
        return false;
    }

    const float dz = prevPos.z - ball.pos.z;
    const float frac = (dz > 1e-5f) ? ((prevPos.z - hoop.center.z) / dz) : 0.5f;
    const float crossX = prevPos.x + (ball.pos.x - prevPos.x) * frac;
    const float crossY = prevPos.y + (ball.pos.y - prevPos.y) * frac;
    const float horizDist = std::hypot(crossX - hoop.center.x, crossY - hoop.center.y);
    const float effectiveRadius = hoop.rimRadius * std::max(1.0f, ball.rimMagnetScale);

    if (horizDist <= effectiveRadius) {
        ball.scoredThisShot = true;
        ball.vel.x *= 0.35f;
        ball.vel.y *= 0.35f;
        ball.vel.z *= 0.65f;
        return true;
    }
    return false;
}

} // namespace detail

inline StepResult stepBallPhysics(BallState& ball, float dt,
                                  const CourtSpec& court = kDefaultCourt,
                                  const PhysicsConfig& cfg = kDefaultPhysics) noexcept {
    StepResult result{};
    if (dt <= 0.0f) {
        return result;
    }

    const Vec3 prevPos = ball.pos;

    ball.pos.x += ball.vel.x * dt;
    ball.pos.y += ball.vel.y * dt;
    ball.pos.z += ball.vel.z * dt - 0.5f * cfg.gravity * dt * dt;
    ball.vel.z -= cfg.gravity * dt;

    // Backboard, rim, and downward basket scoring for both hoops
    constexpr CourtSide sides[2] = {CourtSide::Left, CourtSide::Right};
    for (CourtSide side : sides) {
        const HoopSpec& hoop = court.hoop(side);
        const float horizDist = std::hypot(ball.pos.x - hoop.center.x, ball.pos.y - hoop.center.y);
        const bool magnetActive = (ball.rimMagnetScale > 1.0f && ball.inFlight &&
                                   ball.vel.z < 0.0f && side == ball.targetHoop);
        const float magnetRadius = hoop.rimRadius * std::max(1.0f, ball.rimMagnetScale);
        if (magnetActive && ball.pos.z <= hoop.center.z + 60.0f &&
            ball.pos.z >= hoop.center.z - 12.0f && horizDist <= magnetRadius * 1.4f &&
            horizDist > 1e-4f) {
            const float pull = 280.0f * dt;
            ball.vel.x += ((hoop.center.x - ball.pos.x) / horizDist) * pull;
            ball.vel.y += ((hoop.center.y - ball.pos.y) / horizDist) * pull;
        }
        if (detail::resolveBackboardCollision(ball, prevPos, hoop, cfg)) {
            result.hitBackboard = true;
        }
        const bool skipRimForMagnet = magnetActive && (horizDist <= magnetRadius);
        if (!skipRimForMagnet && detail::resolveRimCollision(ball, hoop, cfg)) {
            result.hitRim = true;
        }
        if (!result.scored && detail::checkBasketScore(ball, prevPos, hoop)) {
            result.scored = true;
            result.scoredHoop = side;
            result.pointsScored = (ball.inFlight && side == ball.targetHoop)
                                      ? ball.shotPoints
                                      : shotPointValue(ball.shotOrigin.x, ball.shotOrigin.y, side, court);
        }
    }

    // Court boundary containment
    const float minX = court.bounds.left + ball.radius;
    const float maxX = court.bounds.right - ball.radius;
    const float minY = court.bounds.top + ball.radius;
    const float maxY = court.bounds.bottom - ball.radius;

    if (ball.pos.x < minX) {
        ball.pos.x = minX;
        ball.vel.x = std::abs(ball.vel.x) * cfg.wallRestitution;
    } else if (ball.pos.x > maxX) {
        ball.pos.x = maxX;
        ball.vel.x = -std::abs(ball.vel.x) * cfg.wallRestitution;
    }
    if (ball.pos.y < minY) {
        ball.pos.y = minY;
        ball.vel.y = std::abs(ball.vel.y) * cfg.wallRestitution;
    } else if (ball.pos.y > maxY) {
        ball.pos.y = maxY;
        ball.vel.y = -std::abs(ball.vel.y) * cfg.wallRestitution;
    }

    // Hardwood floor bounce
    if (ball.pos.z <= ball.radius) {
        ball.pos.z = ball.radius;
        ball.inFlight = false;
        if (ball.vel.z < 0.0f) {
            if (std::abs(ball.vel.z) > 25.0f) {
                ball.vel.z = -ball.vel.z * cfg.floorRestitution;
                result.bouncedFloor = true;
            } else {
                ball.vel.z = 0.0f;
            }
            ball.vel.x *= cfg.floorFriction;
            ball.vel.y *= cfg.floorFriction;
        }
    }

    return result;
}

} // namespace jam::court
