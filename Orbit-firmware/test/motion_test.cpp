#include "../src/motion.h"
#include <cassert>
#include <cmath>

int main() {
    Motion m;
    m.update(4094, 0);
    m.update(2, 100);
    assert(m.counts == 4 && m.rpm > 0);
    m.update(4094, 200);
    assert(m.counts == 0 && m.rpm < 0);
    m.update(4095, 300);
    assert(m.rpm == 0);
    m.reset();
    assert(!m.valid && m.counts == 0);
    for (int i = 0; i <= 8; ++i)
        m.update((i * 1024) % 4096, i * 250);
    assert(m.counts == 8192 && std::abs(m.rpm - 60) < 0.001);
    m.reset();
    m.update(100, UINT32_MAX - 49);
    m.update(4072, 50);
    assert(m.counts == -124 && m.rpm < 0);
}
