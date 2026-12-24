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
#include "gameplay.hpp"
#include "meta_progression.hpp"
#include "roguelite.hpp"
#include "xbox_cert.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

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

void drawFourPointLine(SDL_Renderer* renderer, const jam::court::CourtSpec& court,
                       jam::court::CourtSide side) {
    const auto& hoop = court.hoop(side);
    const float maxDy = court.center.y - court.bounds.top;
    const float halfAngle = std::asin(std::clamp(maxDy / std::max(1.0f, court.fourPointRadius), 0.0f, 1.0f));
    if (side == jam::court::CourtSide::Left) {
        drawArc(renderer, hoop.center.x, hoop.center.y, court.fourPointRadius, -halfAngle, halfAngle, 48);
    } else {
        drawArc(renderer, hoop.center.x, hoop.center.y, court.fourPointRadius,
                kPi - halfAngle, kPi + halfAngle, 48);
    }
}

void drawHardwoodCourt(SDL_Renderer* renderer, const jam::court::CourtSpec& court,
                       const jam::meta::CourtThemeSpec& theme, bool fourPointActive) {
    // Arena surround
    SDL_SetRenderDrawColor(renderer, theme.surroundR, theme.surroundG, theme.surroundB, 255);
    SDL_RenderClear(renderer);

    // Hardwood / themed floor planks inside court bounds
    const int left = toInt(court.bounds.left);
    const int top = toInt(court.bounds.top);
    const int width = toInt(court.bounds.width());
    const int height = toInt(court.bounds.height());
    constexpr int plankHeight = 20;
    for (int y = top, row = 0; y < top + height; y += plankHeight, ++row) {
        const int h = std::min(plankHeight, top + height - y);
        if (row % 2 == 0) {
            SDL_SetRenderDrawColor(renderer, theme.plankEvenR, theme.plankEvenG, theme.plankEvenB, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, theme.plankOddR, theme.plankOddG, theme.plankOddB, 255);
        }
        SDL_Rect plank{left, y, width, h};
        SDL_RenderFillRect(renderer, &plank);

        SDL_SetRenderDrawColor(renderer, theme.plankLineR, theme.plankLineG, theme.plankLineB, 255);
        SDL_RenderDrawLine(renderer, left, y, left + width, y);
    }

    // Paint / Key areas
    SDL_SetRenderDrawColor(renderer, theme.keyR, theme.keyG, theme.keyB, 255);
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
    SDL_SetRenderDrawColor(renderer, theme.lineR, theme.lineG, theme.lineB, 255);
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

    // Optional 4-Point Line relic arc
    if (fourPointActive || court.fourPointLineEnabled) {
        SDL_SetRenderDrawColor(renderer, 192, 132, 252, 255);
        drawFourPointLine(renderer, court, jam::court::CourtSide::Left);
        drawFourPointLine(renderer, court, jam::court::CourtSide::Right);
    }
}

void drawHoop(SDL_Renderer* renderer, const jam::court::CourtSpec& court,
              jam::court::CourtSide side, bool shattered, float rimShakeOffset, float shatterTimer) {
    const auto& hoop = court.hoop(side);
    const float rimScreenY = hoop.center.y - hoop.center.z * kHeightScale + rimShakeOffset;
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

    // Backboard (intact or shattered glass)
    const int boardX = toInt(hoop.backboardX) - 3;
    const int boardY = toInt(boardTopY);
    const int boardH = std::max(12, toInt(boardBottomY - boardTopY));
    SDL_Rect boardRect{boardX, boardY, 6, boardH};
    if (!shattered) {
        SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
        SDL_RenderFillRect(renderer, &boardRect);
        SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
        SDL_RenderDrawRect(renderer, &boardRect);
    } else {
        // Shattered frame + jagged cracks + falling glass shards
        SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
        SDL_RenderDrawRect(renderer, &boardRect);
        SDL_SetRenderDrawColor(renderer, 224, 242, 254, 255);
        SDL_RenderDrawLine(renderer, boardX, boardY + 4, boardX + 6, boardY + boardH / 2);
        SDL_RenderDrawLine(renderer, boardX + 6, boardY + boardH / 2, boardX, boardY + boardH - 4);
        const float elapsed = std::max(0.0f, jam::game::kDefaultMatchConfig.shatterDuration - shatterTimer);
        for (int s = 0; s < 14; ++s) {
            const float dirX = (side == jam::court::CourtSide::Right) ? -1.0f : 1.0f;
            const float sx = hoop.backboardX + dirX * (6.0f + static_cast<float>((s * 17) % 38)) +
                             static_cast<float>((s % 3) - 1) * elapsed * 28.0f;
            const float sy = boardTopY + static_cast<float>((s * 9) % boardH) +
                             elapsed * (60.0f + static_cast<float>(s * 8));
            if (s % 2 == 0) {
                SDL_SetRenderDrawColor(renderer, 186, 230, 253, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 240, 249, 255, 255);
            }
            const int sz = (s % 3 == 0) ? 5 : 4;
            SDL_Rect shard{toInt(sx), toInt(sy), sz, sz};
            SDL_RenderFillRect(renderer, &shard);
        }
    }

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

void drawScoreHud(SDL_Renderer* renderer, int homeScore, int awayScore,
                  int shotValue, float turboPct, bool madeBasketFlash,
                  float shotClock, bool shotClockViolationFlash, bool buzzerBeaterSlowMo,
                  bool humanOnFire = false) {
    // Top-center scoreboard panel (inside 10-foot TV 90% title-safe zone: y >= 36)
    constexpr int kHudY = jam::xbox::kTitleSafeZone.y;
    SDL_Rect panel{465, kHudY, 350, 44};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderFillRect(renderer, &panel);
    if (buzzerBeaterSlowMo) {
        SDL_SetRenderDrawColor(renderer, 251, 146, 60, 255);
    } else if (shotClockViolationFlash) {
        SDL_SetRenderDrawColor(renderer, 239, 68, 68, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, madeBasketFlash ? 250 : 148,
                               madeBasketFlash ? 204 : 163,
                               madeBasketFlash ? 21 : 184, 255);
    }
    SDL_RenderDrawRect(renderer, &panel);

    // Home team indicator + score
    SDL_Rect homeTag{475, kHudY + 8, 10, 26};
    SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
    SDL_RenderFillRect(renderer, &homeTag);

    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    drawDigit(renderer, (homeScore / 10) % 10, 495, kHudY + 11, 4);
    drawDigit(renderer, homeScore % 10, 513, kHudY + 11, 4);

    // Divider dash
    SDL_Rect dash{539, kHudY + 20, 10, 4};
    SDL_RenderFillRect(renderer, &dash);

    // Away score + indicator
    drawDigit(renderer, (awayScore / 10) % 10, 559, kHudY + 11, 4);
    drawDigit(renderer, awayScore % 10, 577, kHudY + 11, 4);

    SDL_Rect awayTag{601, kHudY + 8, 10, 26};
    SDL_SetRenderDrawColor(renderer, 239, 68, 68, 255);
    SDL_RenderFillRect(renderer, &awayTag);

    // 24-second shot clock box
    const int scSeconds = std::clamp(static_cast<int>(std::ceil(shotClock)), 0, 24);
    SDL_Rect scBox{621, kHudY + 8, 44, 26};
    SDL_SetRenderDrawColor(renderer, (scSeconds <= 5 || shotClockViolationFlash) ? 127 : 30,
                           (scSeconds <= 5 || shotClockViolationFlash) ? 29 : 41,
                           (scSeconds <= 5 || shotClockViolationFlash) ? 29 : 59, 255);
    SDL_RenderFillRect(renderer, &scBox);
    SDL_SetRenderDrawColor(renderer, (scSeconds <= 5 || shotClockViolationFlash) ? 248 : 250,
                           (scSeconds <= 5 || shotClockViolationFlash) ? 113 : 204,
                           (scSeconds <= 5 || shotClockViolationFlash) ? 113 : 21, 255);
    drawDigit(renderer, (scSeconds / 10) % 10, 629, kHudY + 13, 3);
    drawDigit(renderer, scSeconds % 10, 645, kHudY + 13, 3);

    // Shot value badge (2PT vs 3PT vs 4PT indicator)
    SDL_Rect badge{675, kHudY + 8, 42, 26};
    if (shotValue == 4) {
        SDL_SetRenderDrawColor(renderer, 168, 85, 247, 255);
    } else if (shotValue == 3) {
        SDL_SetRenderDrawColor(renderer, 234, 88, 12, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 37, 99, 235, 255);
    }
    SDL_RenderFillRect(renderer, &badge);
    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    drawDigit(renderer, shotValue, 691, kHudY + 13, 3);

    // Turbo stamina bar (blazing gold/orange when On Fire)
    SDL_Rect turboBg{729, kHudY + 12, 74, 18};
    SDL_SetRenderDrawColor(renderer, humanOnFire ? 124 : 30, humanOnFire ? 45 : 41, humanOnFire ? 18 : 59, 255);
    SDL_RenderFillRect(renderer, &turboBg);
    const int fillW = toInt(70.0f * std::clamp(turboPct, 0.0f, 1.0f));
    if (fillW > 0) {
        SDL_Rect turboFill{731, kHudY + 14, fillW, 14};
        if (humanOnFire) {
            SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, turboPct > 0.25f ? 249 : 239,
                                   turboPct > 0.25f ? 115 : 68,
                                   turboPct > 0.25f ? 22 : 68, 255);
        }
        SDL_RenderFillRect(renderer, &turboFill);
    }
    SDL_SetRenderDrawColor(renderer, humanOnFire ? 249 : 148, humanOnFire ? 115 : 163, humanOnFire ? 22 : 184, 255);
    SDL_RenderDrawRect(renderer, &turboBg);
}

template <size_t N>
void drawFlameTrail(SDL_Renderer* renderer,
                    const std::array<jam::game::PlayerState::FlameTrailPoint, N>& trail,
                    float baseRadius) {
    for (int i = static_cast<int>(N) - 1; i >= 0; --i) {
        const auto& pt = trail[static_cast<size_t>(i)];
        if (!pt.active || pt.maxAge <= 0.0f) continue;
        const float life = std::clamp(1.0f - (pt.age / pt.maxAge), 0.0f, 1.0f);
        if (life <= 0.02f) continue;
        const float sx = pt.pos.x;
        const float sy = pt.pos.y - pt.pos.z * kHeightScale;
        const float outerR = std::max(2.0f, baseRadius * life);
        const float innerR = std::max(1.0f, outerR * 0.55f);
        SDL_SetRenderDrawColor(renderer, 239, 68, 68, 255);
        drawFilledCircle(renderer, sx, sy, outerR);
        SDL_SetRenderDrawColor(renderer, 249, 115, 22, 255);
        drawFilledCircle(renderer, sx, sy - outerR * 0.15f, outerR * 0.78f);
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        drawFilledCircle(renderer, sx, sy - outerR * 0.25f, innerR);
    }
}

void drawPlayer(SDL_Renderer* renderer, const jam::game::PlayerState& p) {
    // Floor shadow
    SDL_SetRenderDrawColor(renderer, 96, 68, 38, 255);
    drawFilledCircle(renderer, p.pos.x, p.pos.y + 16.0f, 14.0f);

    // Human player ring under feet
    if (p.isHuman) {
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        drawCircleOutline(renderer, p.pos.x, p.pos.y + 16.0f, 19.0f, 24);
    }

    // "He's On Fire!" blazing aura
    if (p.onFire) {
        SDL_SetRenderDrawColor(renderer, 249, 115, 22, 255);
        drawCircleOutline(renderer, p.pos.x, p.pos.y + 16.0f, 24.0f, 28);
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        drawCircleOutline(renderer, p.pos.x, p.pos.y + 16.0f, 27.0f, 28);
    }

    // Steal / Shove action ring
    if (p.stealAnimTimer > 0.0f) {
        SDL_SetRenderDrawColor(renderer, 34, 211, 238, 255);
        drawCircleOutline(renderer, p.pos.x, p.pos.y, 32.0f, 24);
    } else if (p.shoveAnimTimer > 0.0f) {
        SDL_SetRenderDrawColor(renderer, 251, 146, 60, 255);
        drawCircleOutline(renderer, p.pos.x, p.pos.y, 36.0f, 24);
    }

    const float liftY = p.pos.z * kHeightScale;
    SDL_Rect body{toInt(p.pos.x - 16.0f), toInt(p.pos.y - 28.0f - liftY), 32, 42};
    if (p.stunTimer > 0.0f) {
        SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
    } else if (p.turboActive) {
        SDL_SetRenderDrawColor(renderer, 249, 115, 22, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, p.jerseyR, p.jerseyG, p.jerseyB, 255);
    }
    SDL_RenderFillRect(renderer, &body);
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderDrawRect(renderer, &body);
}

void drawShotTimingMeter(SDL_Renderer* renderer, const jam::game::PlayerState& p) {
    if (!p.shotCharging && p.shotFeedbackTimer <= 0.0f) return;

    const auto& cfg = jam::game::kDefaultMatchConfig;
    const float liftY = p.pos.z * kHeightScale;
    const int barW = 54;
    const int barH = 9;
    const int barX = toInt(p.pos.x - barW * 0.5f);
    const int barY = toInt(p.pos.y - 44.0f - liftY);

    SDL_Rect bg{barX, barY, barW, barH};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderFillRect(renderer, &bg);

    // Green sweet-spot zone
    const int greenX = barX + toInt(cfg.greenWindowMin * static_cast<float>(barW));
    const int greenW = std::max(4, toInt((cfg.greenWindowMax - cfg.greenWindowMin) * static_cast<float>(barW)));
    SDL_Rect greenZone{greenX, barY + 1, greenW, barH - 2};
    SDL_SetRenderDrawColor(renderer, 34, 197, 94, 255);
    SDL_RenderFillRect(renderer, &greenZone);

    const float meter = p.shotCharging
                            ? std::clamp(p.shotChargeTime / std::max(0.01f, cfg.maxShotChargeTime), 0.0f, 1.0f)
                            : p.lastShotMeter;
    const int fillW = toInt(meter * static_cast<float>(barW - 2));
    if (fillW > 0) {
        SDL_Rect fill{barX + 1, barY + 2, fillW, barH - 4};
        if (p.shotCharging) {
            SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        } else if (p.lastShotTiming == jam::game::ShotTimingResult::Green) {
            SDL_SetRenderDrawColor(renderer, 74, 222, 128, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 239, 68, 68, 255);
        }
        SDL_RenderFillRect(renderer, &fill);
    }

    SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
    SDL_RenderDrawRect(renderer, &bg);
}

// 3x5 bitmap pixel font (row-major 15 bits: bit 14 = top-left, bit 0 = bottom-right)
constexpr uint16_t glyphBits(char c) noexcept {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    switch (c) {
        case 'A': return 0b010101111101101;
        case 'B': return 0b110101110101110;
        case 'C': return 0b011100100100011;
        case 'D': return 0b110101101101110;
        case 'E': return 0b111100110100111;
        case 'F': return 0b111100110100100;
        case 'G': return 0b011100101101011;
        case 'H': return 0b101101111101101;
        case 'I': return 0b111010010010111;
        case 'J': return 0b001001001101010;
        case 'K': return 0b101101110101101;
        case 'L': return 0b100100100100111;
        case 'M': return 0b101111111101101;
        case 'N': return 0b101111111111101;
        case 'O': return 0b010101101101010;
        case 'P': return 0b110101110100100;
        case 'Q': return 0b010101101111011;
        case 'R': return 0b110101110101101;
        case 'S': return 0b011100010001110;
        case 'T': return 0b111010010010010;
        case 'U': return 0b101101101101111;
        case 'V': return 0b101101101101010;
        case 'W': return 0b101101111111101;
        case 'X': return 0b101101010101101;
        case 'Y': return 0b101101010010010;
        case 'Z': return 0b111001010100111;
        case '0': return 0b111101101101111;
        case '1': return 0b010110010010111;
        case '2': return 0b111001111100111;
        case '3': return 0b111001111001111;
        case '4': return 0b101101111001001;
        case '5': return 0b111100111001111;
        case '6': return 0b111100111101111;
        case '7': return 0b111001001010010;
        case '8': return 0b111101111101111;
        case '9': return 0b111101111001111;
        case ':': return 0b000010000010000;
        case '-': return 0b000000111000000;
        case '+': return 0b000010111010000;
        case '/': return 0b001001010100100;
        case '.': return 0b000000000000010;
        case '!': return 0b010010010000010;
        case '%': return 0b101001010100101;
        case '|': return 0b010010010010010;
        case '(': return 0b001010010010001;
        case ')': return 0b100010010010100;
        case '[': return 0b110100100100110;
        case ']': return 0b011001001001011;
        case '$': return 0b011110010011110;
        case ',': return 0b000000000010100;
        case '\'': return 0b010010000000000;
        case '&': return 0b010101010101011;
        default:  return 0;
    }
}

void drawText(SDL_Renderer* renderer, const char* text, int x, int y, int scale) {
    if (!text) return;
    int cursorX = x;
    for (size_t i = 0; text[i] != '\0'; ++i) {
        const uint16_t bits = glyphBits(text[i]);
        if (bits != 0) {
            for (int row = 0; row < 5; ++row) {
                for (int col = 0; col < 3; ++col) {
                    const int bitIdx = 14 - (row * 3 + col);
                    if ((bits >> bitIdx) & 1) {
                        SDL_Rect px{cursorX + col * scale, y + row * scale, scale, scale};
                        SDL_RenderFillRect(renderer, &px);
                    }
                }
            }
        }
        cursorX += 4 * scale;
    }
}

void drawTextCentered(SDL_Renderer* renderer, const char* text, int centerX, int y, int scale) {
    if (!text) return;
    const int len = static_cast<int>(std::strlen(text));
    if (len == 0) return;
    const int totalW = (len * 4 - 1) * scale;
    drawText(renderer, text, centerX - totalW / 2, y, scale);
}

void drawRoundClockHud(SDL_Renderer* renderer, const jam::roguelite::TournamentRun& run) {
    const auto& round = run.currentRoundSpec();
    const jam::xbox::SafeRect safePanel = jam::xbox::clampToSafeZone({64, 36, 230, 40});
    SDL_Rect panel{safePanel.x, safePanel.y, safePanel.w, safePanel.h};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderFillRect(renderer, &panel);
    SDL_SetRenderDrawColor(renderer, round.isBoss ? 192 : 148, round.isBoss ? 38 : 163,
                           round.isBoss ? 211 : 184, 255);
    SDL_RenderDrawRect(renderer, &panel);

    char buf[48]{};
    const int secs = std::max(0, static_cast<int>(std::ceil(run.matchClock)));
    std::snprintf(buf, sizeof(buf), "%s  %dS  TO %d",
                  round.isBoss ? "BOSS" : (round.roundNumber == 1 ? "R1" : (round.roundNumber == 2 ? "R2" : "R3")),
                  secs, round.targetScoreToWin);
    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    drawText(renderer, buf, panel.x + 12, panel.y + 12, 3);
}

void drawActiveRelicsStrip(SDL_Renderer* renderer, const jam::roguelite::TournamentRun& run, int y) {
    if (run.ownedRelicCount() <= 0) return;
    const int safeY = jam::xbox::clampToSafeZone({jam::xbox::kTitleSafeZone.x, y, 88, 22}).y;
    int x = jam::xbox::kTitleSafeZone.x;
    SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
    drawText(renderer, "RELICS:", x, safeY + 6, 2);
    x += 66;
    for (int i = 0; i < static_cast<int>(jam::roguelite::kRelics.size()); ++i) {
        if (!run.ownedRelics[static_cast<size_t>(i)]) continue;
        const auto& relic = jam::roguelite::kRelics[static_cast<size_t>(i)];
        SDL_Rect pill{x, safeY, 88, 22};
        SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
        SDL_RenderFillRect(renderer, &pill);
        SDL_SetRenderDrawColor(renderer, relic.r, relic.g, relic.b, 255);
        SDL_RenderDrawRect(renderer, &pill);
        drawTextCentered(renderer, relic.shortTag, x + 44, safeY + 6, 2);
        x += 96;
    }
}

void drawToastPopups(SDL_Renderer* renderer, const jam::meta::ToastQueue& toasts) {
    const jam::meta::ToastNotification* toast = toasts.active();
    if (!toast) return;

    const jam::xbox::SafeRect safeBox = jam::xbox::clampToSafeZone({811, 36, 405, 72});
    SDL_Rect box{safeBox.x, safeBox.y, safeBox.w, safeBox.h};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderFillRect(renderer, &box);
    SDL_SetRenderDrawColor(renderer, toast->r, toast->g, toast->b, 255);
    SDL_RenderDrawRect(renderer, &box);
    SDL_Rect inner{box.x + 2, box.y + 2, box.w - 4, box.h - 4};
    SDL_RenderDrawRect(renderer, &inner);

    SDL_Rect badge{box.x + 12, box.y + 14, 10, 44};
    SDL_RenderFillRect(renderer, &badge);

    drawText(renderer, toast->title.c_str(), box.x + 32, box.y + 14, 3);
    SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
    drawText(renderer, toast->subtitle.c_str(), box.x + 32, box.y + 42, 2);
}

void drawXboxPauseOverlay(SDL_Renderer* renderer, const char* title, const char* subtitle, bool warningAccent) {
    const jam::xbox::SafeRect safeBox = jam::xbox::clampToSafeZone({240, 250, 800, 220});
    SDL_Rect box{safeBox.x, safeBox.y, safeBox.w, safeBox.h};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderFillRect(renderer, &box);
    SDL_SetRenderDrawColor(renderer, warningAccent ? 239 : 56, warningAccent ? 68 : 189,
                           warningAccent ? 68 : 248, 255);
    SDL_RenderDrawRect(renderer, &box);
    SDL_Rect inner{box.x + 3, box.y + 3, box.w - 6, box.h - 6};
    SDL_RenderDrawRect(renderer, &inner);

    drawTextCentered(renderer, title, 640, box.y + 52, 4);
    SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
    drawTextCentered(renderer, subtitle, 640, box.y + 126, 2);
}

void drawCaptainDraftScreen(SDL_Renderer* renderer, const jam::roguelite::TournamentRun& run,
                            const jam::meta::MetaProfile& profile) {
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
    drawTextCentered(renderer, "JAM ROGUELITE", 640, 28, 5);
    SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
    drawTextCentered(renderer, "DRAFT YOUR CAPTAIN", 640, 76, 3);

    char bucksBuf[48]{};
    std::snprintf(bucksBuf, sizeof(bucksBuf), "BUCKS: $%d", profile.bucks);
    SDL_SetRenderDrawColor(renderer, 74, 222, 128, 255);
    drawText(renderer, bucksBuf, 1030, 32, 3);

    char courtBuf[64]{};
    std::snprintf(courtBuf, sizeof(courtBuf), "COURT: %s", profile.activeCourtTheme().name);
    SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
    drawText(renderer, courtBuf, 36, 36, 2);

    const int cols = 3;
    const int cardW = 350;
    const int cardH = 220;
    const int gapX = 32;
    const int gapY = 26;
    const int startX = 640 - (cols * cardW + (cols - 1) * gapX) / 2;
    const int startY = 128;

    for (int i = 0; i < static_cast<int>(jam::roguelite::kCaptains.size()); ++i) {
        const auto& cap = jam::roguelite::kCaptains[static_cast<size_t>(i)];
        const bool unlocked = run.unlockedCaptains[static_cast<size_t>(i)];
        const bool selected = (i == run.selectedCaptainIndex);
        const int row = i / cols;
        const int col = i % cols;
        const int x = startX + col * (cardW + gapX);
        const int y = startY + row * (cardH + gapY);

        SDL_Rect card{x, y, cardW, cardH};
        SDL_SetRenderDrawColor(renderer, selected ? 30 : 20, selected ? 41 : 29, selected ? 59 : 46, 255);
        SDL_RenderFillRect(renderer, &card);
        if (selected) {
            SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        } else if (unlocked) {
            SDL_SetRenderDrawColor(renderer, 71, 85, 105, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 51, 65, 85, 255);
        }
        SDL_RenderDrawRect(renderer, &card);
        if (selected) {
            SDL_Rect inner{x + 2, y + 2, cardW - 4, cardH - 4};
            SDL_RenderDrawRect(renderer, &inner);
        }

        // Jersey swatch
        SDL_Rect jersey{x + 24, y + 28, 48, 58};
        if (unlocked) {
            SDL_SetRenderDrawColor(renderer, cap.jerseyR, cap.jerseyG, cap.jerseyB, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 71, 85, 105, 255);
        }
        SDL_RenderFillRect(renderer, &jersey);
        SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
        SDL_RenderDrawRect(renderer, &jersey);

        SDL_SetRenderDrawColor(renderer, unlocked ? 248 : 148, unlocked ? 250 : 163, unlocked ? 252 : 184, 255);
        drawText(renderer, cap.name, x + 90, y + 32, 3);

        SDL_SetRenderDrawColor(renderer, cap.jerseyR, cap.jerseyG, cap.jerseyB, 255);
        drawText(renderer, cap.role, x + 90, y + 66, 2);

        SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
        drawTextCentered(renderer, cap.perkSummary, x + cardW / 2, y + 124, 2);

        if (!unlocked) {
            char lockBuf[48]{};
            std::snprintf(lockBuf, sizeof(lockBuf), "LOCKED ($%d IN SHOP)", cap.unlockCost);
            SDL_SetRenderDrawColor(renderer, 248, 113, 113, 255);
            drawTextCentered(renderer, lockBuf, x + cardW / 2, y + 174, 2);
        } else if (selected) {
            SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
            drawTextCentered(renderer, "SELECTED", x + cardW / 2, y + 172, 3);
        }
    }

    SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
    drawTextCentered(renderer, "D-PAD/STICK: CHOOSE  |  A/START: CONFIRM  |  Y: LOCKER ROOM", 640, 646, 3);
}

void drawRelicDraftScreen(SDL_Renderer* renderer, const jam::roguelite::TournamentRun& run) {
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
    drawTextCentered(renderer, "BETWEEN-MATCH RELIC DRAFT", 640, 44, 5);

    char subBuf[64]{};
    std::snprintf(subBuf, sizeof(subBuf), "ROUND %d CLEAR - PICK 1 OF 3 RELICS", run.currentRound + 1);
    SDL_SetRenderDrawColor(renderer, 74, 222, 128, 255);
    drawTextCentered(renderer, subBuf, 640, 106, 3);

    const int cardW = 340;
    const int cardH = 330;
    const int gap = 42;
    const int startX = 640 - (3 * cardW + 2 * gap) / 2;
    const int y = 175;

    for (int i = 0; i < 3; ++i) {
        const auto& relic = jam::roguelite::getRelicSpec(run.relicChoices[static_cast<size_t>(i)]);
        const bool selected = (i == run.selectedRelicIndex);
        const int x = startX + i * (cardW + gap);

        SDL_Rect card{x, y, cardW, cardH};
        SDL_SetRenderDrawColor(renderer, selected ? 30 : 20, selected ? 41 : 29, selected ? 59 : 46, 255);
        SDL_RenderFillRect(renderer, &card);
        SDL_SetRenderDrawColor(renderer, selected ? 250 : relic.r, selected ? 204 : relic.g, selected ? 21 : relic.b, 255);
        SDL_RenderDrawRect(renderer, &card);
        if (selected) {
            SDL_Rect inner{x + 2, y + 2, cardW - 4, cardH - 4};
            SDL_RenderDrawRect(renderer, &inner);
        }

        SDL_Rect banner{x + 24, y + 26, cardW - 48, 46};
        SDL_SetRenderDrawColor(renderer, relic.r, relic.g, relic.b, 255);
        SDL_RenderFillRect(renderer, &banner);
        SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
        drawTextCentered(renderer, relic.shortTag, x + cardW / 2, y + 40, 3);

        SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
        drawTextCentered(renderer, relic.name, x + cardW / 2, y + 114, 3);

        SDL_SetRenderDrawColor(renderer, 203, 213, 225, 255);
        drawTextCentered(renderer, relic.description, x + cardW / 2, y + 188, 2);

        if (selected) {
            SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
            drawTextCentered(renderer, "SELECTED", x + cardW / 2, y + 268, 3);
        }
    }

    SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
    drawTextCentered(renderer, "D-PAD/STICK: CHOOSE RELIC  |  A/START: EQUIP & CONTINUE", 640, 578, 3);
}

void drawLockerRoomScreen(SDL_Renderer* renderer, const jam::meta::MetaProfile& profile,
                          int activeTab, int cursorIdx) {
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
    drawTextCentered(renderer, "LOCKER ROOM META-SHOP", 640, 32, 5);

    char bucksBuf[48]{};
    std::snprintf(bucksBuf, sizeof(bucksBuf), "JAM BUCKS: $%d", profile.bucks);
    SDL_SetRenderDrawColor(renderer, 74, 222, 128, 255);
    drawText(renderer, bucksBuf, 980, 42, 3);

    // 3 Tabs: CAPTAINS | COURTS | ACHIEVEMENTS
    static constexpr const char* kTabNames[3] = {"CAPTAINS", "COURTS", "ACHIEVEMENTS"};
    const int tabW = 280;
    const int tabGap = 30;
    const int tabStartX = 640 - (3 * tabW + 2 * tabGap) / 2;
    for (int t = 0; t < 3; ++t) {
        const bool isActive = (t == activeTab);
        SDL_Rect tab{tabStartX + t * (tabW + tabGap), 96, tabW, 42};
        SDL_SetRenderDrawColor(renderer, isActive ? 30 : 20, isActive ? 41 : 29, isActive ? 59 : 46, 255);
        SDL_RenderFillRect(renderer, &tab);
        SDL_SetRenderDrawColor(renderer, isActive ? 250 : 71, isActive ? 204 : 85, isActive ? 21 : 105, 255);
        SDL_RenderDrawRect(renderer, &tab);
        drawTextCentered(renderer, kTabNames[t], tab.x + tabW / 2, tab.y + 13, 3);
    }

    const int listX = 140;
    const int listW = 1000;
    if (activeTab == 0) {
        for (int i = 0; i < static_cast<int>(jam::roguelite::kCaptains.size()); ++i) {
            const auto& cap = jam::roguelite::kCaptains[static_cast<size_t>(i)];
            const bool unlocked = profile.isCaptainUnlocked(i);
            const bool selected = (i == cursorIdx);
            const int y = 162 + i * 74;
            SDL_Rect row{listX, y, listW, 62};
            SDL_SetRenderDrawColor(renderer, selected ? 30 : 20, selected ? 41 : 29, selected ? 59 : 46, 255);
            SDL_RenderFillRect(renderer, &row);
            SDL_SetRenderDrawColor(renderer, selected ? 250 : 71, selected ? 204 : 85, selected ? 21 : 105, 255);
            SDL_RenderDrawRect(renderer, &row);

            SDL_Rect swatch{listX + 16, y + 13, 28, 36};
            SDL_SetRenderDrawColor(renderer, cap.jerseyR, cap.jerseyG, cap.jerseyB, 255);
            SDL_RenderFillRect(renderer, &swatch);

            SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
            drawText(renderer, cap.name, listX + 62, y + 14, 3);
            SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
            drawText(renderer, cap.perkSummary, listX + 62, y + 40, 2);

            if (unlocked) {
                SDL_SetRenderDrawColor(renderer, 74, 222, 128, 255);
                drawText(renderer, "UNLOCKED", listX + 820, y + 22, 3);
            } else {
                char priceBuf[32]{};
                std::snprintf(priceBuf, sizeof(priceBuf), "BUY: $%d", cap.unlockCost);
                SDL_SetRenderDrawColor(renderer, profile.bucks >= cap.unlockCost ? 250 : 239,
                                       profile.bucks >= cap.unlockCost ? 204 : 68,
                                       profile.bucks >= cap.unlockCost ? 21 : 68, 255);
                drawText(renderer, priceBuf, listX + 820, y + 22, 3);
            }
        }
    } else if (activeTab == 1) {
        for (int i = 0; i < static_cast<int>(jam::meta::kCourtThemes.size()); ++i) {
            const auto& theme = jam::meta::kCourtThemes[static_cast<size_t>(i)];
            const bool unlocked = profile.isCourtUnlocked(i);
            const bool equipped = (profile.selectedCourtIndex == i);
            const bool selected = (i == cursorIdx);
            const int y = 176 + i * 100;
            SDL_Rect row{listX, y, listW, 84};
            SDL_SetRenderDrawColor(renderer, selected ? 30 : 20, selected ? 41 : 29, selected ? 59 : 46, 255);
            SDL_RenderFillRect(renderer, &row);
            SDL_SetRenderDrawColor(renderer, selected ? 250 : 71, selected ? 204 : 85, selected ? 21 : 105, 255);
            SDL_RenderDrawRect(renderer, &row);

            SDL_Rect floorPreview{listX + 18, y + 16, 68, 52};
            SDL_SetRenderDrawColor(renderer, theme.plankEvenR, theme.plankEvenG, theme.plankEvenB, 255);
            SDL_RenderFillRect(renderer, &floorPreview);
            SDL_SetRenderDrawColor(renderer, theme.lineR, theme.lineG, theme.lineB, 255);
            SDL_RenderDrawRect(renderer, &floorPreview);

            SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
            drawText(renderer, theme.name, listX + 106, y + 18, 3);
            SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
            drawText(renderer, theme.subtitle, listX + 106, y + 48, 2);

            if (equipped) {
                SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
                drawText(renderer, "EQUIPPED", listX + 800, y + 32, 3);
            } else if (unlocked) {
                SDL_SetRenderDrawColor(renderer, 74, 222, 128, 255);
                drawText(renderer, "A: EQUIP", listX + 800, y + 32, 3);
            } else {
                char priceBuf[32]{};
                std::snprintf(priceBuf, sizeof(priceBuf), "BUY: $%d", theme.unlockCost);
                SDL_SetRenderDrawColor(renderer, profile.bucks >= theme.unlockCost ? 250 : 239,
                                       profile.bucks >= theme.unlockCost ? 204 : 68,
                                       profile.bucks >= theme.unlockCost ? 21 : 68, 255);
                drawText(renderer, priceBuf, listX + 800, y + 32, 3);
            }
        }
    } else {
        for (int i = 0; i < static_cast<int>(jam::meta::kAchievements.size()); ++i) {
            const auto& ach = jam::meta::kAchievements[static_cast<size_t>(i)];
            const bool done = profile.isAchievementUnlocked(ach.id);
            const bool selected = (i == cursorIdx);
            const int y = 162 + i * 74;
            SDL_Rect row{listX, y, listW, 62};
            SDL_SetRenderDrawColor(renderer, selected ? 30 : 20, selected ? 41 : 29, selected ? 59 : 46, 255);
            SDL_RenderFillRect(renderer, &row);
            SDL_SetRenderDrawColor(renderer, done ? 74 : (selected ? 250 : 71),
                                   done ? 222 : (selected ? 204 : 85),
                                   done ? 128 : (selected ? 21 : 105), 255);
            SDL_RenderDrawRect(renderer, &row);

            SDL_SetRenderDrawColor(renderer, done ? 250 : 226, done ? 204 : 232, done ? 21 : 240, 255);
            drawText(renderer, ach.title, listX + 24, y + 14, 3);
            SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
            drawText(renderer, ach.desc, listX + 24, y + 40, 2);

            char rewardBuf[32]{};
            std::snprintf(rewardBuf, sizeof(rewardBuf), done ? "UNLOCKED (+$%d)" : "REWARD: +$%d", ach.rewardBucks);
            SDL_SetRenderDrawColor(renderer, done ? 74 : 148, done ? 222 : 163, done ? 128 : 184, 255);
            drawText(renderer, rewardBuf, listX + 740, y + 22, 2);
        }
    }

    SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
    drawTextCentered(renderer, "LB/RB OR L/R: TAB  |  UP/DOWN: SELECT  |  A: BUY/EQUIP  |  B: BACK", 640, 648, 3);
}

void drawTournamentBracketScreen(SDL_Renderer* renderer, const jam::roguelite::TournamentRun& run) {
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderClear(renderer);

    const char* title = "4-ROUND TOURNAMENT BRACKET";
    if (run.phase == jam::roguelite::RunPhase::Championship) {
        title = "TOURNAMENT CHAMPIONS!";
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
    } else if (run.phase == jam::roguelite::RunPhase::Eliminated) {
        title = "KNOCKED OUT OF BRACKET";
        SDL_SetRenderDrawColor(renderer, 239, 68, 68, 255);
    } else if (run.phase == jam::roguelite::RunPhase::RoundVictory) {
        title = "ROUND VICTORY - ADVANCE!";
        SDL_SetRenderDrawColor(renderer, 74, 222, 128, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
    }
    drawTextCentered(renderer, title, 640, 48, 5);

    const auto& cap = run.selectedCaptainSpec();
    char capBuf[64]{};
    std::snprintf(capBuf, sizeof(capBuf), "CAPTAIN: %s (%s)", cap.name, cap.role);
    SDL_SetRenderDrawColor(renderer, cap.jerseyR, cap.jerseyG, cap.jerseyB, 255);
    drawTextCentered(renderer, capBuf, 640, 108, 3);

    // 4-round horizontal knockout nodes
    const int nodeW = 240;
    const int nodeH = 190;
    const int gap = 46;
    const int startX = 640 - (4 * nodeW + 3 * gap) / 2;
    const int nodeY = 210;

    for (int r = 0; r < 4; ++r) {
        const auto& spec = jam::roguelite::kTournamentBracket[r];
        const int x = startX + r * (nodeW + gap);
        const bool isCurrent = (r == run.currentRound);
        const bool won = run.roundWon[r];

        if (r < 3) {
            SDL_SetRenderDrawColor(renderer, won ? 74 : 71, won ? 222 : 85, won ? 128 : 105, 255);
            SDL_RenderDrawLine(renderer, x + nodeW, nodeY + nodeH / 2, x + nodeW + gap, nodeY + nodeH / 2);
        }

        SDL_Rect box{x, nodeY, nodeW, nodeH};
        SDL_SetRenderDrawColor(renderer, isCurrent ? 30 : 20, isCurrent ? 41 : 29, isCurrent ? 59 : 46, 255);
        SDL_RenderFillRect(renderer, &box);

        if (won) {
            SDL_SetRenderDrawColor(renderer, 74, 222, 128, 255);
        } else if (isCurrent) {
            SDL_SetRenderDrawColor(renderer, spec.isBoss ? 192 : 250, spec.isBoss ? 38 : 204, spec.isBoss ? 211 : 21, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 71, 85, 105, 255);
        }
        SDL_RenderDrawRect(renderer, &box);

        char roundHdr[24]{};
        std::snprintf(roundHdr, sizeof(roundHdr), spec.isBoss ? "ROUND 4 BOSS" : "ROUND %d", spec.roundNumber);
        drawTextCentered(renderer, roundHdr, x + nodeW / 2, nodeY + 22, 3);

        SDL_SetRenderDrawColor(renderer, spec.oppJerseyR, spec.oppJerseyG, spec.oppJerseyB, 255);
        drawTextCentered(renderer, spec.opponentName, x + nodeW / 2, nodeY + 66, 2);

        char targetBuf[24]{};
        std::snprintf(targetBuf, sizeof(targetBuf), "FIRST TO %d", spec.targetScoreToWin);
        SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
        drawTextCentered(renderer, targetBuf, x + nodeW / 2, nodeY + 104, 2);

        if (won || (run.phase == jam::roguelite::RunPhase::Eliminated && isCurrent)) {
            char scoreBuf[24]{};
            std::snprintf(scoreBuf, sizeof(scoreBuf), "%d - %d", run.homeScores[r], run.awayScores[r]);
            SDL_SetRenderDrawColor(renderer, won ? 74 : 239, won ? 222 : 68, won ? 128 : 68, 255);
            drawTextCentered(renderer, scoreBuf, x + nodeW / 2, nodeY + 144, 3);
        } else if (isCurrent) {
            SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
            drawTextCentered(renderer, "UP NEXT", x + nodeW / 2, nodeY + 144, 3);
        }
    }

    drawActiveRelicsStrip(renderer, run, 452);

    SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
    const char* prompt = "PRESS A / START: TIP OFF";
    if (run.phase == jam::roguelite::RunPhase::RoundVictory) {
        prompt = "PRESS A / START: DRAFT RELIC (1 OF 3)";
    } else if (run.phase == jam::roguelite::RunPhase::Championship ||
               run.phase == jam::roguelite::RunPhase::Eliminated) {
        prompt = "A / START: NEW DRAFT   |   Y: LOCKER ROOM";
    }
    drawTextCentered(renderer, prompt, 640, 540, 3);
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
    jam::xbox::ControllerDisconnectGuard controllerGuard{};
    jam::xbox::SuspendResumeManager lifecycle{};
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            controller = SDL_GameControllerOpen(i);
            if (controller) {
                controllerGuard.onControllerConnected();
                break;
            }
        }
    }

    const jam::court::CourtSpec& court = jam::court::kDefaultCourt;
    char* prefPath = SDL_GetPrefPath("DrTootsie", "JamRoguelite");
    const std::string prefDir = prefPath ? std::string(prefPath) : std::string();
    const std::string savePath = prefDir + "achievements.json";
    const std::string legacyIniPath = prefDir + "meta_save.ini";
    if (prefPath) {
        SDL_free(prefPath);
    }

    jam::meta::MetaProfile profile{};
    {
        std::ifstream jsonCheck(savePath, std::ios::binary);
        if (jsonCheck.is_open()) {
            profile = jam::meta::MetaProfile::loadFromFile(savePath);
        } else {
            std::ifstream iniCheck(legacyIniPath, std::ios::binary);
            if (iniCheck.is_open()) {
                profile = jam::meta::MetaProfile::loadFromFile(legacyIniPath);
                profile.saveToFile(savePath);
            }
        }
    }
    jam::meta::ToastQueue toasts{};

    jam::roguelite::TournamentRun run{};
    run.syncUnlockedCaptains(profile.unlockedCaptains);
    jam::game::MatchState match = jam::game::createDefaultMatch(court);

    int lockerTab = 0;
    int lockerCursor = 0;

    bool prevPassHeld = false;
    bool prevShoveHeld = false;
    bool prevShootHeld = false;
    bool prevAlleyOopHeld = false;
    bool prevConfirmHeld = false;
    bool prevBackHeld = false;
    bool prevLeftHeld = false;
    bool prevRightHeld = false;
    bool prevUpHeld = false;
    bool prevDownHeld = false;
    bool prevLbHeld = false;
    bool prevRbHeld = false;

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
                if (controller) {
                    controllerGuard.onControllerConnected();
                }
            }
            if (e.type == SDL_CONTROLLERDEVICEREMOVED && controller) {
                SDL_Joystick* joy = SDL_GameControllerGetJoystick(controller);
                if (joy && SDL_JoystickInstanceID(joy) == e.cdevice.which) {
                    SDL_GameControllerClose(controller);
                    controller = nullptr;
                    controllerGuard.onControllerDisconnected();
                }
            }
            if (e.type == SDL_APP_WILLENTERBACKGROUND) {
                lifecycle.onWillEnterBackground(run.phase == jam::roguelite::RunPhase::Playing);
            }
            if (e.type == SDL_APP_DIDENTERFOREGROUND) {
                lifecycle.onDidEnterForeground();
            }
            if (e.type == SDL_APP_TERMINATING) {
                lifecycle.onTerminating();
                running = false;
            }
        }
        if (lifecycle.consumePendingSave()) {
            profile.saveToFile(savePath);
        }

        const uint8_t* keys = SDL_GetKeyboardState(nullptr);
        jam::game::PlayerInput humanIn{};
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) humanIn.moveX -= 1.0f;
        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) humanIn.moveX += 1.0f;
        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) humanIn.moveY -= 1.0f;
        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) humanIn.moveY += 1.0f;
        humanIn.turboHeld = keys[SDL_SCANCODE_LSHIFT] != 0;

        bool passHeld = (keys[SDL_SCANCODE_E] != 0) || (keys[SDL_SCANCODE_J] != 0);
        bool shoveHeld = (keys[SDL_SCANCODE_F] != 0) || (keys[SDL_SCANCODE_K] != 0);
        bool shootHeld = keys[SDL_SCANCODE_SPACE] != 0;
        bool alleyOopHeld = (keys[SDL_SCANCODE_Q] != 0) || (keys[SDL_SCANCODE_L] != 0);
        bool confirmHeld = (keys[SDL_SCANCODE_RETURN] != 0) || (keys[SDL_SCANCODE_SPACE] != 0) || (keys[SDL_SCANCODE_E] != 0);
        bool backHeld = (keys[SDL_SCANCODE_F] != 0) || (keys[SDL_SCANCODE_K] != 0) || (keys[SDL_SCANCODE_BACKSPACE] != 0);
        bool navLeftHeld = (keys[SDL_SCANCODE_LEFT] != 0) || (keys[SDL_SCANCODE_A] != 0);
        bool navRightHeld = (keys[SDL_SCANCODE_RIGHT] != 0) || (keys[SDL_SCANCODE_D] != 0);
        bool navUpHeld = (keys[SDL_SCANCODE_UP] != 0) || (keys[SDL_SCANCODE_W] != 0);
        bool navDownHeld = (keys[SDL_SCANCODE_DOWN] != 0) || (keys[SDL_SCANCODE_S] != 0);
        bool lbHeld = keys[SDL_SCANCODE_1] != 0;
        bool rbHeld = keys[SDL_SCANCODE_2] != 0;

        if (controller) {
            float ax = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
            float ay = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
            jam::game::applyStickDeadzone(ax, ay, 0.2f);
            if (ax != 0.0f) humanIn.moveX = ax;
            if (ay != 0.0f) humanIn.moveY = ay;
            if (ax < -0.5f) navLeftHeld = true;
            if (ax > 0.5f) navRightHeld = true;
            if (ay < -0.5f) navUpHeld = true;
            if (ay > 0.5f) navDownHeld = true;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) {
                humanIn.moveX = -1.0f;
                navLeftHeld = true;
            }
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) {
                humanIn.moveX = 1.0f;
                navRightHeld = true;
            }
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_UP)) {
                humanIn.moveY = -1.0f;
                navUpHeld = true;
            }
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) {
                humanIn.moveY = 1.0f;
                navDownHeld = true;
            }
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) lbHeld = true;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) {
                humanIn.turboHeld = true;
                rbHeld = true;
            }
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_A)) {
                passHeld = true;
                confirmHeld = true;
            }
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_START)) confirmHeld = true;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_B)) {
                shoveHeld = true;
                backHeld = true;
            }
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_X)) shootHeld = true;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_Y)) alleyOopHeld = true;
        }

        humanIn.passOrStealPressed = passHeld && !prevPassHeld;
        humanIn.shoveOrBlockPressed = shoveHeld && !prevShoveHeld;
        humanIn.shootPressed = shootHeld && !prevShootHeld;
        humanIn.shootHeld = shootHeld;
        humanIn.alleyOopPressed = alleyOopHeld && !prevAlleyOopHeld;
        const bool confirmPressed = confirmHeld && !prevConfirmHeld;
        const bool backPressed = backHeld && !prevBackHeld;
        const bool navLeftPressed = navLeftHeld && !prevLeftHeld;
        const bool navRightPressed = navRightHeld && !prevRightHeld;
        const bool navUpPressed = navUpHeld && !prevUpHeld;
        const bool navDownPressed = navDownHeld && !prevDownHeld;
        const bool lbPressed = lbHeld && !prevLbHeld;
        const bool rbPressed = rbHeld && !prevRbHeld;
        prevPassHeld = passHeld;
        prevShoveHeld = shoveHeld;
        prevShootHeld = shootHeld;
        prevAlleyOopHeld = alleyOopHeld;
        prevConfirmHeld = confirmHeld;
        prevBackHeld = backHeld;
        prevLeftHeld = navLeftHeld;
        prevRightHeld = navRightHeld;
        prevUpHeld = navUpHeld;
        prevDownHeld = navDownHeld;
        prevLbHeld = lbHeld;
        prevRbHeld = rbHeld;

        if (controllerGuard.isPaused() || lifecycle.shouldPauseSimulation()) {
            const bool keyboardConfirm = (keys[SDL_SCANCODE_RETURN] != 0 || keys[SDL_SCANCODE_SPACE] != 0) &&
                                         confirmPressed;
            controllerGuard.tryDismiss(confirmPressed, keyboardConfirm);
            if (!controllerGuard.isPaused()) {
                lifecycle.tryResumeFromPause(confirmPressed);
            }

            if (controllerGuard.isPaused() || lifecycle.shouldPauseSimulation()) {
                SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
                SDL_RenderClear(renderer);
                if (controllerGuard.isPaused()) {
                    const char* sub = controllerGuard.controllerConnected
                                          ? "GAMEPAD RECONNECTED - PRESS A / START TO RESUME"
                                          : "RECONNECT GAMEPAD TO CONTINUE (OR PRESS ENTER)";
                    drawXboxPauseOverlay(renderer, "CONTROLLER DISCONNECTED", sub, true);
                } else {
                    drawXboxPauseOverlay(renderer, "GAME PAUSED",
                                         "PROGRESS SAVED - PRESS A / START TO RESUME", false);
                }
                drawToastPopups(renderer, toasts);
                SDL_RenderPresent(renderer);
                continue;
            }
        }

        toasts.update(dt);

        if (run.phase == jam::roguelite::RunPhase::LockerRoom) {
            if (lbPressed || navLeftPressed) {
                lockerTab = (lockerTab + 2) % 3;
                lockerCursor = 0;
            }
            if (rbPressed || navRightPressed) {
                lockerTab = (lockerTab + 1) % 3;
                lockerCursor = 0;
            }
            const int maxItems = (lockerTab == 0)
                                     ? static_cast<int>(jam::roguelite::kCaptains.size())
                                     : ((lockerTab == 1)
                                            ? static_cast<int>(jam::meta::kCourtThemes.size())
                                            : static_cast<int>(jam::meta::kAchievements.size()));
            if (navUpPressed) lockerCursor = (lockerCursor + maxItems - 1) % maxItems;
            if (navDownPressed) lockerCursor = (lockerCursor + 1) % maxItems;
            if (confirmPressed) {
                bool purchasedOrEquipped = false;
                if (lockerTab == 0) {
                    const auto& cap = jam::roguelite::kCaptains[static_cast<size_t>(lockerCursor)];
                    purchasedOrEquipped = profile.purchaseCaptain(lockerCursor, cap.unlockCost, cap.name, &toasts);
                    if (purchasedOrEquipped) {
                        run.syncUnlockedCaptains(profile.unlockedCaptains);
                    }
                } else if (lockerTab == 1) {
                    purchasedOrEquipped = profile.purchaseOrSelectCourt(lockerCursor, &toasts);
                }
                if (purchasedOrEquipped) {
                    profile.saveToFile(savePath);
                }
            }
            if (backPressed) {
                run.closeLockerRoom();
            }
            drawLockerRoomScreen(renderer, profile, lockerTab, lockerCursor);
            drawToastPopups(renderer, toasts);
            SDL_RenderPresent(renderer);
            continue;
        }

        if (run.phase == jam::roguelite::RunPhase::Draft) {
            if (navLeftPressed) run.moveDraftSelection(-1);
            if (navRightPressed) run.moveDraftSelection(1);
            if (humanIn.alleyOopPressed) {
                lockerTab = 0;
                lockerCursor = 0;
                run.openLockerRoom();
            }
            if (confirmPressed) run.confirmDraft();
            drawCaptainDraftScreen(renderer, run, profile);
            drawToastPopups(renderer, toasts);
            SDL_RenderPresent(renderer);
            continue;
        }

        if (run.phase == jam::roguelite::RunPhase::RelicDraft) {
            if (navLeftPressed) run.moveRelicSelection(-1);
            if (navRightPressed) run.moveRelicSelection(1);
            if (confirmPressed) {
                const jam::roguelite::RelicId chosen = run.confirmRelicDraft();
                const auto& spec = jam::roguelite::getRelicSpec(chosen);
                toasts.push("RELIC EQUIPPED", spec.name, spec.r, spec.g, spec.b, 2.6f);
                profile.recordRelicDrafted(&toasts);
                profile.saveToFile(savePath);
            }
            drawRelicDraftScreen(renderer, run);
            drawToastPopups(renderer, toasts);
            SDL_RenderPresent(renderer);
            continue;
        }

        if (run.phase != jam::roguelite::RunPhase::Playing) {
            if ((run.phase == jam::roguelite::RunPhase::Championship ||
                 run.phase == jam::roguelite::RunPhase::Eliminated) &&
                humanIn.alleyOopPressed) {
                lockerTab = 0;
                lockerCursor = 0;
                run.openLockerRoom();
            }
            if (confirmPressed) {
                if (run.phase == jam::roguelite::RunPhase::PreMatch) {
                    run.startCurrentMatch(match, court);
                } else if (run.phase == jam::roguelite::RunPhase::RoundVictory) {
                    run.advanceToNextRound();
                } else {
                    run.resetRun();
                }
            }
            drawTournamentBracketScreen(renderer, run);
            drawToastPopups(renderer, toasts);
            SDL_RenderPresent(renderer);
            continue;
        }

        std::array<jam::game::PlayerInput, 4> inputs{};
        inputs[0] = humanIn;
        for (int i = 1; i < 4; ++i) {
            inputs[i] = jam::game::computeAiInput(match, i, court);
        }

        const auto prevPhase = run.phase;
        const jam::game::ActionEvents events = run.stepTournamentMatch(match, inputs, dt, court);
        bool dirtyProfile = profile.recordMatchEvents(events, &toasts);
        if (prevPhase == jam::roguelite::RunPhase::Playing &&
            run.phase == jam::roguelite::RunPhase::RoundVictory) {
            profile.recordRoundVictory(run.currentRound + 1);
            dirtyProfile = true;
        } else if (prevPhase == jam::roguelite::RunPhase::Playing &&
                   run.phase == jam::roguelite::RunPhase::Championship) {
            profile.recordRoundVictory(run.currentRound + 1);
            profile.recordChampionship(&toasts);
            dirtyProfile = true;
        }
        if (dirtyProfile) {
            profile.saveToFile(savePath);
        }

        const auto& human = match.players[0];
        jam::court::CourtSpec hudCourt = court;
        if (match.fourPointLineActive) {
            hudCourt.fourPointLineEnabled = true;
        }
        const int currentShotValue = jam::court::shotPointValue(
            human.pos.x, human.pos.y, jam::game::targetHoopForTeam(human.team), hudCourt);

        // Render themed court, lines, and hoops
        drawHardwoodCourt(renderer, court, profile.activeCourtTheme(), match.fourPointLineActive);
        const float leftShake = (match.rimShakeTimer > 0.0f && match.rimShakeSide == jam::court::CourtSide::Left)
                                    ? std::sin(match.rimShakeTimer * 52.0f) * 4.5f
                                    : 0.0f;
        const float rightShake = (match.rimShakeTimer > 0.0f && match.rimShakeSide == jam::court::CourtSide::Right)
                                     ? std::sin(match.rimShakeTimer * 52.0f) * 4.5f
                                     : 0.0f;
        drawHoop(renderer, court, jam::court::CourtSide::Left,
                 match.backboardShattered[0], leftShake, match.backboardShatterTimer[0]);
        drawHoop(renderer, court, jam::court::CourtSide::Right,
                 match.backboardShattered[1], rightShake, match.backboardShatterTimer[1]);

        // Players, flame trails & shot timing meter
        for (const auto& p : match.players) {
            drawFlameTrail(renderer, p.flameTrail, 14.0f);
            drawPlayer(renderer, p);
        }
        drawShotTimingMeter(renderer, human);

        // Ball floor shadow (shrinks as ball rises)
        const float shadowRadius = std::max(4.0f, match.ball.radius - match.ball.pos.z * 0.03f);
        SDL_SetRenderDrawColor(renderer, 88, 62, 34, 255);
        drawFilledCircle(renderer, match.ball.pos.x, match.ball.pos.y, shadowRadius);

        // Ball flame trail & ball elevated by 2.5D height
        drawFlameTrail(renderer, match.ballFlameTrail, 10.0f);
        const float ballScreenY = match.ball.pos.y - match.ball.pos.z * kHeightScale;
        SDL_SetRenderDrawColor(renderer, 234, 88, 12, 255);
        drawFilledCircle(renderer, match.ball.pos.x, ballScreenY, match.ball.radius);
        SDL_SetRenderDrawColor(renderer, 124, 45, 18, 255);
        drawCircleOutline(renderer, match.ball.pos.x, ballScreenY, match.ball.radius, 20);

        drawScoreHud(renderer, match.homeScore, match.awayScore, currentShotValue,
                     human.turbo / jam::game::kDefaultMatchConfig.maxTurbo,
                     match.scoreFlashTimer > 0.0f, match.shotClock,
                     match.shotClockViolationTimer > 0.0f, match.buzzerBeaterActive,
                     human.onFire);
        drawRoundClockHud(renderer, run);
        drawActiveRelicsStrip(renderer, run, 660);
        drawToastPopups(renderer, toasts);

        SDL_RenderPresent(renderer);
    }

    profile.saveToFile(savePath);
    if (controller) SDL_GameControllerClose(controller);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
