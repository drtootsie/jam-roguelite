#include "court_physics.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>

namespace {

void testCourtDimensionsAndHoops() {
    using namespace jam::court;

    assert(kLogicalWidth == 1280.0f);
    assert(kLogicalHeight == 720.0f);
    assert(kDefaultCourt.bounds.left == 60.0f);
    assert(kDefaultCourt.bounds.top == 60.0f);
    assert(kDefaultCourt.bounds.right == 1220.0f);
    assert(kDefaultCourt.bounds.bottom == 660.0f);
    assert(kDefaultCourt.bounds.width() == 1160.0f);
    assert(kDefaultCourt.bounds.height() == 600.0f);

    // Keys / paint areas
    assert(isInKey(180.0f, 360.0f, CourtSide::Left));
    assert(!isInKey(320.0f, 360.0f, CourtSide::Left));
    assert(isInKey(1100.0f, 360.0f, CourtSide::Right));
    assert(!isInKey(950.0f, 360.0f, CourtSide::Right));

    // Left and right hoop symmetry
    assert(kDefaultCourt.leftHoop.center.y == kDefaultCourt.center.y);
    assert(kDefaultCourt.rightHoop.center.y == kDefaultCourt.center.y);
    assert(kDefaultCourt.leftHoop.center.z == 120.0f);
    assert(kDefaultCourt.rightHoop.center.z == 120.0f);
    assert(std::abs((kDefaultCourt.center.x - kDefaultCourt.leftHoop.center.x) -
                    (kDefaultCourt.rightHoop.center.x - kDefaultCourt.center.x)) < 1e-4f);
}

void testCourtClamping() {
    using namespace jam::court;

    const Vec2 topLeft = clampedToCourt(10.0f, 20.0f, 18.0f);
    assert(topLeft.x == 78.0f);
    assert(topLeft.y == 78.0f);

    const Vec2 bottomRight = clampedToCourt(1275.0f, 715.0f, 18.0f);
    assert(bottomRight.x == 1202.0f);
    assert(bottomRight.y == 642.0f);

    float px = 640.0f;
    float py = 360.0f;
    clampToCourt(px, py, 18.0f);
    assert(px == 640.0f && py == 360.0f);
    assert(isInBounds(px, py, 18.0f));
    assert(!isInBounds(50.0f, 360.0f));
}

void testThreePointerClassification() {
    using namespace jam::court;

    // Right hoop (1156, 360)
    assert(!isThreePointer(1156.0f, 360.0f, CourtSide::Right)); // under hoop
    assert(!isThreePointer(1000.0f, 360.0f, CourtSide::Right)); // free-throw line (2PT)
    assert(!isThreePointer(1140.0f, 110.0f, CourtSide::Right)); // baseline mid-range (2PT)
    assert(!isThreePointer(880.0f, 360.0f, CourtSide::Right));  // just inside top of arc (dx=276 < 285)
    assert(shotPointValue(880.0f, 360.0f, CourtSide::Right) == 2);

    assert(isThreePointer(865.0f, 360.0f, CourtSide::Right));   // top of 3PT arc (dx=291 >= 285)
    assert(isThreePointer(1156.0f, 80.0f, CourtSide::Right));   // top corner 3 (y=80 <= 96)
    assert(isThreePointer(1156.0f, 640.0f, CourtSide::Right));  // bottom corner 3 (y=640 >= 624)
    assert(isThreePointer(400.0f, 360.0f, CourtSide::Right));   // backcourt heave
    assert(shotPointValue(865.0f, 360.0f, CourtSide::Right) == 3);

    // Left hoop (124, 360)
    assert(!isThreePointer(124.0f, 360.0f, CourtSide::Left));   // under hoop
    assert(!isThreePointer(280.0f, 360.0f, CourtSide::Left));   // free-throw line (2PT)
    assert(!isThreePointer(130.0f, 110.0f, CourtSide::Left));   // baseline mid-range (2PT)
    assert(!isThreePointer(400.0f, 360.0f, CourtSide::Left));   // just inside top of arc (dx=276 < 285)

    assert(isThreePointer(415.0f, 360.0f, CourtSide::Left));    // top of 3PT arc (dx=291 >= 285)
    assert(isThreePointer(124.0f, 80.0f, CourtSide::Left));     // top corner 3
    assert(isThreePointer(124.0f, 640.0f, CourtSide::Left));    // bottom corner 3
    assert(isThreePointer(900.0f, 360.0f, CourtSide::Left));    // backcourt heave
}

void testGravityAndFloorBounce() {
    using namespace jam::court;

    BallState ball{};
    ball.pos = {640.0f, 360.0f, 120.0f};
    ball.vel = {100.0f, 0.0f, 0.0f};

    bool bounced = false;
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 120; ++i) {
        const StepResult res = stepBallPhysics(ball, dt);
        assert(ball.pos.z >= ball.radius);
        if (res.bouncedFloor) {
            bounced = true;
            assert(ball.vel.z > 0.0f);
            break;
        }
    }
    assert(bounced);
}

void testBackboardRebound() {
    using namespace jam::court;

    // Right backboard at x=1172, y in [324, 396], z in [108, 156]
    BallState rightBall{};
    rightBall.pos = {1155.0f, 360.0f, 138.0f};
    rightBall.vel = {420.0f, 0.0f, 10.0f};

    bool hitRight = false;
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 30; ++i) {
        const StepResult res = stepBallPhysics(rightBall, dt);
        if (res.hitBackboard) {
            hitRight = true;
            assert(rightBall.vel.x < 0.0f);
            assert(rightBall.pos.x <= kDefaultCourt.rightHoop.backboardX - rightBall.radius + 1e-3f);
            break;
        }
    }
    assert(hitRight);

    // Left backboard at x=108
    BallState leftBall{};
    leftBall.pos = {125.0f, 360.0f, 138.0f};
    leftBall.vel = {-420.0f, 0.0f, 10.0f};

    bool hitLeft = false;
    for (int i = 0; i < 30; ++i) {
        const StepResult res = stepBallPhysics(leftBall, dt);
        if (res.hitBackboard) {
            hitLeft = true;
            assert(leftBall.vel.x > 0.0f);
            assert(leftBall.pos.x >= kDefaultCourt.leftHoop.backboardX + leftBall.radius - 1e-3f);
            break;
        }
    }
    assert(hitLeft);
}

void testRimCollision() {
    using namespace jam::court;

    // Drop ball directly onto the front edge of the right rim (x = 1156 - 14 = 1142)
    BallState ball{};
    ball.pos = {kDefaultCourt.rightHoop.center.x - kDefaultCourt.rightHoop.rimRadius,
                kDefaultCourt.rightHoop.center.y,
                kDefaultCourt.rightHoop.center.z + 24.0f};
    ball.vel = {0.0f, 0.0f, -120.0f};

    bool hitRim = false;
    bool scored = false;
    const float dt = 1.0f / 120.0f;
    for (int i = 0; i < 40; ++i) {
        const StepResult res = stepBallPhysics(ball, dt);
        if (res.hitRim) {
            hitRim = true;
        }
        if (res.scored) {
            scored = true;
        }
    }
    assert(hitRim);
    assert(!scored);
    assert(ball.vel.z > -120.0f);
}

void testTwoAndThreePointScoring() {
    using namespace jam::court;

    const float dt = 1.0f / 60.0f;

    // 2PT shot from free-throw line toward right hoop
    BallState twoPtBall{};
    launchShot(twoPtBall, Vec3{1000.0f, 360.0f, 60.0f}, CourtSide::Right, 0.85f);
    assert(twoPtBall.shotPoints == 2);

    int twoPtScoreCount = 0;
    int twoPtPoints = 0;
    for (int i = 0; i < 120; ++i) {
        const StepResult res = stepBallPhysics(twoPtBall, dt);
        if (res.scored) {
            ++twoPtScoreCount;
            twoPtPoints = res.pointsScored;
            assert(res.scoredHoop == CourtSide::Right);
        }
    }
    assert(twoPtScoreCount == 1);
    assert(twoPtPoints == 2);

    // 3PT shot from beyond left arc toward left hoop
    BallState threePtBall{};
    launchShot(threePtBall, Vec3{430.0f, 360.0f, 60.0f}, CourtSide::Left, 0.90f);
    assert(threePtBall.shotPoints == 3);

    int threePtScoreCount = 0;
    int threePtPoints = 0;
    for (int i = 0; i < 120; ++i) {
        const StepResult res = stepBallPhysics(threePtBall, dt);
        if (res.scored) {
            ++threePtScoreCount;
            threePtPoints = res.pointsScored;
            assert(res.scoredHoop == CourtSide::Left);
        }
    }
    assert(threePtScoreCount == 1);
    assert(threePtPoints == 3);

    // Upward crossing through rim must not score
    BallState upwardBall{};
    upwardBall.pos = {kDefaultCourt.rightHoop.center.x,
                      kDefaultCourt.rightHoop.center.y,
                      kDefaultCourt.rightHoop.center.z - 8.0f};
    upwardBall.vel = {0.0f, 0.0f, 240.0f};
    for (int i = 0; i < 10; ++i) {
        const StepResult res = stepBallPhysics(upwardBall, dt);
        assert(!res.scored);
    }
}

} // namespace

int main() {
    // Verify basic C++20 physics/ball step math used in jam_roguelite
    float bx = 640.0f;
    float bvx = 220.0f;
    const float dt = 1.0f / 60.0f;
    bx += bvx * dt;
    assert(std::abs(bx - (640.0f + 220.0f / 60.0f)) < 1e-4f);

    testCourtDimensionsAndHoops();
    testCourtClamping();
    testThreePointerClassification();
    testGravityAndFloorBounce();
    testBackboardRebound();
    testRimCollision();
    testTwoAndThreePointScoring();
    return 0;
}
