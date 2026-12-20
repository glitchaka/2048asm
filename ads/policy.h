#pragma once
#include <cstdint>

struct AdPolicy {
    unsigned interval = 3, grace_seconds = 300, cooldown_seconds = 120;
    unsigned rounds = 0;
    bool was_over = false, shown = false;
    uint64_t last_start = 0;
    bool observe(bool over, uint64_t seconds) {
        const bool edge = over && !was_over;
        was_over = over;
        if (!edge) return false;
        if (rounds < interval) ++rounds;
        return rounds >= interval && seconds >= grace_seconds &&
               (!shown || seconds - last_start >= cooldown_seconds);
    }
    void started(uint64_t seconds) {
        rounds = 0;
        shown = true;
        last_start = seconds;
    }
};
