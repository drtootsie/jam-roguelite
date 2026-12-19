#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#if defined(WINAPI_FAMILY) && (WINAPI_FAMILY == WINAPI_FAMILY_APP)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
int SDL_main(int argc, char* argv[]);
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return SDL_WinRTRunApp(SDL_main, nullptr);
}
#endif

#include "court_physics.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {

constexpr float kHeightScale = 0.55f;
constexpr float kPi = 3.14159265358979323846f;

int toInt(float v) noexcept {
    return static_cast<int>(std::lround(v));
}

void drawCircleOutline(SDL_Renderer* renderer, float cx, float cy, float radius, int segments = 48) {
    if (segments < 8 || radius <= 0.0f) return;
    const float step = (2.0f * kPi) / static_cast<float>(segments);
    float prevX = cx + radius;
    float prevY = cy;
    for (int i = 1; i <= segments; ++i) {
        const float angle = step * static_cast<float>(i);
        const float nextX = cx + std::cos(angle) * radius;
        const float nextY = cy + std::sin(angle) * radius;
        SDL_RenderDrawLine(renderer, toInt(prevX), toInt(prevY), toInt(nextX), toInt(nextY));
        prevX = nextX;
        prevY = nextY;
    }
}

void drawFilledCircle(SDL_Renderer* renderer, float cx, float cy, float radius) {
    const int r = toInt(radius);
    const int icx = toInt(cx);
    const int icy = toInt(cy);
    for (int dy = -r; dy <= r; ++dy) {
        const int dx = static_cast<int>(std::sqrt(static_cast<float>(r * r - dy * dy)));
        SDL_RenderDrawLine(renderer, icx - dx, icy + dy, icx + dx, icy + dy);
    }
}

void drawArc(SDL_Renderer* renderer, float cx, float cy, float radius,
             float startAngle, float endAngle, int segments = 40) {
    if (segments < 4 || radius <= 0.0f) return;
    const float step = (endAngle - startAngle) / static_cast<float>(segments);
    float prevX = cx + std::cos(startAngle) * radius;
    float prevY = cy + std::sin(startAngle) * radius;
    for (int i = 1; i <= segments; ++i) {
        const float angle = startAngle + step * static_cast<float>(i);
        const float nextX = cx + std::cos(angle) * radius;
        const float nextY = cy + std::sin(angle) * radius;
        SDL_RenderDrawLine(renderer, toInt(prevX), toInt(prevY), toInt(nextX), toInt(nextY));
        prevX = nextX;
        prevY = nextY;
    }
}

void drawThreePointLine(SDL_Renderer* renderer, const jam::court::CourtSpec& court,
                        jam::court::CourtSide side) {
    const auto& hoop = court.hoop(side);
    const float cornerDx = jam::court::threePtCornerBreakOffset(court);
    const float topY = hoop.center.y - court.threePtCornerHalfSpan;
    const float bottomY = hoop.center.y + court.threePtCornerHalfSpan;
    const float halfAngle = std::atan2(court.threePtCornerHalfSpan, cornerDx);

    if (side == jam::court::CourtSide::Left) {
        const float breakX = hoop.center.x + cornerDx;
        SDL_RenderDrawLine(renderer, toInt(court.bounds.left), toInt(topY), toInt(breakX), toInt(topY));
        SDL_RenderDrawLine(renderer, toInt(court.bounds.left), toInt(bottomY), toInt(breakX), toInt(bottomY));
        drawArc(renderer, hoop.center.x, hoop.center.y, court.threePtRadius, -halfAngle, halfAngle);
    } else {
        const float breakX = hoop.center.x - cornerDx;
        SDL_RenderDrawLine(renderer, toInt(court.bounds.right), toInt(topY), toInt(breakX), toInt(topY));
        SDL_RenderDrawLine(renderer, toInt(court.bounds.right), toInt(bottomY), toInt(breakX), toInt(bottomY));
        drawArc(renderer, hoop.center.x, hoop.center.y, court.threePtRadius,
                kPi - halfAngle, kPi + halfAngle);
    }
}

void drawHardwoodCourt(SDL_Renderer* renderer, const jam::court::CourtSpec& court) {
    // Arena surround
    SDL_SetRenderDrawColor(renderer, 16, 24, 40, 255);
    SDL_RenderClear(renderer);

    // Hardwood floor planks inside court bounds
    const int left = toInt(court.bounds.left);
    const int top = toInt(court.bounds.top);
    const int width = toInt(court.bounds.width());
    const int height = toInt(court.bounds.height());
    constexpr int plankHeight = 20;
    for (int y = top, row = 0; y < top + height; y += plankHeight, ++row) {
        const int h = std::min(plankHeight, top + height - y);
        if (row % 2 == 0) {
            SDL_SetRenderDrawColor(renderer, 198, 148, 90, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 184, 134, 78, 255);
        }
        SDL_Rect plank{left, y, width, h};
        SDL_RenderFillRect(renderer, &plank);

        SDL_SetRenderDrawColor(renderer, 164, 116, 64, 255);
        SDL_RenderDrawLine(renderer, left, y, left + width, y);
    }

    // Paint / Key areas
    SDL_SetRenderDrawColor(renderer, 30, 58, 138, 255);
    SDL_Rect leftKeyRect{
        toInt(court.leftKey.left), toInt(court.leftKey.top),
        toInt(court.leftKey.width()), toInt(court.leftKey.height())
    };
    SDL_Rect rightKeyRect{
        toInt(court.rightKey.left), toInt(court.rightKey.top),
        toInt(court.rightKey.width()), toInt(court.rightKey.height())
    };
    SDL_RenderFillRect(renderer, &leftKeyRect);
    SDL_RenderFillRect(renderer, &rightKeyRect);

    // Crisp court lines
    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    SDL_Rect outerBounds{left, top, width, height};
    SDL_RenderDrawRect(renderer, &outerBounds);
    SDL_RenderDrawRect(renderer, &leftKeyRect);
    SDL_RenderDrawRect(renderer, &rightKeyRect);

    // Half-court line and center circle
    SDL_RenderDrawLine(renderer, toInt(court.center.x), top, toInt(court.center.x), top + height);
    drawCircleOutline(renderer, court.center.x, court.center.y, court.centerCircleRadius, 56);
    drawCircleOutline(renderer, court.center.x, court.center.y, 16.0f, 24);

    // Free-throw circles
    drawCircleOutline(renderer, court.leftKey.right, court.center.y, court.freeThrowCircleRadius, 40);
    drawCircleOutline(renderer, court.rightKey.left, court.center.y, court.freeThrowCircleRadius, 40);

    // 3-Point arcs and corner-3 straightaways
    drawThreePointLine(renderer, court, jam::court::CourtSide::Left);
    drawThreePointLine(renderer, court, jam::court::CourtSide::Right);
}

void drawHoop(SDL_Renderer* renderer, const jam::court::CourtSpec& court,
              jam::court::CourtSide side) {
    const auto& hoop = court.hoop(side);
    const float rimScreenY = hoop.center.y - hoop.center.z * kHeightScale;
    const float boardTopY = hoop.center.y - hoop.backboardHalfWidth * 0.45f - hoop.backboardTopZ * kHeightScale;
    const float boardBottomY = hoop.center.y + hoop.backboardHalfWidth * 0.45f - hoop.backboardBottomZ * kHeightScale;

    // Floor shadow beneath rim
    SDL_SetRenderDrawColor(renderer, 110, 78, 42, 255);
    drawCircleOutline(renderer, hoop.center.x, hoop.center.y, hoop.rimRadius, 24);

    // Stanchion from baseline to backboard
    SDL_SetRenderDrawColor(renderer, 71, 85, 105, 255);
    const float baselineX = (side == jam::court::CourtSide::Left) ? court.bounds.left : court.bounds.right;
    SDL_RenderDrawLine(renderer, toInt(baselineX), toInt(hoop.center.y),
                       toInt(hoop.backboardX), toInt(rimScreenY));

    // Backboard
    const int boardX = toInt(hoop.backboardX) - 3;
    const int boardY = toInt(boardTopY);
    const int boardH = std::max(12, toInt(boardBottomY - boardTopY));
    SDL_Rect boardRect{boardX, boardY, 6, boardH};
    SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
    SDL_RenderFillRect(renderer, &boardRect);
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderDrawRect(renderer, &boardRect);

    // Net lines
    SDL_SetRenderDrawColor(renderer, 241, 245, 249, 255);
    SDL_RenderDrawLine(renderer, toInt(hoop.center.x - hoop.rimRadius + 2.0f), toInt(rimScreenY),
                       toInt(hoop.center.x - hoop.rimRadius * 0.55f), toInt(rimScreenY + 18.0f));
    SDL_RenderDrawLine(renderer, toInt(hoop.center.x + hoop.rimRadius - 2.0f), toInt(rimScreenY),
                       toInt(hoop.center.x + hoop.rimRadius * 0.55f), toInt(rimScreenY + 18.0f));
    SDL_RenderDrawLine(renderer, toInt(hoop.center.x), toInt(rimScreenY + hoop.rimRadius * 0.4f),
                       toInt(hoop.center.x), toInt(rimScreenY + 20.0f));

    // Rim
    SDL_SetRenderDrawColor(renderer, 249, 115, 22, 255);
    drawCircleOutline(renderer, hoop.center.x, rimScreenY, hoop.rimRadius, 28);
    drawCircleOutline(renderer, hoop.center.x, rimScreenY + 1.0f, hoop.rimRadius - 1.0f, 28);
}

void drawDigit(SDL_Renderer* renderer, int digit, int x, int y, int scale) {
    static constexpr uint8_t kFont[10][5] = {
        {0b111, 0b101, 0b101, 0b101, 0b111}, // 0
        {0b010, 0b110, 0b010, 0b010, 0b111}, // 1
        {0b111, 0b001, 0b111, 0b100, 0b111}, // 2
        {0b111, 0b001, 0b111, 0b001, 0b111}, // 3
        {0b101, 0b101, 0b111, 0b001, 0b001}, // 4
        {0b111, 0b100, 0b111, 0b001, 0b111}, // 5
        {0b111, 0b100, 0b111, 0b101, 0b111}, // 6
        {0b111, 0b001, 0b001, 0b001, 0b001}, // 7
        {0b111, 0b101, 0b111, 0b101, 0b111}, // 8
        {0b111, 0b101, 0b111, 0b001, 0b111}  // 9
    };
    if (digit < 0 || digit > 9) return;
    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 3; ++col) {
            if ((kFont[digit][row] >> (2 - col)) & 1) {
                SDL_Rect px{x + col * scale, y + row * scale, scale, scale};
                SDL_RenderFillRect(renderer, &px);
            }
        }
    }
}

void drawScoreHud(SDL_Renderer* renderer, int score, int shotValue, bool madeBasketFlash) {
    // Top-center scoreboard panel
    SDL_Rect panel{540, 12, 200, 38};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderFillRect(renderer, &panel);
    SDL_SetRenderDrawColor(renderer, madeBasketFlash ? 250 : 148,
                           madeBasketFlash ? 204 : 163,
                           madeBasketFlash ? 21 : 184, 255);
    SDL_RenderDrawRect(renderer, &panel);

    // Score digits (up to 3 digits)
    const int hundreds = (score / 100) % 10;
    const int tens = (score / 10) % 10;
    const int ones = score % 10;
    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    if (score >= 100) {
        drawDigit(renderer, hundreds, 572, 19, 4);
    }
    drawDigit(renderer, tens, 592, 19, 4);
    drawDigit(renderer, ones, 612, 19, 4);

    // Shot value badge (2PT vs 3PT indicator)
    SDL_Rect badge{660, 18, 64, 26};
    if (shotValue == 3) {
        SDL_SetRenderDrawColor(renderer, 234, 88, 12, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 37, 99, 235, 255);
    }
    SDL_RenderFillRect(renderer, &badge);
    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    drawDigit(renderer, shotValue, 686, 22, 3);
}

} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;

    SDL_Window* window = SDL_CreateWindow(
        "Jam Roguelite - Arcade Basketball",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) { SDL_Quit(); return 1; }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) { SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(renderer, static_cast<int>(jam::court::kLogicalWidth),
                             static_cast<int>(jam::court::kLogicalHeight));

    SDL_GameController* controller = nullptr;
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) { controller = SDL_GameControllerOpen(i); break; }
    }

    const jam::court::CourtSpec& court = jam::court::kDefaultCourt;
    float px = 320.0f;
    float py = 360.0f;
    float facingX = 1.0f;
    bool hasBall = true;
    float pickupCooldown = 0.0f;
    float dribblePhase = 0.0f;
    int score = 0;
    float scoreFlashTimer = 0.0f;
    bool prevShootHeld = false;

    jam::court::BallState ball{};
    ball.pos = {px + 14.0f, py + 4.0f, 16.0f};

    bool running = true;
    uint64_t last = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (running) {
        uint64_t now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>((now - last) / freq);
        if (dt > 0.05f) dt = 0.05f;
        last = now;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) running = false;
            if (e.type == SDL_CONTROLLERDEVICEADDED && !controller && SDL_IsGameController(e.cdevice.which)) {
                controller = SDL_GameControllerOpen(e.cdevice.which);
            }
            if (e.type == SDL_CONTROLLERDEVICEREMOVED && controller) {
                SDL_Joystick* joy = SDL_GameControllerGetJoystick(controller);
                if (joy && SDL_JoystickInstanceID(joy) == e.cdevice.which) {
                    SDL_GameControllerClose(controller);
                    controller = nullptr;
                }
            }
        }

        const uint8_t* keys = SDL_GetKeyboardState(nullptr);
        float dx = 0.0f;
        float dy = 0.0f;
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) dx -= 1.0f;
        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) dx += 1.0f;
        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) dy -= 1.0f;
        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) dy += 1.0f;
        bool turbo = keys[SDL_SCANCODE_LSHIFT] != 0;
        bool shootHeld = keys[SDL_SCANCODE_SPACE] != 0;

        if (controller) {
            const float ax = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
            const float ay = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
            if (std::fabs(ax) > 0.2f) dx = ax;
            if (std::fabs(ay) > 0.2f) dy = ay;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) dx = -1.0f;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) dx = 1.0f;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_UP)) dy = -1.0f;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) dy = 1.0f;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) turbo = true;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_A)) shootHeld = true;
        }

        const float len = std::hypot(dx, dy);
        if (len > 1.0f) {
            dx /= len;
            dy /= len;
        }
        if (std::fabs(dx) > 0.1f) {
            facingX = (dx > 0.0f) ? 1.0f : -1.0f;
        }

        const float speed = turbo ? 460.0f : 300.0f;
        px += dx * speed * dt;
        py += dy * speed * dt;
        jam::court::clampToCourt(px, py, 18.0f, court);

        const jam::court::CourtSide targetHoop =
            (px >= court.center.x) ? jam::court::CourtSide::Right : jam::court::CourtSide::Left;
        const int currentShotValue = jam::court::shotPointValue(px, py, targetHoop, court);

        const bool shootPressed = shootHeld && !prevShootHeld;
        prevShootHeld = shootHeld;

        if (pickupCooldown > 0.0f) {
            pickupCooldown = std::max(0.0f, pickupCooldown - dt);
        }
        if (scoreFlashTimer > 0.0f) {
            scoreFlashTimer = std::max(0.0f, scoreFlashTimer - dt);
        }

        if (shootPressed && hasBall) {
            hasBall = false;
            pickupCooldown = 0.35f;
            jam::court::launchShot(ball, jam::court::Vec3{px, py, 48.0f}, targetHoop, 0.85f, court);
        }

        if (hasBall) {
            dribblePhase += dt * (len > 0.1f ? 14.0f : 7.0f);
            const float dribbleZ = 10.0f + std::fabs(std::sin(dribblePhase)) * 18.0f;
            ball.pos = {px + facingX * 16.0f, py + 4.0f, dribbleZ};
            ball.vel = {0.0f, 0.0f, 0.0f};
            ball.inFlight = false;
        } else {
            const jam::court::StepResult res = jam::court::stepBallPhysics(ball, dt, court);
            if (res.scored) {
                score += res.pointsScored;
                scoreFlashTimer = 1.25f;
            }
            if (pickupCooldown <= 0.0f && ball.pos.z <= 42.0f &&
                std::hypot(ball.pos.x - px, ball.pos.y - py) < 28.0f) {
                hasBall = true;
                ball.inFlight = false;
                ball.vel = {0.0f, 0.0f, 0.0f};
            }
        }

        // Render hardwood court, lines, and hoops
        drawHardwoodCourt(renderer, court);
        drawHoop(renderer, court, jam::court::CourtSide::Left);
        drawHoop(renderer, court, jam::court::CourtSide::Right);

        // Player shadow + body
        SDL_SetRenderDrawColor(renderer, 96, 68, 38, 255);
        drawFilledCircle(renderer, px, py + 16.0f, 14.0f);

        SDL_Rect playerRect{toInt(px - 16.0f), toInt(py - 28.0f), 32, 42};
        SDL_SetRenderDrawColor(renderer, turbo ? 249 : 56, turbo ? 115 : 189, turbo ? 22 : 248, 255);
        SDL_RenderFillRect(renderer, &playerRect);
        SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
        SDL_RenderDrawRect(renderer, &playerRect);

        // Ball floor shadow (shrinks as ball rises)
        const float shadowRadius = std::max(4.0f, ball.radius - ball.pos.z * 0.03f);
        SDL_SetRenderDrawColor(renderer, 88, 62, 34, 255);
        drawFilledCircle(renderer, ball.pos.x, ball.pos.y, shadowRadius);

        // Ball elevated by 2.5D height
        const float ballScreenY = ball.pos.y - ball.pos.z * kHeightScale;
        SDL_SetRenderDrawColor(renderer, 234, 88, 12, 255);
        drawFilledCircle(renderer, ball.pos.x, ballScreenY, ball.radius);
        SDL_SetRenderDrawColor(renderer, 124, 45, 18, 255);
        drawCircleOutline(renderer, ball.pos.x, ballScreenY, ball.radius, 20);

        drawScoreHud(renderer, score, currentShotValue, scoreFlashTimer > 0.0f);

        SDL_RenderPresent(renderer);
    }

    if (controller) SDL_GameControllerClose(controller);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
