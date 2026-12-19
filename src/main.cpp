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
#include "roguelite.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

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
        // Shattered frame + falling glass shards
        SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
        SDL_RenderDrawRect(renderer, &boardRect);
        const float elapsed = std::max(0.0f, jam::game::kDefaultMatchConfig.shatterDuration - shatterTimer);
        SDL_SetRenderDrawColor(renderer, 186, 230, 253, 255);
        for (int s = 0; s < 10; ++s) {
            const float dirX = (side == jam::court::CourtSide::Right) ? -1.0f : 1.0f;
            const float sx = hoop.backboardX + dirX * (8.0f + static_cast<float>((s * 17) % 34)) +
                             static_cast<float>((s % 3) - 1) * elapsed * 24.0f;
            const float sy = boardTopY + static_cast<float>((s * 9) % boardH) + elapsed * (55.0f + static_cast<float>(s * 7));
            SDL_Rect shard{toInt(sx), toInt(sy), 4, 4};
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
                  float shotClock, bool shotClockViolationFlash, bool buzzerBeaterSlowMo) {
    // Top-center scoreboard panel
    SDL_Rect panel{465, 10, 350, 44};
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
    SDL_Rect homeTag{475, 18, 10, 26};
    SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
    SDL_RenderFillRect(renderer, &homeTag);

    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    drawDigit(renderer, (homeScore / 10) % 10, 495, 21, 4);
    drawDigit(renderer, homeScore % 10, 513, 21, 4);

    // Divider dash
    SDL_Rect dash{539, 30, 10, 4};
    SDL_RenderFillRect(renderer, &dash);

    // Away score + indicator
    drawDigit(renderer, (awayScore / 10) % 10, 559, 21, 4);
    drawDigit(renderer, awayScore % 10, 577, 21, 4);

    SDL_Rect awayTag{601, 18, 10, 26};
    SDL_SetRenderDrawColor(renderer, 239, 68, 68, 255);
    SDL_RenderFillRect(renderer, &awayTag);

    // 24-second shot clock box
    const int scSeconds = std::clamp(static_cast<int>(std::ceil(shotClock)), 0, 24);
    SDL_Rect scBox{621, 18, 44, 26};
    SDL_SetRenderDrawColor(renderer, (scSeconds <= 5 || shotClockViolationFlash) ? 127 : 30,
                           (scSeconds <= 5 || shotClockViolationFlash) ? 29 : 41,
                           (scSeconds <= 5 || shotClockViolationFlash) ? 29 : 59, 255);
    SDL_RenderFillRect(renderer, &scBox);
    SDL_SetRenderDrawColor(renderer, (scSeconds <= 5 || shotClockViolationFlash) ? 248 : 250,
                           (scSeconds <= 5 || shotClockViolationFlash) ? 113 : 204,
                           (scSeconds <= 5 || shotClockViolationFlash) ? 113 : 21, 255);
    drawDigit(renderer, (scSeconds / 10) % 10, 629, 23, 3);
    drawDigit(renderer, scSeconds % 10, 645, 23, 3);

    // Shot value badge (2PT vs 3PT indicator)
    SDL_Rect badge{675, 18, 42, 26};
    if (shotValue == 3) {
        SDL_SetRenderDrawColor(renderer, 234, 88, 12, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 37, 99, 235, 255);
    }
    SDL_RenderFillRect(renderer, &badge);
    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    drawDigit(renderer, shotValue, 691, 23, 3);

    // Turbo stamina bar
    SDL_Rect turboBg{729, 22, 74, 18};
    SDL_SetRenderDrawColor(renderer, 30, 41, 59, 255);
    SDL_RenderFillRect(renderer, &turboBg);
    const int fillW = toInt(70.0f * std::clamp(turboPct, 0.0f, 1.0f));
    if (fillW > 0) {
        SDL_Rect turboFill{731, 24, fillW, 14};
        SDL_SetRenderDrawColor(renderer, turboPct > 0.25f ? 249 : 239,
                               turboPct > 0.25f ? 115 : 68,
                               turboPct > 0.25f ? 22 : 68, 255);
        SDL_RenderFillRect(renderer, &turboFill);
    }
    SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
    SDL_RenderDrawRect(renderer, &turboBg);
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
    SDL_Rect panel{30, 12, 230, 40};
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
    drawText(renderer, buf, 42, 24, 3);
}

void drawCaptainDraftScreen(SDL_Renderer* renderer, const jam::roguelite::TournamentRun& run) {
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
    drawTextCentered(renderer, "JAM ROGUELITE", 640, 42, 6);
    SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
    drawTextCentered(renderer, "DRAFT YOUR CAPTAIN", 640, 102, 4);

    for (int i = 0; i < 4; ++i) {
        const auto& cap = jam::roguelite::kCaptains[i];
        const bool selected = (i == run.selectedCaptainIndex);
        const int cardW = 265;
        const int cardH = 340;
        const int gap = 28;
        const int startX = 640 - (4 * cardW + 3 * gap) / 2;
        const int x = startX + i * (cardW + gap);
        const int y = 175;

        SDL_Rect card{x, y, cardW, cardH};
        SDL_SetRenderDrawColor(renderer, selected ? 30 : 20, selected ? 41 : 29, selected ? 59 : 46, 255);
        SDL_RenderFillRect(renderer, &card);
        SDL_SetRenderDrawColor(renderer, selected ? 250 : 71, selected ? 204 : 85, selected ? 21 : 105, 255);
        SDL_RenderDrawRect(renderer, &card);
        if (selected) {
            SDL_Rect inner{x + 2, y + 2, cardW - 4, cardH - 4};
            SDL_RenderDrawRect(renderer, &inner);
        }

        // Jersey swatch
        SDL_Rect jersey{x + cardW / 2 - 28, y + 36, 56, 68};
        SDL_SetRenderDrawColor(renderer, cap.jerseyR, cap.jerseyG, cap.jerseyB, 255);
        SDL_RenderFillRect(renderer, &jersey);
        SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
        SDL_RenderDrawRect(renderer, &jersey);

        SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
        drawTextCentered(renderer, cap.name, x + cardW / 2, y + 132, 3);

        SDL_SetRenderDrawColor(renderer, cap.jerseyR, cap.jerseyG, cap.jerseyB, 255);
        drawTextCentered(renderer, cap.role, x + cardW / 2, y + 166, 3);

        SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
        drawTextCentered(renderer, cap.perkSummary, x + cardW / 2, y + 224, 2);

        if (selected) {
            SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
            drawTextCentered(renderer, "SELECTED", x + cardW / 2, y + 292, 3);
        }
    }

    SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
    drawTextCentered(renderer, "D-PAD / STICK: CHOOSE   |   A / START: CONFIRM CAPTAIN", 640, 585, 3);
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

    SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
    const char* prompt = "PRESS A / START: TIP OFF";
    if (run.phase == jam::roguelite::RunPhase::RoundVictory) {
        prompt = "PRESS A / START: NEXT ROUND";
    } else if (run.phase == jam::roguelite::RunPhase::Championship ||
               run.phase == jam::roguelite::RunPhase::Eliminated) {
        prompt = "PRESS A / START: NEW DRAFT";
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
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) { controller = SDL_GameControllerOpen(i); break; }
    }

    const jam::court::CourtSpec& court = jam::court::kDefaultCourt;
    jam::roguelite::TournamentRun run{};
    jam::game::MatchState match = jam::game::createDefaultMatch(court);

    bool prevPassHeld = false;
    bool prevShoveHeld = false;
    bool prevShootHeld = false;
    bool prevAlleyOopHeld = false;
    bool prevConfirmHeld = false;
    bool prevLeftHeld = false;
    bool prevRightHeld = false;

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
        bool navLeftHeld = (keys[SDL_SCANCODE_LEFT] != 0) || (keys[SDL_SCANCODE_A] != 0);
        bool navRightHeld = (keys[SDL_SCANCODE_RIGHT] != 0) || (keys[SDL_SCANCODE_D] != 0);

        if (controller) {
            float ax = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
            float ay = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
            jam::game::applyStickDeadzone(ax, ay, 0.2f);
            if (ax != 0.0f) humanIn.moveX = ax;
            if (ay != 0.0f) humanIn.moveY = ay;
            if (ax < -0.5f) navLeftHeld = true;
            if (ax > 0.5f) navRightHeld = true;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) {
                humanIn.moveX = -1.0f;
                navLeftHeld = true;
            }
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) {
                humanIn.moveX = 1.0f;
                navRightHeld = true;
            }
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_UP)) humanIn.moveY = -1.0f;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) humanIn.moveY = 1.0f;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) humanIn.turboHeld = true;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_A)) {
                passHeld = true;
                confirmHeld = true;
            }
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_START)) confirmHeld = true;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_B)) shoveHeld = true;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_X)) shootHeld = true;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_Y)) alleyOopHeld = true;
        }

        humanIn.passOrStealPressed = passHeld && !prevPassHeld;
        humanIn.shoveOrBlockPressed = shoveHeld && !prevShoveHeld;
        humanIn.shootPressed = shootHeld && !prevShootHeld;
        humanIn.shootHeld = shootHeld;
        humanIn.alleyOopPressed = alleyOopHeld && !prevAlleyOopHeld;
        const bool confirmPressed = confirmHeld && !prevConfirmHeld;
        const bool navLeftPressed = navLeftHeld && !prevLeftHeld;
        const bool navRightPressed = navRightHeld && !prevRightHeld;
        prevPassHeld = passHeld;
        prevShoveHeld = shoveHeld;
        prevShootHeld = shootHeld;
        prevAlleyOopHeld = alleyOopHeld;
        prevConfirmHeld = confirmHeld;
        prevLeftHeld = navLeftHeld;
        prevRightHeld = navRightHeld;

        if (run.phase == jam::roguelite::RunPhase::Draft) {
            if (navLeftPressed) run.moveDraftSelection(-1);
            if (navRightPressed) run.moveDraftSelection(1);
            if (confirmPressed) run.confirmDraft();
            drawCaptainDraftScreen(renderer, run);
            SDL_RenderPresent(renderer);
            continue;
        }

        if (run.phase != jam::roguelite::RunPhase::Playing) {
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
            SDL_RenderPresent(renderer);
            continue;
        }

        std::array<jam::game::PlayerInput, 4> inputs{};
        inputs[0] = humanIn;
        for (int i = 1; i < 4; ++i) {
            inputs[i] = jam::game::computeAiInput(match, i, court);
        }

        run.stepTournamentMatch(match, inputs, dt, court);

        const auto& human = match.players[0];
        const int currentShotValue = jam::court::shotPointValue(
            human.pos.x, human.pos.y, jam::game::targetHoopForTeam(human.team), court);

        // Render hardwood court, lines, and hoops
        drawHardwoodCourt(renderer, court);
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

        // Players & shot timing meter
        for (const auto& p : match.players) {
            drawPlayer(renderer, p);
        }
        drawShotTimingMeter(renderer, human);

        // Ball floor shadow (shrinks as ball rises)
        const float shadowRadius = std::max(4.0f, match.ball.radius - match.ball.pos.z * 0.03f);
        SDL_SetRenderDrawColor(renderer, 88, 62, 34, 255);
        drawFilledCircle(renderer, match.ball.pos.x, match.ball.pos.y, shadowRadius);

        // Ball elevated by 2.5D height
        const float ballScreenY = match.ball.pos.y - match.ball.pos.z * kHeightScale;
        SDL_SetRenderDrawColor(renderer, 234, 88, 12, 255);
        drawFilledCircle(renderer, match.ball.pos.x, ballScreenY, match.ball.radius);
        SDL_SetRenderDrawColor(renderer, 124, 45, 18, 255);
        drawCircleOutline(renderer, match.ball.pos.x, ballScreenY, match.ball.radius, 20);

        drawScoreHud(renderer, match.homeScore, match.awayScore, currentShotValue,
                     human.turbo / jam::game::kDefaultMatchConfig.maxTurbo,
                     match.scoreFlashTimer > 0.0f, match.shotClock,
                     match.shotClockViolationTimer > 0.0f, match.buzzerBeaterActive);
        drawRoundClockHud(renderer, run);

        SDL_RenderPresent(renderer);
    }

    if (controller) SDL_GameControllerClose(controller);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
