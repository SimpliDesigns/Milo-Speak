#include "../firmware/onboard_music_light.hpp"
#include <cassert>
#include <cstdio>
using milo::onboard::MusicLight;
using milo::onboard::Color;
int peak(Color c) { return std::max({c.r,c.g,c.b}); }
bool eq(Color a, Color b) { return a.r==b.r && a.g==b.g && a.b==b.b; }
int main() {
  MusicLight l, unchanged;
  assert(peak(l.render(10,0,0,0,0,35))==0);
  const auto base=peak(unchanged.render(46,160,30,18,0,35));
  l.render(10,160,225,18,235,35);
  auto hit=l.render(46,160,225,18,235,35);
  assert(peak(hit)>base*2 && peak(hit)<=89 && hit.r>hit.b);
  assert(peak(l.render(310,160,30,18,0,35))<peak(hit));
  l.render(400,160,225,18,255,35);
  assert(peak(l.render(436,160,225,18,255,35))<peak(hit)); // rate cap
  l.render(490,160,30,18,0,35);
  l.render(590,160,30,240,235,35);
  auto high=l.render(626,160,30,240,235,35);
  assert(high.b>high.r);
  for(unsigned ms=642; ms<3000; ms+=16) {
    const auto c=l.render(ms,160,30,240,235,35);
    assert(peak(c)<=89);
    if(ms>900) assert(peak(c)<peak(high)); // sustained cue isn't retriggered
  }
  assert(peak(l.render(3100,0,0,0,0,35))==0);
  l.reset();
  MusicLight fresh;
  assert(eq(l.render(10,160,30,18,0,35),fresh.render(10,160,30,18,0,35)));
  assert(peak(l.render(20,160,30,18,0,0))==0);
  MusicLight wrap;
  wrap.render(UINT32_MAX-10,160,220,18,255,35);
  assert(peak(wrap.render(25,160,220,18,255,10))<=26);
  puts("PASS: beat attack, color, release, limiter, silence, reset and clock wrap");
}
