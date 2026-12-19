#include "court_physics.hpp"
#include "gameplay.hpp"

#include <array>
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

void testPlayerMovementAndTurboStamina() {
    using namespace jam::game;

    float ax = 0.12f;
    float ay = -0.15f;
    applyStickDeadzone(ax, ay, 0.2f);
    assert(ax == 0.0f && ay == 0.0f);

    PlayerState p{};
    p.pos = {400.0f, 360.0f, 0.0f};
    p.turbo = 100.0f;

    // Normal walk
    PlayerInput walk{};
    walk.moveX = 1.0f;
    applyPlayerMovement(p, walk, 0.5f);
    assert(std::abs(p.pos.x - (400.0f + kDefaultMatchConfig.walkSpeed * 0.5f)) < 1e-2f);
    assert(!p.turboActive);
    assert(p.turbo == 100.0f);

    // Turbo sprint drains stamina and increases speed
    const float beforeTurboX = p.pos.x;
    PlayerInput sprint{};
    sprint.moveX = 1.0f;
    sprint.turboHeld = true;
    applyPlayerMovement(p, sprint, 0.5f);
    assert(p.turboActive);
    assert(p.pos.x - beforeTurboX > kDefaultMatchConfig.walkSpeed * 0.5f);
    assert(p.turbo < 100.0f);

    // Releasing turbo regenerates stamina
    const float drainedTurbo = p.turbo;
    PlayerInput idle{};
    applyPlayerMovement(p, idle, 0.5f);
    assert(!p.turboActive);
    assert(p.turbo > drainedTurbo);
}

void testPassAndCatch() {
    using namespace jam::game;

    MatchState match = createDefaultMatch();
    match.players[0].pos = {400.0f, 360.0f, 0.0f};
    match.players[1].pos = {580.0f, 360.0f, 0.0f};
    match.players[0].hasBall = true;
    match.players[1].hasBall = false;

    std::array<PlayerInput, 4> inputs{};
    inputs[0].passOrStealPressed = true;
    const ActionEvents ev = stepMatch(match, inputs, 1.0f / 60.0f);
    assert(ev.passed);
    assert(!match.players[0].hasBall);
    assert(match.passTargetPlayerId == match.players[1].id);

    inputs[0] = PlayerInput{};
    for (int i = 0; i < 60; ++i) {
        stepMatch(match, inputs, 1.0f / 60.0f);
        if (match.players[1].hasBall) break;
    }
    assert(match.players[1].hasBall);
}

void testStealPossession() {
    using namespace jam::game;

    MatchState match = createDefaultMatch();
    match.players[0].hasBall = false;
    match.players[2].hasBall = true;
    match.players[0].pos = {500.0f, 360.0f, 0.0f};
    match.players[2].pos = {530.0f, 360.0f, 0.0f};

    std::array<PlayerInput, 4> inputs{};
    inputs[0].passOrStealPressed = true;
    const ActionEvents ev = stepMatch(match, inputs, 1.0f / 60.0f);
    assert(ev.stolen);
    assert(match.players[0].hasBall);
    assert(!match.players[2].hasBall);
}

void testShoveAndBlock() {
    using namespace jam::game;

    // Shove jars ball loose and stuns opponent
    MatchState match = createDefaultMatch();
    match.players[0].hasBall = false;
    match.players[2].hasBall = true;
    match.players[0].pos = {500.0f, 360.0f, 0.0f};
    match.players[2].pos = {532.0f, 360.0f, 0.0f};

    std::array<PlayerInput, 4> inputs{};
    inputs[0].shoveOrBlockPressed = true;
    const ActionEvents shoveEv = stepMatch(match, inputs, 1.0f / 60.0f);
    assert(shoveEv.shoved);
    assert(!match.players[2].hasBall);
    assert(match.players[2].stunTimer > 0.0f);

    // Block swats an in-flight shot
    MatchState blockMatch = createDefaultMatch();
    blockMatch.players[0].hasBall = false;
    blockMatch.players[0].pos = {920.0f, 360.0f, 0.0f};
    jam::court::launchShot(blockMatch.ball, jam::court::Vec3{900.0f, 360.0f, 48.0f},
                           jam::court::CourtSide::Right, 0.85f);
    blockMatch.ball.pos = {930.0f, 360.0f, 95.0f};

    std::array<PlayerInput, 4> blockInputs{};
    blockInputs[0].shoveOrBlockPressed = true;
    const ActionEvents blockEv = stepMatch(blockMatch, blockInputs, 1.0f / 60.0f);
    assert(blockEv.blocked);
    assert(!blockMatch.ball.inFlight);
    assert(blockMatch.players[0].vel.z > 0.0f);
}

void testShootAndScore() {
    using namespace jam::game;

    MatchState match = createDefaultMatch();
    match.players[0].pos = {1000.0f, 360.0f, 0.0f};
    match.players[0].hasBall = true;
    match.players[2].pos = {700.0f, 200.0f, 0.0f};
    match.players[3].pos = {700.0f, 520.0f, 0.0f};

    std::array<PlayerInput, 4> inputs{};
    inputs[0].shootPressed = true;
    const ActionEvents shotEv = stepMatch(match, inputs, 1.0f / 60.0f);
    assert(shotEv.shotLaunched);
    assert(!match.players[0].hasBall);
    assert(match.ball.inFlight);

    inputs[0] = PlayerInput{};
    bool scored = false;
    for (int i = 0; i < 120; ++i) {
        const ActionEvents ev = stepMatch(match, inputs, 1.0f / 60.0f);
        if (ev.scored) {
            scored = true;
            assert(ev.scoringTeam == Team::Home);
            assert(ev.pointsScored == 2);
            break;
        }
    }
    assert(scored);
    assert(match.homeScore == 2);
    assert(match.players[2].hasBall);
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

    testPlayerMovementAndTurboStamina();
    testPassAndCatch();
    testStealPossession();
    testShoveAndBlock();
    testShootAndScore();
    return 0;
}
