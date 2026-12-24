#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

namespace jam::xbox {

struct SafeRect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    constexpr int right() const noexcept { return x + w; }
    constexpr int bottom() const noexcept { return y + h; }
};

inline constexpr int kLogicalScreenWidth = 1280;
inline constexpr int kLogicalScreenHeight = 720;

// 90% Title-Safe Zone for 10-foot TV displays (5% margin on every edge).
inline constexpr SafeRect kTitleSafeZone{64, 36, 1152, 648};

// 95% Action-Safe Zone for 10-foot TV displays (2.5% margin on every edge).
inline constexpr SafeRect kActionSafeZone{32, 18, 1216, 684};

constexpr bool isInsideSafeZone(const SafeRect& rect, const SafeRect& zone = kTitleSafeZone) noexcept {
    return rect.w >= 0 && rect.h >= 0 &&
           rect.x >= zone.x &&
           rect.y >= zone.y &&
           rect.right() <= zone.right() &&
           rect.bottom() <= zone.bottom();
}

constexpr SafeRect clampToSafeZone(SafeRect rect, const SafeRect& zone = kTitleSafeZone) noexcept {
    rect.w = std::clamp(rect.w, 0, zone.w);
    rect.h = std::clamp(rect.h, 0, zone.h);
    rect.x = std::clamp(rect.x, zone.x, zone.right() - rect.w);
    rect.y = std::clamp(rect.y, zone.y, zone.bottom() - rect.h);
    return rect;
}

// Tracks gamepad disconnect state for Xbox XR/TCR compliance.
// Only triggers the disconnect pause prompt if a controller was previously active
// and then disconnected, so keyboard-only desktop sessions are unaffected.
struct ControllerDisconnectGuard {
    bool hadActiveController = false;
    bool controllerConnected = false;
    bool disconnectPromptActive = false;

    void onControllerConnected() noexcept {
        hadActiveController = true;
        controllerConnected = true;
    }

    void onControllerDisconnected() noexcept {
        controllerConnected = false;
        if (hadActiveController) {
            disconnectPromptActive = true;
        }
    }

    bool tryDismiss(bool confirmPressed, bool allowKeyboardOverride = false) noexcept {
        if (!disconnectPromptActive) {
            return false;
        }
        if (confirmPressed && (controllerConnected || allowKeyboardOverride)) {
            disconnectPromptActive = false;
            return true;
        }
        return false;
    }

    constexpr bool isPaused() const noexcept {
        return disconnectPromptActive;
    }
};

// Tracks UWP/Xbox suspend, resume, and termination lifecycle events.
struct SuspendResumeManager {
    bool suspended = false;
    bool pendingSave = false;
    bool pausedBySuspend = false;
    int suspendCount = 0;
    int resumeCount = 0;

    void onWillEnterBackground(bool matchInProgress) noexcept {
        suspended = true;
        pendingSave = true;
        if (matchInProgress) {
            pausedBySuspend = true;
        }
        ++suspendCount;
    }

    void onDidEnterForeground() noexcept {
        suspended = false;
        ++resumeCount;
    }

    void onTerminating() noexcept {
        pendingSave = true;
    }

    bool consumePendingSave() noexcept {
        if (!pendingSave) {
            return false;
        }
        pendingSave = false;
        return true;
    }

    bool tryResumeFromPause(bool confirmPressed) noexcept {
        if (!pausedBySuspend) {
            return false;
        }
        if (confirmPressed) {
            pausedBySuspend = false;
            return true;
        }
        return false;
    }

    constexpr bool shouldPauseSimulation() const noexcept {
        return suspended || pausedBySuspend;
    }
};

enum class ReadinessStatus {
    Pending = 0,
    InProgress = 1,
    Complete = 2
};

enum class ReadinessPillarId {
    CiUwpBuild = 0,
    XboxDevModeSideloading = 1,
    XboxCertificationXrTcr = 2,
    PublicStoreEligibility = 3
};

struct ReadinessPillar {
    ReadinessPillarId id;
    const char* title;
    const char* detail;
    ReadinessStatus status;
};

struct CertificationTracker {
    std::array<ReadinessPillar, 4> pillars{{
        {
            ReadinessPillarId::CiUwpBuild,
            "CI UWP Build",
            "jam-roguelite-xbox-uwp artifact builds cleanly via GitHub Actions",
            ReadinessStatus::Complete
        },
        {
            ReadinessPillarId::XboxDevModeSideloading,
            "Xbox Dev Mode Sideloading",
            "Verify .appx install and 100% gamepad play on Xbox One Dev Mode",
            ReadinessStatus::Pending
        },
        {
            ReadinessPillarId::XboxCertificationXrTcr,
            "Xbox Certification (XR/TCR)",
            "Controller disconnect prompt, suspend/resume state saving, 10-foot TV safe zones",
            ReadinessStatus::Complete
        },
        {
            ReadinessPillarId::PublicStoreEligibility,
            "Public Store Eligibility",
            "Microsoft Partner Center / ID@Xbox onboarding, IARC age rating, store art",
            ReadinessStatus::Pending
        }
    }};

    constexpr int totalCount() const noexcept {
        return static_cast<int>(pillars.size());
    }

    int completedCount() const noexcept {
        int count = 0;
        for (const auto& p : pillars) {
            if (p.status == ReadinessStatus::Complete) {
                ++count;
            }
        }
        return count;
    }

    int readinessPercent() const noexcept {
        return (completedCount() * 100) / totalCount();
    }

    bool isXrTcrReady() const noexcept {
        return pillars[static_cast<size_t>(ReadinessPillarId::XboxCertificationXrTcr)].status ==
               ReadinessStatus::Complete;
    }

    void setStatus(ReadinessPillarId id, ReadinessStatus status) noexcept {
        pillars[static_cast<size_t>(id)].status = status;
    }

    std::string summaryLine() const {
        char buf[96]{};
        std::snprintf(buf, sizeof(buf), "XBOX STORE READINESS: %d/%d (%d%%)",
                      completedCount(), totalCount(), readinessPercent());
        return std::string(buf);
    }
};

} // namespace jam::xbox
