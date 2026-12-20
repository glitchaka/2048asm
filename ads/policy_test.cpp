#include "policy.h"
#include <cassert>
int main() {
    AdPolicy p;
    assert(!p.observe(true, 1)); assert(!p.observe(true, 2));
    assert(!p.observe(false, 3)); assert(!p.observe(true, 5));
    assert(!p.observe(false, 6)); assert(!p.observe(true, 10));
    assert(!p.observe(false, 300)); assert(p.observe(true, 301));
    p.started(301);
    for (unsigned i=0;i<3;++i) {
        assert(!p.observe(false, 310+i*2));
        assert(!p.observe(true, 311+i*2));
    }
    assert(!p.observe(false, 420)); assert(p.observe(true, 421));
    // No-fill does not consume the accumulated opportunity, but never retries on the same screen.
    assert(!p.observe(true, 422)); assert(!p.observe(false, 423));
    assert(p.observe(true, 424)); p.started(424);
    assert(!p.observe(false, 600)); assert(!p.observe(true, 601));
}
