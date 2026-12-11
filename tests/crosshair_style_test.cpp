#include "../src/main/jni/UI/CrosshairStyle.h"
#include <cassert>
#include <limits>

int main() {
    using crosshair::Appearance;
    Appearance defaults;
    assert(defaults.radius == 3.0f);
    assert(defaults.outline == 1.0f);
    assert(defaults.opacity == 1.0f);

    Appearance changed;
    changed.radius = 99.0f;
    changed.outline = -2.0f;
    changed.opacity = std::numeric_limits<float>::quiet_NaN();
    changed.color[0] = -1.0f;
    changed.color[1] = 2.0f;
    changed.color[2] = std::numeric_limits<float>::infinity();
    crosshair::Normalize(changed);

    assert(changed.radius == 12.0f);
    assert(changed.outline == 0.0f);
    assert(changed.opacity == 1.0f);
    assert(changed.color[0] == 0.0f);
    assert(changed.color[1] == 1.0f);
    assert(changed.color[2] == 1.0f);
    changed.shape = crosshair::Shape::Cross;
    changed.radius = 100;
    changed.gap = -4;
    changed.thickness = std::numeric_limits<float>::infinity();
    changed.offsetX = -500;
    changed.offsetY = std::numeric_limits<float>::quiet_NaN();
    crosshair::Normalize(changed);
    assert(changed.radius == 32 && changed.gap == 0 && changed.thickness == 2);
    assert(changed.offsetX == -100 && changed.offsetY == 0);
    changed.shape = static_cast<crosshair::Shape>(99);
    crosshair::Normalize(changed);
    assert(changed.shape == crosshair::Shape::Dot && changed.radius == 12);
    return 0;
}
