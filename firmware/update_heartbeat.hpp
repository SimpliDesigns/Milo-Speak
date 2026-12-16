#pragma once
#include <cstdint>

namespace milo::ota {
struct UpdateLedRgb { uint8_t r, g, b; };

// Call from the LED task. Pass the timestamp and state of the latest
// authenticated availability check, never raw network data.
// The caller owns arbitration: only pass idle=true when no other mode,
// mute, alarm, button feedback, or proximity indication owns the LED.
constexpr uint32_t announcementLifetimeMs = 24u * 60u * 60u * 1000u;
struct UpdateNotice {
    uint32_t checkedAtMs = 0;
    bool verifiedNewerCompatible = false;
};

constexpr uint32_t pulse(uint32_t phase, uint32_t start,
                         uint32_t attack, uint32_t release, uint32_t peak) {
    if (phase < start || phase >= start + attack + release) return 0;
    const auto elapsed = phase - start;
    return elapsed < attack ? elapsed * peak / attack :
        (attack + release - elapsed) * peak / release;
}

// False means "leave the normal renderer in control", including in the
// dark interval. App settings store brightness as a percentage.
inline bool updateHeartbeat(UpdateNotice notice, bool idle, uint32_t nowMs,
                            unsigned maxBrightness, UpdateLedRgb& pixel) {
    const auto age = nowMs - notice.checkedAtMs;
    if (!idle || !notice.verifiedNewerCompatible ||
        age >= announcementLifetimeMs || maxBrightness == 0) return false;
    const auto phase = age % 3000u;
    const auto level = pulse(phase, 0, 150, 360, 255) +
                       pulse(phase, 555, 115, 280, 155);
    if (!level) return false;
    const auto cap = maxBrightness < 35 ? maxBrightness : 35;
    const auto blue = (level * cap + 50) / 100;
    if (!blue) return false;
    pixel = {static_cast<uint8_t>((blue * 140 + 127) / 255), 0,
             static_cast<uint8_t>(blue)};
    return true;
}
}  // namespace milo::ota
