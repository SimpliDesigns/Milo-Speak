#include "../firmware/update_heartbeat.hpp"
#include <cassert>
#include <cstdint>
#include <cstdio>
using namespace milo::ota;
int main() {
    UpdateLedRgb p{1,2,3};
    assert(!updateHeartbeat({1000,false},true,1150,35,p));
    assert(!updateHeartbeat({1000,true},false,1150,35,p));
    assert(!updateHeartbeat({1000,true},true,1150,0,p));
    assert(p.r == 1 && p.g == 2 && p.b == 3);
    assert(updateHeartbeat({1000,true},true,1150,100,p));
    assert(p.b == 89 && p.g == 0 && p.r > 40 && p.r < p.b);
    auto primary = p.b;
    assert(updateHeartbeat({1000,true},true,1670,35,p));
    assert(p.b < primary);
    assert(!updateHeartbeat({1000,true},true,2650,35,p));
    assert(updateHeartbeat({1000,true},true,4150,35,p) && p.b == primary);
    assert(!updateHeartbeat({1000,true},true,1000+announcementLifetimeMs,35,p));
    assert(updateHeartbeat({UINT32_MAX-99,true},true,50,10,p) && p.b <= 26);
    for (uint32_t ms = 0; ms < 6000; ++ms) {
        if (updateHeartbeat({0,true},true,ms,30,p))
            assert(p.b <= 77 && p.g == 0 && p.r <= p.b);
    }
    std::puts("PASS: gating, priority, brightness, heartbeat, expiry, wrap");
}
