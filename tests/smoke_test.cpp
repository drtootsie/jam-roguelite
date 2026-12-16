#include <cassert>
#include <cmath>
#include <cstdint>

int main() {
    // Verify basic C++20 physics/ball step math used in jam_roguelite
    float bx = 640.0f;
    float bvx = 220.0f;
    const float dt = 1.0f / 60.0f;
    bx += bvx * dt;
    assert(std::abs(bx - (640.0f + 220.0f / 60.0f)) < 1e-4f);
    return 0;
}
