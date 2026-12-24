#include "court_physics.hpp"
#include "gameplay.hpp"
#include "meta_progression.hpp"
#include "roguelite.hpp"
#include "xbox_cert.hpp"

#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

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

void testShotTimingMeterEarlyGreenLate() {
    using namespace jam::game;

    const float dt = 1.0f / 60.0f;

    // 1. Green release (~0.65 * 0.75s = 0.4875s -> ~29 frames)
    MatchState greenMatch = createDefaultMatch();
    greenMatch.players[0].pos = {960.0f, 360.0f, 0.0f};
    greenMatch.players[0].hasBall = true;
    greenMatch.players[2].pos = {700.0f, 200.0f, 0.0f};
    greenMatch.players[3].pos = {700.0f, 520.0f, 0.0f};

    std::array<PlayerInput, 4> inputs{};
    inputs[0].shootPressed = true;
    inputs[0].shootHeld = true;
    stepMatch(greenMatch, inputs, dt);
    assert(greenMatch.players[0].shotCharging);

    inputs[0].shootPressed = false;
    for (int i = 0; i < 29; ++i) {
        stepMatch(greenMatch, inputs, dt);
    }
    inputs[0].shootHeld = false;
    const ActionEvents releaseEv = stepMatch(greenMatch, inputs, dt);
    assert(releaseEv.shotLaunched);
    assert(releaseEv.shotTiming == ShotTimingResult::Green);

    bool greenScored = false;
    for (int i = 0; i < 120; ++i) {
        if (stepMatch(greenMatch, inputs, dt).scored) {
            greenScored = true;
            break;
        }
    }
    assert(greenScored);
    assert(greenMatch.homeScore == 2);

    // 2. Early release (~0.20s) misses
    MatchState earlyMatch = createDefaultMatch();
    earlyMatch.players[0].pos = {960.0f, 360.0f, 0.0f};
    earlyMatch.players[0].hasBall = true;
    earlyMatch.players[2].pos = {700.0f, 200.0f, 0.0f};
    earlyMatch.players[3].pos = {700.0f, 520.0f, 0.0f};

    std::array<PlayerInput, 4> earlyIn{};
    earlyIn[0].shootPressed = true;
    earlyIn[0].shootHeld = true;
    stepMatch(earlyMatch, earlyIn, dt);
    earlyIn[0].shootPressed = false;
    for (int i = 0; i < 10; ++i) {
        stepMatch(earlyMatch, earlyIn, dt);
    }
    earlyIn[0].shootHeld = false;
    const ActionEvents earlyEv = stepMatch(earlyMatch, earlyIn, dt);
    assert(earlyEv.shotLaunched);
    assert(earlyEv.shotTiming == ShotTimingResult::Early);

    bool earlyScored = false;
    for (int i = 0; i < 90; ++i) {
        if (stepMatch(earlyMatch, earlyIn, dt).scored) {
            earlyScored = true;
            break;
        }
    }
    assert(!earlyScored);

    // 3. Holding past maxShotChargeTime auto-releases as Late and misses
    MatchState lateMatch = createDefaultMatch();
    lateMatch.players[0].pos = {960.0f, 360.0f, 0.0f};
    lateMatch.players[0].hasBall = true;
    lateMatch.players[2].pos = {700.0f, 200.0f, 0.0f};
    lateMatch.players[3].pos = {700.0f, 520.0f, 0.0f};

    std::array<PlayerInput, 4> lateIn{};
    lateIn[0].shootPressed = true;
    lateIn[0].shootHeld = true;
    bool lateLaunched = false;
    for (int i = 0; i < 60; ++i) {
        const ActionEvents ev = stepMatch(lateMatch, lateIn, dt);
        lateIn[0].shootPressed = false;
        if (ev.shotLaunched) {
            lateLaunched = true;
            assert(ev.shotTiming == ShotTimingResult::Late);
            break;
        }
    }
    assert(lateLaunched);
}

void testHighFlyingDunkAndGlassShatter() {
    using namespace jam::game;

    const float dt = 1.0f / 60.0f;

    // Turbo baseline dunk shatters the glass backboard
    MatchState match = createDefaultMatch();
    match.players[0].pos = {1080.0f, 440.0f, 0.0f};
    match.players[0].hasBall = true;
    match.players[2].pos = {600.0f, 200.0f, 0.0f};
    match.players[3].pos = {600.0f, 520.0f, 0.0f};

    std::array<PlayerInput, 4> inputs{};
    inputs[0].shootPressed = true;
    inputs[0].shootHeld = true;
    inputs[0].turboHeld = true;
    stepMatch(match, inputs, dt);
    assert(match.players[0].dunkActive);
    assert(match.players[0].dunkWithTurbo);

    inputs[0] = PlayerInput{};
    bool dunked = false;
    bool shattered = false;
    float peakZ = 0.0f;
    for (int i = 0; i < 45; ++i) {
        peakZ = std::max(peakZ, match.players[0].pos.z);
        const ActionEvents ev = stepMatch(match, inputs, dt);
        if (ev.dunked) {
            dunked = true;
            shattered = ev.backboardShattered;
            assert(ev.scored);
            assert(ev.pointsScored == 2);
            assert(ev.scoringTeam == Team::Home);
            break;
        }
    }
    assert(dunked);
    assert(shattered);
    assert(peakZ > 110.0f);
    assert(match.homeScore == 2);
    assert(match.backboardShattered[1]);
    assert(match.rimShakeTimer > 0.0f);
    assert(match.celebrationTimer > 0.0f);
    assert(match.lastScoreWasDunk);

    // Non-turbo dunk scores without shattering glass
    MatchState softMatch = createDefaultMatch();
    softMatch.players[0].pos = {1060.0f, 360.0f, 0.0f};
    softMatch.players[0].hasBall = true;
    softMatch.players[0].turbo = 0.0f;
    std::array<PlayerInput, 4> softIn{};
    softIn[0].shootPressed = true;
    stepMatch(softMatch, softIn, dt);
    assert(softMatch.players[0].dunkActive);
    assert(!softMatch.players[0].dunkWithTurbo);

    softIn[0] = PlayerInput{};
    bool softDunked = false;
    for (int i = 0; i < 45; ++i) {
        const ActionEvents ev = stepMatch(softMatch, softIn, dt);
        if (ev.dunked) {
            softDunked = true;
            assert(!ev.backboardShattered);
            break;
        }
    }
    assert(softDunked);
    assert(!softMatch.backboardShattered[1]);
}

void testAlleyOopLobAndMidAirSlam() {
    using namespace jam::game;

    const float dt = 1.0f / 60.0f;
    MatchState match = createDefaultMatch();
    match.players[0].pos = {820.0f, 360.0f, 0.0f};
    match.players[0].hasBall = true;
    match.players[1].pos = {1040.0f, 310.0f, 0.0f};
    match.players[1].hasBall = false;
    match.players[2].pos = {600.0f, 180.0f, 0.0f};
    match.players[3].pos = {600.0f, 540.0f, 0.0f};

    std::array<PlayerInput, 4> inputs{};
    inputs[0].alleyOopPressed = true;
    const ActionEvents lobEv = stepMatch(match, inputs, dt);
    assert(lobEv.alleyOopLobbed);
    assert(match.alleyOopActive);
    assert(!match.players[0].hasBall);
    assert(match.players[1].vel.z > 0.0f);

    inputs[0] = PlayerInput{};
    bool oopCaught = false;
    bool oopDunked = false;
    for (int i = 0; i < 90; ++i) {
        inputs[1] = computeAiInput(match, 1);
        const ActionEvents ev = stepMatch(match, inputs, dt);
        if (ev.alleyOopCompleted) {
            oopCaught = true;
        }
        if (ev.dunked) {
            oopDunked = true;
            assert(ev.scored);
            assert(ev.pointsScored == 2);
            assert(ev.backboardShattered);
            break;
        }
    }
    assert(oopCaught);
    assert(oopDunked);
    assert(match.homeScore == 2);
    assert(match.lastScoreWasAlleyOop);
    assert(match.backboardShattered[1]);
}

void testOnFireThreeStreakInfiniteTurboAndBoostedContestedShots() {
    using namespace jam::game;

    const float dt = 1.0f / 60.0f;
    MatchState match = createDefaultMatch();

    // 1. Score 3 consecutive buckets with player 0 to ignite "He's On Fire!"
    bool ignited = false;
    for (int bucket = 0; bucket < 3; ++bucket) {
        match.players[0].pos = {960.0f, 360.0f, 0.0f};
        match.players[0].hasBall = true;
        match.players[0].pickupCooldown = 0.0f;
        match.players[2].hasBall = false;
        match.players[2].pos = {650.0f, 180.0f, 0.0f};
        match.players[3].pos = {650.0f, 540.0f, 0.0f};

        std::array<PlayerInput, 4> inputs{};
        inputs[0].shootPressed = true;
        stepMatch(match, inputs, dt);

        inputs[0] = PlayerInput{};
        bool scored = false;
        for (int i = 0; i < 120; ++i) {
            const ActionEvents ev = stepMatch(match, inputs, dt);
            if (ev.ignitedOnFire) {
                ignited = true;
                assert(ev.onFirePlayerId == match.players[0].id);
            }
            if (ev.scored) {
                scored = true;
                break;
            }
        }
        assert(scored);
    }

    assert(ignited);
    assert(match.players[0].consecutiveBuckets == 3);
    assert(match.players[0].onFire);
    assert(match.players[0].turbo == kDefaultMatchConfig.maxTurbo);

    // 2. Infinite turbo while On Fire
    PlayerInput sprint{};
    sprint.moveX = 1.0f;
    sprint.turboHeld = true;
    for (int i = 0; i < 60; ++i) {
        applyPlayerMovement(match.players[0], sprint, dt);
    }
    assert(match.players[0].turboActive);
    assert(match.players[0].turbo == kDefaultMatchConfig.maxTurbo);

    // 3. Contested shot: non-fire player misses contested shot, On-Fire player sinks it
    MatchState coldMatch = createDefaultMatch();
    coldMatch.players[0].pos = {960.0f, 360.0f, 0.0f};
    coldMatch.players[0].hasBall = true;
    coldMatch.players[2].pos = {995.0f, 360.0f, 0.0f}; // within contestRange (76px)
    coldMatch.players[3].pos = {650.0f, 540.0f, 0.0f};
    std::array<PlayerInput, 4> coldIn{};
    coldIn[0].shootPressed = true;
    stepMatch(coldMatch, coldIn, dt);
    coldIn[0] = PlayerInput{};
    bool coldScored = false;
    for (int i = 0; i < 90; ++i) {
        if (stepMatch(coldMatch, coldIn, dt).scored) {
            coldScored = true;
            break;
        }
    }
    assert(!coldScored);

    match.players[0].pos = {960.0f, 360.0f, 0.0f};
    match.players[0].hasBall = true;
    match.players[0].pickupCooldown = 0.0f;
    match.players[2].hasBall = false;
    match.players[2].pos = {995.0f, 360.0f, 0.0f}; // tightly contesting
    match.players[3].pos = {650.0f, 540.0f, 0.0f};
    std::array<PlayerInput, 4> fireIn{};
    fireIn[0].shootPressed = true;
    stepMatch(match, fireIn, dt);
    fireIn[0] = PlayerInput{};
    bool fireScored = false;
    for (int i = 0; i < 90; ++i) {
        if (stepMatch(match, fireIn, dt).scored) {
            fireScored = true;
            break;
        }
    }
    assert(fireScored);

    // 4. Opponent score extinguishes On Fire streak
    match.players[0].hasBall = false;
    match.players[2].hasBall = true;
    match.players[2].pickupCooldown = 0.0f;
    match.players[2].pos = {320.0f, 360.0f, 0.0f};
    match.players[0].pos = {700.0f, 200.0f, 0.0f};
    match.players[1].pos = {700.0f, 520.0f, 0.0f};
    std::array<PlayerInput, 4> awayIn{};
    awayIn[2].shootPressed = true;
    stepMatch(match, awayIn, dt);
    awayIn[2] = PlayerInput{};
    bool awayScored = false;
    for (int i = 0; i < 120; ++i) {
        if (stepMatch(match, awayIn, dt).scored) {
            awayScored = true;
            break;
        }
    }
    assert(awayScored);
    assert(!match.players[0].onFire);
    assert(match.players[0].consecutiveBuckets == 0);
}

void testShotClockTurnoverGoaltendingAndBuzzerBeaterSlowMo() {
    using namespace jam::game;

    const float dt = 1.0f / 60.0f;

    // 1. 24-second shot clock violation turnover
    MatchState scMatch = createDefaultMatch();
    assert(scMatch.shotClock == 24.0f);
    assert(scMatch.possessionTeam == Team::Home);

    std::array<PlayerInput, 4> idle{};
    bool violated = false;
    for (int i = 0; i < 25 * 60; ++i) {
        const ActionEvents ev = stepMatch(scMatch, idle, dt);
        if (ev.shotClockViolation) {
            violated = true;
            break;
        }
    }
    assert(violated);
    assert(scMatch.possessionTeam == Team::Away);
    assert(scMatch.players[2].hasBall);
    assert(scMatch.shotClock == kDefaultMatchConfig.shotClockDuration);
    assert(scMatch.shotClockViolationTimer > 0.0f);

    // 2. Buzzer-beater slow-mo when shot clock expires while shot is in flight
    MatchState bbMatch = createDefaultMatch();
    bbMatch.players[0].pos = {960.0f, 360.0f, 0.0f};
    bbMatch.players[0].hasBall = true;
    bbMatch.players[2].pos = {650.0f, 200.0f, 0.0f};
    bbMatch.players[3].pos = {650.0f, 520.0f, 0.0f};
    bbMatch.shotClock = 0.20f;

    std::array<PlayerInput, 4> bbIn{};
    bbIn[0].shootPressed = true;
    stepMatch(bbMatch, bbIn, dt);
    assert(bbMatch.ball.inFlight);

    bbIn[0] = PlayerInput{};
    bool slowMoTriggered = false;
    bool buzzerScored = false;
    for (int i = 0; i < 240; ++i) {
        const ActionEvents ev = stepMatch(bbMatch, bbIn, dt);
        if (ev.buzzerBeaterSlowMo) {
            slowMoTriggered = true;
            assert(bbMatch.buzzerBeaterActive);
            assert(bbMatch.timeScale == kDefaultMatchConfig.buzzerBeaterSlowMoScale);
        }
        if (ev.scored) {
            buzzerScored = true;
            break;
        }
    }
    assert(slowMoTriggered);
    assert(buzzerScored);
    assert(bbMatch.homeScore == 2);
    assert(!bbMatch.buzzerBeaterActive);
    assert(bbMatch.timeScale == 1.0f);
    assert(bbMatch.shotClock == kDefaultMatchConfig.shotClockDuration);

    // 3. Goaltending Chaos: legal mid-air block on a descending shot
    MatchState gtMatch = createDefaultMatch();
    gtMatch.players[0].hasBall = false;
    gtMatch.players[0].pos = {1120.0f, 360.0f, 42.0f}; // already airborne
    jam::court::launchShot(gtMatch.ball, jam::court::Vec3{900.0f, 360.0f, 48.0f},
                           jam::court::CourtSide::Right, 0.85f);
    gtMatch.ball.pos = {1132.0f, 360.0f, 145.0f};
    gtMatch.ball.vel.z = -95.0f; // descending toward rim

    std::array<PlayerInput, 4> gtIn{};
    gtIn[0].shoveOrBlockPressed = true;
    const ActionEvents gtEv = stepMatch(gtMatch, gtIn, dt);
    assert(gtEv.blocked);
    assert(gtEv.goaltendingBlocked);
    assert(!gtMatch.ball.inFlight);
}

void testCaptainArchetypeDraftAndStatEffects() {
    using namespace jam::game;
    using namespace jam::roguelite;

    // 1. Draft navigation wraps cleanly across all 4 captains
    TournamentRun run{};
    assert(run.phase == RunPhase::Draft);
    assert(run.selectedCaptainSpec().archetype == CaptainArchetype::Skywalker);
    run.moveDraftSelection(1);
    assert(run.selectedCaptainSpec().archetype == CaptainArchetype::Deadeye);
    run.moveDraftSelection(1);
    assert(run.selectedCaptainSpec().archetype == CaptainArchetype::Lockdown);
    run.moveDraftSelection(1);
    assert(run.selectedCaptainSpec().archetype == CaptainArchetype::FloorGeneral);
    run.moveDraftSelection(1);
    assert(run.selectedCaptainSpec().archetype == CaptainArchetype::Skywalker);
    run.moveDraftSelection(-1);
    assert(run.selectedCaptainSpec().archetype == CaptainArchetype::FloorGeneral);

    // 2. Skywalker (Dunker): extended dunk range where default player cannot dunk
    MatchState defaultMatch = createDefaultMatch();
    defaultMatch.players[0].pos = {975.0f, 360.0f, 0.0f}; // dist to right hoop (1156,360) = 181 > 155
    defaultMatch.players[0].hasBall = true;
    assert(!canDunk(defaultMatch.players[0]));

    MatchState skyMatch = createDefaultMatch();
    applyCaptainToPlayer(skyMatch.players[0], CaptainArchetype::Skywalker);
    skyMatch.players[0].pos = {975.0f, 360.0f, 0.0f}; // 181 <= 155 + 48 (203)
    skyMatch.players[0].hasBall = true;
    assert(canDunk(skyMatch.players[0]));

    // 3. Deadeye (3PT): wider green window & reduced miss offset
    PlayerState deadeye{};
    applyCaptainToPlayer(deadeye, CaptainArchetype::Deadeye);
    assert(evaluateShotTiming(0.49f) == ShotTimingResult::Early);
    assert(evaluateShotTimingForPlayer(0.49f, deadeye) == ShotTimingResult::Green);
    assert(deadeye.shotMissScale < 0.5f);

    // 4. Lockdown (Defender): extended steal & shove reach
    MatchState lockMatch = createDefaultMatch();
    applyCaptainToPlayer(lockMatch.players[0], CaptainArchetype::Lockdown);
    lockMatch.players[0].hasBall = false;
    lockMatch.players[0].pos = {700.0f, 360.0f, 0.0f};
    lockMatch.players[2].hasBall = true;
    lockMatch.players[2].pos = {760.0f, 360.0f, 0.0f}; // dist = 60 (> 48 default, <= 66 lockdown)
    assert(executeSteal(lockMatch, 0));
    assert(lockMatch.players[0].hasBall);

    // 5. Floor General (Playmaker): speed boost & extended alley-oop lob range
    MatchState fgMatch = createDefaultMatch();
    applyCaptainToPlayer(fgMatch.players[0], CaptainArchetype::FloorGeneral);
    fgMatch.players[0].pos = {400.0f, 360.0f, 0.0f};
    fgMatch.players[0].hasBall = true;
    fgMatch.players[1].pos = {650.0f, 360.0f, 0.0f}; // dist to hoop = 506 (> 460 default, <= 550 FG)
    assert(executeAlleyOopLob(fgMatch, 0));
    assert(fgMatch.alleyOopActive);
}

void testFourRoundTournamentBracketToMonstarFive() {
    using namespace jam::game;
    using namespace jam::roguelite;

    const float dt = 1.0f / 60.0f;
    TournamentRun run{};
    run.moveDraftSelection(1); // Deadeye
    run.confirmDraft();
    assert(run.phase == RunPhase::PreMatch);
    assert(run.captain == CaptainArchetype::Deadeye);
    assert(run.currentRound == 0);

    // Progress through Rounds 1, 2, 3, and Round 4 (Monstar Five)
    for (int r = 0; r < 4; ++r) {
        assert(run.phase == RunPhase::PreMatch);
        assert(run.currentRound == r);
        const auto& spec = run.currentRoundSpec();
        if (r == 3) {
            assert(spec.isBoss);
            assert(spec.targetScoreToWin == 21);
        } else {
            assert(!spec.isBoss);
        }

        MatchState match{};
        run.startCurrentMatch(match);
        assert(run.phase == RunPhase::Playing);
        assert(match.players[0].greenWindowBonus > 0.0f);
        assert(match.players[2].speedMult == spec.oppSpeedMult);

        // Reach target score to win the round
        match.homeScore = spec.targetScoreToWin;
        std::array<PlayerInput, 4> idle{};
        run.stepTournamentMatch(match, idle, dt);

        if (r < 3) {
            assert(run.phase == RunPhase::RoundVictory);
            assert(run.roundWon[r]);
            run.advanceToNextRound();
            assert(run.phase == RunPhase::RelicDraft);
            assert(run.relicChoices[0] != run.relicChoices[1]);
            assert(run.relicChoices[1] != run.relicChoices[2]);
            assert(run.relicChoices[0] != run.relicChoices[2]);
            run.moveRelicSelection(1);
            const RelicId picked = run.confirmRelicDraft();
            assert(run.hasRelic(picked));
            assert(run.ownedRelicCount() == r + 1);
            assert(run.phase == RunPhase::PreMatch);
        } else {
            assert(run.phase == RunPhase::Championship);
            assert(run.roundWon[3]);
        }
    }

    // Overtime & Elimination check on a fresh run
    TournamentRun otRun{};
    otRun.confirmDraft();
    MatchState otMatch{};
    otRun.startCurrentMatch(otMatch);
    otRun.matchClock = 0.01f;
    otMatch.homeScore = 6;
    otMatch.awayScore = 6;
    std::array<PlayerInput, 4> idle{};
    otRun.stepTournamentMatch(otMatch, idle, dt);
    assert(otRun.overtime);
    assert(otRun.matchClock == 15.0f);
    assert(otRun.phase == RunPhase::Playing);

    otMatch.awayScore = otRun.currentRoundSpec().targetScoreToWin;
    otRun.stepTournamentMatch(otMatch, idle, dt);
    assert(otRun.phase == RunPhase::Eliminated);
    otRun.resetRun();
    assert(otRun.phase == RunPhase::Draft);
}

void testBetweenMatchRelicDraftAndAllFiveRelicEffects() {
    using namespace jam::game;
    using namespace jam::roguelite;

    const float dt = 1.0f / 60.0f;

    // 1. Permanent On Fire: starts On Fire and stays On Fire even after opponent scores
    TournamentRun fireRun{};
    fireRun.confirmDraft();
    fireRun.ownedRelics[static_cast<size_t>(RelicId::PermanentOnFire)] = true;
    MatchState fireMatch{};
    fireRun.startCurrentMatch(fireMatch);
    assert(fireMatch.players[0].permanentOnFire);
    assert(fireMatch.players[0].onFire);
    assert(fireMatch.players[0].turbo == kDefaultMatchConfig.maxTurbo);

    extinguishStreakById(fireMatch, fireMatch.players[0].id);
    assert(fireMatch.players[0].onFire); // Cannot be extinguished

    fireMatch.players[0].hasBall = false;
    fireMatch.players[2].hasBall = true;
    fireMatch.players[2].pos = {320.0f, 360.0f, 0.0f};
    fireMatch.players[0].pos = {700.0f, 200.0f, 0.0f};
    fireMatch.players[1].pos = {700.0f, 520.0f, 0.0f};
    std::array<PlayerInput, 4> awayShot{};
    awayShot[2].shootPressed = true;
    stepMatch(fireMatch, awayShot, dt);
    awayShot[2] = PlayerInput{};
    for (int i = 0; i < 120; ++i) {
        if (stepMatch(fireMatch, awayShot, dt).scored) break;
    }
    assert(fireMatch.players[0].onFire);

    // 2. Double Rim Magnet: 2x rim catch radius rescues an off-target shot
    jam::court::BallState missBall{};
    jam::court::launchShot(missBall, jam::court::Vec3{960.0f, 360.0f, 48.0f},
                           jam::court::CourtSide::Right, 0.90f,
                           jam::court::kDefaultCourt, jam::court::kDefaultPhysics,
                           jam::court::Vec2{0.0f, 21.0f});
    bool defaultScored = false;
    for (int i = 0; i < 120; ++i) {
        if (jam::court::stepBallPhysics(missBall, dt).scored) {
            defaultScored = true;
            break;
        }
    }
    assert(!defaultScored);

    jam::court::BallState magnetBall{};
    jam::court::launchShot(magnetBall, jam::court::Vec3{960.0f, 360.0f, 48.0f},
                           jam::court::CourtSide::Right, 0.90f,
                           jam::court::kDefaultCourt, jam::court::kDefaultPhysics,
                           jam::court::Vec2{0.0f, 21.0f});
    magnetBall.rimMagnetScale = 2.0f;
    bool magnetScored = false;
    for (int i = 0; i < 120; ++i) {
        if (jam::court::stepBallPhysics(magnetBall, dt).scored) {
            magnetScored = true;
            break;
        }
    }
    assert(magnetScored);

    // 3. Turbo Shove: 0 turbo cost and +50% shove impulse
    MatchState baseShoveMatch = createDefaultMatch();
    baseShoveMatch.players[0].hasBall = false;
    baseShoveMatch.players[0].pos = {500.0f, 360.0f, 0.0f};
    baseShoveMatch.players[2].pos = {530.0f, 360.0f, 0.0f};
    std::array<PlayerInput, 4> shoveIn{};
    shoveIn[0].shoveOrBlockPressed = true;
    shoveIn[0].turboHeld = true;
    stepMatch(baseShoveMatch, shoveIn, dt);
    const float baseShoveVx = baseShoveMatch.players[2].vel.x;
    assert(baseShoveMatch.players[0].turbo < 100.0f);

    TournamentRun shoveRun{};
    shoveRun.confirmDraft();
    shoveRun.ownedRelics[static_cast<size_t>(RelicId::TurboShove)] = true;
    MatchState relicShoveMatch{};
    shoveRun.startCurrentMatch(relicShoveMatch);
    relicShoveMatch.players[0].hasBall = false;
    relicShoveMatch.players[0].pos = {500.0f, 360.0f, 0.0f};
    relicShoveMatch.players[2].pos = {530.0f, 360.0f, 0.0f};
    stepMatch(relicShoveMatch, shoveIn, dt);
    assert(relicShoveMatch.players[0].turbo == kDefaultMatchConfig.maxTurbo); // 0 cost
    assert(relicShoveMatch.players[2].vel.x > baseShoveVx * 1.4f);

    // 4. 4-Point Line: deep shot (>395px) scores 4 points when relic is active
    TournamentRun fourRun{};
    fourRun.confirmDraft();
    fourRun.ownedRelics[static_cast<size_t>(RelicId::FourPointLine)] = true;
    MatchState fourMatch{};
    fourRun.startCurrentMatch(fourMatch);
    assert(fourMatch.fourPointLineActive);
    fourMatch.players[0].pos = {700.0f, 360.0f, 0.0f}; // dist to right hoop (1156,360) = 456 >= 395
    fourMatch.players[0].hasBall = true;
    fourMatch.players[2].pos = {500.0f, 180.0f, 0.0f};
    fourMatch.players[3].pos = {500.0f, 540.0f, 0.0f};

    std::array<PlayerInput, 4> fourIn{};
    fourIn[0].shootPressed = true;
    stepMatch(fourMatch, fourIn, dt);
    fourIn[0] = PlayerInput{};
    bool fourScored = false;
    for (int i = 0; i < 120; ++i) {
        const ActionEvents ev = stepMatch(fourMatch, fourIn, dt);
        if (ev.scored) {
            fourScored = true;
            assert(ev.pointsScored == 4);
            break;
        }
    }
    assert(fourScored);
    assert(fourMatch.homeScore == 4);

    // 5. Glass Shatter Stun: shattering glass stuns both opponents for 2.5s
    TournamentRun stunRun{};
    stunRun.confirmDraft();
    stunRun.ownedRelics[static_cast<size_t>(RelicId::GlassShatterStun)] = true;
    MatchState stunMatch{};
    stunRun.startCurrentMatch(stunMatch);
    stunMatch.players[0].pos = {1080.0f, 440.0f, 0.0f};
    stunMatch.players[0].hasBall = true;
    stunMatch.players[2].pos = {600.0f, 200.0f, 0.0f};
    stunMatch.players[3].pos = {600.0f, 520.0f, 0.0f};

    std::array<PlayerInput, 4> dunkIn{};
    dunkIn[0].shootPressed = true;
    dunkIn[0].shootHeld = true;
    dunkIn[0].turboHeld = true;
    stepMatch(stunMatch, dunkIn, dt);
    dunkIn[0] = PlayerInput{};
    bool shatterStunTriggered = false;
    for (int i = 0; i < 45; ++i) {
        const ActionEvents ev = stepMatch(stunMatch, dunkIn, dt);
        if (ev.backboardShattered) {
            assert(ev.glassShatterStunned);
            shatterStunTriggered = true;
            break;
        }
    }
    assert(shatterStunTriggered);
    assert(stunMatch.players[2].stunTimer >= 2.4f);
    assert(stunMatch.players[3].stunTimer >= 2.4f);
}

void testLockerRoomMetaShopAchievementsAndPersistence() {
    using namespace jam::game;
    using namespace jam::meta;
    using namespace jam::roguelite;

    MetaProfile profile{};
    ToastQueue toasts{};
    assert(profile.bucks == 0);
    assert(profile.isCaptainUnlocked(0));
    assert(!profile.isCaptainUnlocked(4));
    assert(!profile.isCaptainUnlocked(5));
    assert(profile.isCourtUnlocked(0));
    assert(!profile.isCourtUnlocked(1));

    // 1. Trigger gameplay achievements & toast notifications
    ActionEvents ev{};
    ev.scored = true;
    ev.scoringTeam = Team::Home;
    ev.pointsScored = 3;
    ev.dunked = false;
    ev.backboardShattered = true;
    ev.ignitedOnFire = true;
    ev.onFirePlayerId = 0;
    profile.recordMatchEvents(ev, &toasts);
    assert(profile.isAchievementUnlocked(AchievementId::FirstBucket));
    assert(profile.isAchievementUnlocked(AchievementId::ShatterKing));
    assert(profile.isAchievementUnlocked(AchievementId::HeIsOnFire));
    assert(toasts.hasActive());

    // Land 5 shoves -> Bully Ball achievement
    for (int i = 0; i < 5; ++i) {
        ActionEvents shoveEv{};
        shoveEv.shoved = true;
        profile.recordMatchEvents(shoveEv, &toasts);
    }
    assert(profile.isAchievementUnlocked(AchievementId::BullyBall));

    profile.recordRelicDrafted(&toasts);
    assert(profile.isAchievementUnlocked(AchievementId::RelicCollector));

    profile.recordChampionship(&toasts);
    assert(profile.isAchievementUnlocked(AchievementId::MonstarSlayer));
    assert(profile.bucks >= 350);

    // Tick toast queue down cleanly
    for (int i = 0; i < 40; ++i) {
        toasts.update(1.0f);
    }
    assert(!toasts.hasActive());

    // 2. Purchase unlockable captain & court in Locker Room Meta-Shop
    const auto& shattererSpec = kCaptains[4];
    assert(profile.purchaseCaptain(4, shattererSpec.unlockCost, shattererSpec.name, &toasts));
    assert(profile.isCaptainUnlocked(4));
    assert(toasts.hasActive());

    assert(profile.purchaseOrSelectCourt(1, &toasts));
    assert(profile.isCourtUnlocked(1));
    assert(profile.selectedCourtIndex == 1);
    assert(profile.activeCourtTheme().id == CourtThemeId::BlacktopNight);

    // Sync unlocked captains into TournamentRun and verify navigation includes Shatterer
    TournamentRun run{};
    run.syncUnlockedCaptains(profile.unlockedCaptains);
    for (int i = 0; i < 4; ++i) {
        run.moveDraftSelection(1);
    }
    assert(run.selectedCaptainSpec().archetype == CaptainArchetype::Shatterer);

    // 3. File save/load persistence round-trip
    const std::string testPath = "test_meta_save_tmp.ini";
    assert(profile.saveToFile(testPath));
    const MetaProfile loaded = MetaProfile::loadFromFile(testPath);
    std::remove(testPath.c_str());

    assert(loaded.bucks == profile.bucks);
    assert(loaded.selectedCourtIndex == 1);
    assert(loaded.isCaptainUnlocked(4));
    assert(!loaded.isCaptainUnlocked(5));
    assert(loaded.isCourtUnlocked(1));
    assert(loaded.isAchievementUnlocked(AchievementId::MonstarSlayer));
    assert(loaded.totalChampionships == 1);
}

void testJsonAchievementStoreRoundTrip() {
    using namespace jam::game;
    using namespace jam::meta;

    MetaProfile profile{};
    ToastQueue toasts{};

    // Trigger first 5 basketball achievements
    ActionEvents bucketAndFire{};
    bucketAndFire.scored = true;
    bucketAndFire.scoringTeam = Team::Home;
    bucketAndFire.pointsScored = 3;
    bucketAndFire.backboardShattered = true;
    bucketAndFire.ignitedOnFire = true;
    bucketAndFire.onFirePlayerId = 0;
    profile.recordMatchEvents(bucketAndFire, &toasts);

    for (int i = 0; i < 5; ++i) {
        ActionEvents shoveEv{};
        shoveEv.shoved = true;
        profile.recordMatchEvents(shoveEv, &toasts);
    }
    profile.recordRelicDrafted(&toasts);

    assert(profile.isAchievementUnlocked(AchievementId::FirstBucket));
    assert(profile.isAchievementUnlocked(AchievementId::ShatterKing));
    assert(profile.isAchievementUnlocked(AchievementId::BullyBall));
    assert(profile.isAchievementUnlocked(AchievementId::HeIsOnFire));
    assert(profile.isAchievementUnlocked(AchievementId::RelicCollector));
    assert(!profile.isAchievementUnlocked(AchievementId::MonstarSlayer));

    const std::string jsonPath = "test_achievements_tmp.json";
    assert(profile.saveToFile(jsonPath));
    const MetaProfile loaded = MetaProfile::loadFromFile(jsonPath);
    std::remove(jsonPath.c_str());

    assert(loaded.bucks == profile.bucks);
    assert(loaded.totalBuckets == 1);
    assert(loaded.totalThreePointers == 1);
    assert(loaded.totalGlassShatters == 1);
    assert(loaded.totalShoves == 5);
    assert(loaded.totalRelicsDrafted == 1);
    assert(loaded.isAchievementUnlocked(AchievementId::FirstBucket));
    assert(loaded.isAchievementUnlocked(AchievementId::ShatterKing));
    assert(loaded.isAchievementUnlocked(AchievementId::BullyBall));
    assert(loaded.isAchievementUnlocked(AchievementId::HeIsOnFire));
    assert(loaded.isAchievementUnlocked(AchievementId::RelicCollector));
    assert(!loaded.isAchievementUnlocked(AchievementId::MonstarSlayer));

    // Verify partial/malformed JSON gracefully preserves defaults and invariants
    const MetaProfile partial = MetaProfile::deserializeJson(
        "{\"bucks\": 120, \"achievements\": {\"first_bucket\": true}}");
    assert(partial.bucks == 120);
    assert(partial.isAchievementUnlocked(AchievementId::FirstBucket));
    assert(!partial.isAchievementUnlocked(AchievementId::ShatterKing));
    assert(partial.isCaptainUnlocked(0));
    assert(partial.isCourtUnlocked(0));
}

void testXboxTvSafeZones() {
    using namespace jam::xbox;

    assert(kTitleSafeZone.x == 64 && kTitleSafeZone.y == 36);
    assert(kTitleSafeZone.w == 1152 && kTitleSafeZone.h == 648);
    assert(isInsideSafeZone(kTitleSafeZone, kActionSafeZone));

    // Scoreboard, round clock, relics strip, and toast box stay within 90% title-safe zone
    assert(isInsideSafeZone({465, 36, 350, 44}));
    assert(isInsideSafeZone(clampToSafeZone({30, 12, 230, 40})));
    assert(isInsideSafeZone(clampToSafeZone({845, 16, 405, 72})));
    assert(isInsideSafeZone(clampToSafeZone({30, 668, 88, 22})));

    const SafeRect clampedTopLeft = clampToSafeZone({0, 0, 200, 50});
    assert(clampedTopLeft.x == 64 && clampedTopLeft.y == 36);
    const SafeRect clampedBottomRight = clampToSafeZone({1200, 700, 200, 50});
    assert(clampedBottomRight.right() == 1216 && clampedBottomRight.bottom() == 684);
}

void testXboxControllerDisconnectAndSuspendResume() {
    using namespace jam::xbox;

    // Keyboard-only session without ever connecting a controller does not trigger disconnect prompt
    ControllerDisconnectGuard guard{};
    assert(!guard.isPaused());
    guard.onControllerDisconnected();
    assert(!guard.isPaused());

    // Connecting and then disconnecting a controller pauses gameplay until reconnected + confirmed
    guard.onControllerConnected();
    assert(!guard.isPaused());
    guard.onControllerDisconnected();
    assert(guard.isPaused());
    assert(!guard.tryDismiss(true, false)); // cannot dismiss without controller or keyboard override
    assert(guard.isPaused());

    guard.onControllerConnected();
    assert(guard.isPaused()); // still waits for player confirm press
    assert(guard.tryDismiss(true, false));
    assert(!guard.isPaused());

    // Suspend / resume lifecycle triggers immediate save and pauses active matches
    SuspendResumeManager lifecycle{};
    assert(!lifecycle.shouldPauseSimulation());
    lifecycle.onWillEnterBackground(true);
    assert(lifecycle.suspended);
    assert(lifecycle.shouldPauseSimulation());
    assert(lifecycle.consumePendingSave());
    assert(!lifecycle.consumePendingSave());

    lifecycle.onDidEnterForeground();
    assert(!lifecycle.suspended);
    assert(lifecycle.shouldPauseSimulation()); // remains paused until user confirms resume
    assert(lifecycle.tryResumeFromPause(true));
    assert(!lifecycle.shouldPauseSimulation());

    lifecycle.onTerminating();
    assert(lifecycle.consumePendingSave());
}

void testXboxCertificationTracker() {
    using namespace jam::xbox;

    CertificationTracker tracker{};
    assert(tracker.totalCount() == 4);
    assert(tracker.completedCount() == 2);
    assert(tracker.readinessPercent() == 50);
    assert(tracker.isXrTcrReady());
    assert(tracker.summaryLine() == "XBOX STORE READINESS: 2/4 (50%)");

    tracker.setStatus(ReadinessPillarId::XboxDevModeSideloading, ReadinessStatus::Complete);
    assert(tracker.completedCount() == 3);
    assert(tracker.readinessPercent() == 75);
}

void testOnFireFlameTrailAndGlassShatterDunk() {
    using namespace jam::game;

    const float dt = 1.0f / 60.0f;
    MatchState match = createDefaultMatch();

    auto countActiveTrail = [](const auto& trail) {
        int count = 0;
        for (const auto& pt : trail) {
            if (pt.active) ++count;
        }
        return count;
    };

    // Cold player moving does not emit flame trail
    PlayerInput moveIn{};
    moveIn.moveX = 1.0f;
    for (int i = 0; i < 15; ++i) {
        applyPlayerMovement(match.players[0], moveIn, dt);
    }
    assert(countActiveTrail(match.players[0].flameTrail) == 0);

    // Ignite player after 3 consecutive buckets
    for (int bucket = 0; bucket < 3; ++bucket) {
        match.players[0].pos = {960.0f, 360.0f, 0.0f};
        match.players[0].hasBall = true;
        match.players[0].pickupCooldown = 0.0f;
        match.players[2].hasBall = false;
        match.players[2].pos = {650.0f, 180.0f, 0.0f};
        match.players[3].pos = {650.0f, 540.0f, 0.0f};

        std::array<PlayerInput, 4> in{};
        in[0].shootPressed = true;
        stepMatch(match, in, dt);
        in[0] = PlayerInput{};
        for (int i = 0; i < 120; ++i) {
            if (stepMatch(match, in, dt).scored) break;
        }
    }
    assert(match.players[0].onFire);

    // Moving while On Fire populates player flameTrail
    for (int i = 0; i < 15; ++i) {
        applyPlayerMovement(match.players[0], moveIn, dt);
    }
    assert(countActiveTrail(match.players[0].flameTrail) >= 3);

    // Shooting while On Fire populates ballFlameTrail during flight
    match.players[0].pos = {960.0f, 360.0f, 0.0f};
    match.players[0].hasBall = true;
    match.players[0].pickupCooldown = 0.0f;
    match.players[2].hasBall = false;
    match.players[2].pos = {650.0f, 180.0f, 0.0f};
    std::array<PlayerInput, 4> shotIn{};
    shotIn[0].shootPressed = true;
    stepMatch(match, shotIn, dt);
    shotIn[0] = PlayerInput{};
    int maxBallTrail = 0;
    for (int i = 0; i < 20; ++i) {
        stepMatch(match, shotIn, dt);
        maxBallTrail = std::max(maxBallTrail, countActiveTrail(match.ballFlameTrail));
    }
    assert(maxBallTrail >= 2);

    // On-Fire dunk without turbo still shatters the glass backboard
    match.players[0].pos = {1080.0f, 440.0f, 0.0f};
    match.players[0].hasBall = true;
    match.players[0].pickupCooldown = 0.0f;
    match.players[0].onFire = true;
    match.players[2].hasBall = false;
    std::array<PlayerInput, 4> dunkIn{};
    dunkIn[0].shootPressed = true;
    dunkIn[0].turboHeld = false;
    stepMatch(match, dunkIn, dt);
    assert(match.players[0].dunkActive);
    assert(!match.players[0].dunkWithTurbo);

    dunkIn[0] = PlayerInput{};
    bool shattered = false;
    for (int i = 0; i < 45; ++i) {
        const ActionEvents ev = stepMatch(match, dunkIn, dt);
        if (ev.dunked) {
            shattered = ev.backboardShattered;
            break;
        }
    }
    assert(shattered);
    assert(match.backboardShattered[1]);

    // Extinguished player's flame trail fades out over time
    extinguishStreakById(match, match.players[0].id);
    assert(!match.players[0].onFire);
    for (int i = 0; i < 30; ++i) {
        applyPlayerMovement(match.players[0], moveIn, dt);
    }
    assert(countActiveTrail(match.players[0].flameTrail) == 0);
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

    testShotTimingMeterEarlyGreenLate();
    testHighFlyingDunkAndGlassShatter();
    testAlleyOopLobAndMidAirSlam();

    testOnFireThreeStreakInfiniteTurboAndBoostedContestedShots();
    testOnFireFlameTrailAndGlassShatterDunk();
    testShotClockTurnoverGoaltendingAndBuzzerBeaterSlowMo();

    testCaptainArchetypeDraftAndStatEffects();
    testFourRoundTournamentBracketToMonstarFive();
    testBetweenMatchRelicDraftAndAllFiveRelicEffects();
    testLockerRoomMetaShopAchievementsAndPersistence();
    testJsonAchievementStoreRoundTrip();
    testXboxTvSafeZones();
    testXboxControllerDisconnectAndSuspendResume();
    testXboxCertificationTracker();
    return 0;
}
