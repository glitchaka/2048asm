#include "policy.h"
#include <cassert>
int main() {
    AdPolicy p;
    // Many losses during the first 30 minutes: never interrupt.
    for (unsigned i=0;i<10;++i) {
        assert(!p.observe(false, i*100));
        assert(!p.observe(true, i*100+1));
        assert(!p.observe(true, i*100+2));
    }
    assert(!p.observe(true, 1800)); // no ad on an already-ended game
    assert(!p.observe(false, 1800));
    assert(p.observe(true, 1801));
    p.started(1801);
    for (unsigned i=0;i<6;++i) {
        assert(!p.observe(false, 1810+i*10));
        assert(!p.observe(true, 1811+i*10));
    }
    assert(!p.observe(false, 3000)); assert(!p.observe(true, 3000));
    assert(!p.observe(false, 3001)); assert(p.observe(true, 3001));
    // No fill: no repeat on same game-over, no consumed opportunity.
    assert(!p.observe(true, 3002)); assert(!p.observe(false, 3003));
    assert(p.observe(true, 3004)); p.started(3004);
    // Even after cooldown, fewer than five new completed games is insufficient.
    for (unsigned i=0;i<4;++i) {
        assert(!p.observe(false, 4204+i*10));
        assert(!p.observe(true, 4205+i*10));
    }
    assert(!p.observe(false, 4250)); assert(p.observe(true, 4251));
    // New session starts its own grace period.
    AdPolicy fresh;
    for (unsigned i=0;i<5;++i) {
        assert(!fresh.observe(false, i*60));
        assert(!fresh.observe(true, i*60+1));
    }
}
