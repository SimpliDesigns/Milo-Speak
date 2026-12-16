#pragma once
#include <algorithm>
#include <cstdint>

namespace milo::onboard {
struct Color { uint8_t r, g, b; };
class MusicLight {
 public:
  void reset() { *this = MusicLight{}; }

  // Call only from the LED task, once per displayed frame. Audio cues are
  // normalized to 0..255 and synchronized to playback, not to file decoding.
  Color render(uint32_t ms, uint8_t energy, uint8_t bass, uint8_t treble,
               uint8_t onset, int brightnessPercent) {
    const float e = energy / 255.f, b = bass / 255.f, t = treble / 255.f;
    const float o = onset / 255.f;
    const float edge = std::max(o, std::max(0.f, b - bassFloor_) * 1.45f);
    const uint32_t dt = initialized_ ? std::min(60u, ms - previous_) : 16u;
    initialized_ = true;
    previous_ = ms;
    bassFloor_ += (b - bassFloor_) * std::min(1.f, dt / 320.f);
    if (edge < .145f) armed_ = true;
    if (e > .055f && edge >= .24f && armed_) {
      armed_ = false; // A sustained loud part is not a stream of beats.
      if (!hadHit_ || ms - hit_ >= 540u) {
        ++palette_;
        hit_ = ms;
        hadHit_ = true;
        accent_ = .42f + .37f * edge;
        accentColor_ = t > b * .75f ? Color{38, 182, 255}
                                      : Color{255, 110, 14};
      }
    }
    if (e <= .012f || brightnessPercent <= 0) return {};
    constexpr Color colors[] = {{85,35,255},{10,205,208},{242,64,12},
                                 {198,34,219},{24,124,255},{235,115,16}};
    const Color color = colors[palette_ % 6], old = colors[(palette_ + 5) % 6];
    const float age = hadHit_ ? float(ms - hit_) : 1000.f;
    const float blend = std::min(1.f, age / 72.f);
    const float attack = std::min(1.f, age / 36.f);
    const float release = std::max(0.f, 1.f - std::max(0.f, age - 36.f) / 210.f);
    const float p = hadHit_ ? accent_ * attack * release * release : 0.f;
    const float signal = std::min(1.f, e * 5.f);
    const float base = (.11f + .39f * e + .11f * b + .12f * t) * signal;
    const float cap = std::clamp(brightnessPercent, 0, 35) / 100.f;
    auto channel = [&](uint8_t a, uint8_t z, uint8_t hit) {
      const float mix = a + (z - a) * blend;
      return uint8_t(.5f + cap * std::min(255.f, mix * base + hit * p * signal));
    };
    return {channel(old.r,color.r,accentColor_.r),
            channel(old.g,color.g,accentColor_.g),
            channel(old.b,color.b,accentColor_.b)};
  }

 private:
  uint32_t previous_{}, hit_{}, palette_{};
  bool initialized_{}, hadHit_{}, armed_{true};
  float bassFloor_{}, accent_{};
  Color accentColor_{};
};
}
