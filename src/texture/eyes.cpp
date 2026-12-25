#include "bake.hpp"
#include "canvas.hpp"
#include "../model/parts/head.hpp"

namespace vesper {

void bakeEyes() {
    using avatar::topology_kit::smoothstep;
    avatar::eye_template::IrisBakeParams s;
    s.scleraRgb = hex(0xFBF8F6);
    s.scleraEdgeRgb = hex(0xC9C3D6);
    s.limbalRgb = hex(0x231B28);
    s.irisLowerGlowRgb = hex(0xFFDF66);
    s.emissiveGain = 0.12;
    s.irisAngleDeg = headParams().irisAngleDeg;
    s.limbalWidth = 0.13;
    auto maps = avatar::eye_template::bakeIrisMaps(s);
    // The drawn iris is night blue; gold rises into it from below behind a dusky halo, and the lights lie flat on top.
    // Places and sizes are in iris radii, with y downwards.
    struct Spot { double x, y, w, h; int colour; double soft = 0.03, ragged = 0; };
    const Spot spots[] = {
        {0, 0.52, 0.94, 0.64, 0x8A7A92, 0.12}, {0, 0.6, 0.68, 0.45, 0xEDB65A, 0.05, 0.05}, {0, 0.72, 0.52, 0.3, 0xFBD873, 0.25}, {0, 0.76, 0.36, 0.22, 0xFEEFA8, 0.2},
        {0, -0.045, 0.25, 0.48, 0x25223A}, {0, 0.02, 0.1, 0.27, 0x3C3D55, 0.15},
        {0.45, -0.43, 0.25, 0.18, 0x4E5A8E, 0.06}, {-0.44, -0.47, 0.22, 0.18, 0xFFFFFF}, {-0.22, -0.33, 0.07, 0.05, 0xFFFFFF, 0.1},
        {0.64, 0.57, 0.12, 0.06, 0xFFFFFF, 0.08}, {-0.42, 0.52, 0.055, 0.04, 0xFFF6C8, 0.1}};
    const int size = maps.baseColor.width;
    for (int k = 0; k < size * size; ++k) {
        const double x = ((k % size + 0.5) / size - 0.5) / s.irisUvRadius, y = ((k / size + 0.5) / size - 0.5) / (s.irisUvRadius * s.irisAspectY);
        const double inside = smoothstep(0.93, 0.86, std::hypot(x, y));
        if (inside == 0) continue;
        V colour = avatar::mix(hex(0x2E3060), hex(0x484E7C), smoothstep(-0.8, 0.1, y));
        for (const auto& spot : spots) {
            const double dx = (x - spot.x) / spot.w, dy = (y - spot.y) / spot.h, turn = std::atan2(dy, dx);
            const double far = std::hypot(dx, dy) + spot.ragged * (std::abs(std::sin(turn * 5.5)) - 0.5 + 0.5 * std::sin(turn * 3 + 1));
            colour = avatar::mix(colour, hex(spot.colour), smoothstep(1 + spot.soft, 1 - spot.soft, far));
        }
        const auto put = [&](auto& map, double shade) {
            uint8_t* pixel = &map.rgba[size_t(k) * 4];
            const V mixed = avatar::mix(V{double(pixel[0]), double(pixel[1]), double(pixel[2])}, colour * (255 * shade), inside);
            pixel[0] = uint8_t(std::lround(mixed.x));
            pixel[1] = uint8_t(std::lround(mixed.y));
            pixel[2] = uint8_t(std::lround(mixed.z));
        };
        put(maps.baseColor, 1);
        put(maps.shadeColor, 0.85);
    }
    save("Tex_Eye_BaseColor", maps.baseColor);
    save("Tex_Eye_Shade", maps.shadeColor);
    save("Tex_Eye_Normal", maps.normalMap);
    save("Tex_Eye_Emissive", maps.emissiveMap);
}

}
