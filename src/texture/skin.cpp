#include "bake.hpp"
#include "canvas.hpp"
#include "../model/parts/head.hpp"

namespace vesper {

namespace {

// The head close-ups share one registration: the chin sits on row 1284.8 at 0.2755 mm per pixel.
constexpr double headMm = 0.2755;

double headHeight(int row) { return 1385 + (1284.8 - row) * headMm; }

OrthoProjectionRig headArt(const std::string& view) {
    OrthoProjectionRig rig;
    if (!rig.front.load("views/" + view)) throw std::runtime_error("Missing " + view);
    rig.setWorldBounds(headHeight(rig.front.yMaxPx), headHeight(rig.front.yMinPx));
    rig.useImageCenterCx = true;
    rig.delightStrength = 0;
    return rig;
}

// The jaw line climbs from the chin to the ear.
bool underJaw(V p) { return p.y < 1386 + 0.34 * std::clamp(81 - p.z, 0.0, 76.0); }

}

void bakeSkin(const PartLookup& part) {
    auto bare = headArt("head_front_bare.png");
    const auto skin = fabric(0xFFE6CE, {0.96, 0.84, 0.79}, 0);
    // The cheeks are fuller than the drawing, so it fades into plain skin before its outline.
    const Curve edge{{1385, 0}, {1400, 25}, {1410, 40}, {1420, 52}, {1430, 60}, {1440, 66}, {1450, 71}, {1460, 74}, {1470, 78}, {1495, 87}};
    const V tone = avatar::tex_bake::detail::srgbToLinear3(skin.fallbackRgb);
    const double plain[3] = {tone.x, tone.y, tone.z};
    const int width = bare.front.img.width;
    for (int y = 0; y < bare.front.img.height; ++y)
        for (int x = 0; x < width; ++x) {
            const double fade = avatar::topology_kit::smoothstep(-20, -1, std::abs(x - width / 2) * headMm - sample(edge, headHeight(y)));
            for (int c = 0; c < 3; ++c) {
                float& value = bare.front.linearRgb[(size_t(y) * width + x) * 3 + c];
                value = float(avatar::mix(value, plain[c], fade));
            }
        }
    // The painted eyes sit behind the eyeballs; keeping them would show on closed lids.
    const auto face = [](V p, V rgb) {
        const double x = std::abs(p.x), dx = (x - 50) / 36, dy = (p.y - 1493) / (p.y > 1493 ? 18 : 23);
        const bool line = (x < 13.5 && p.y > 1412 && p.y < 1440) || (x < 8 && p.y > 1440 && p.y < 1465);
        return p.y > 1500 || p.y < 1402 || dx * dx + dy * dy < 1 || (rgb.x < 0.88 && !line);
    };
    auto canvas = rasterize({
        {part("Face"), skin, 1, [](V c, V, size_t) { return underJaw(c) ? (c.z > -6 ? 2 : 3) : c.z > 25 ? 0 : 1; }, &bare, face},
        {part("Body"), skin, 0.35, [](V c, V, size_t) { return std::abs(c.x) > 558 ? (c.x > 0 ? -1 : -2) : (std::abs(c.x) < 100 ? 0 : c.x > 0 ? 2 : 4) + (c.z < -16); }, &bare, everywhere},
        {part("MouthInner"), fabric(0xFFF6EE, {0.98, 0.93, 0.91}, 0), 1, frontAndBack, &bare, everywhere},
    }, 2048);
    // The head shades the neck, less and less towards the nape.
    const int tones = 10;
    for (int k = 1; k <= tones; ++k) {
        const double deep = double(k) / tones;
        auto shadow = fabric(0xEFBFAC, avatar::mix(skin.shadeTintRgb, V{0.94, 0.77, 0.72}, deep), 0);
        shadow.fallbackRgb = avatar::mix(skin.fallbackRgb, shadow.fallbackRgb, deep);
        paintRegion(canvas, part("Face")->mesh, shadow, [=](V c) {
            const double fall = avatar::topology_kit::smoothstep(1353, 1363, c.y - 0.012 * c.x * c.x) * avatar::topology_kit::smoothstep(-15, 45, c.z);
            return underJaw(c) && fall > deep - 0.5 / tones;
        });
    }
    // The ear is hollow inside its rim, and deeper towards the front.
    const auto earRound = [](V c, double z, double y, double depth, double height) { return std::abs(c.x) > 85 ? std::hypot((c.z - z) / depth, (c.y - y) / height) : 99; };
    paintRegion(canvas, part("Face")->mesh, fabric(0xF8D0BB, {0.88, 0.76, 0.72}, 0), [&](V c) { return earRound(c, -20, 1484, 12, 20) < 1; });
    paintRegion(canvas, part("Face")->mesh, fabric(0xEBAF9C, {0.88, 0.74, 0.7}, 0), [&](V c) { return earRound(c, -16, 1480, 8, 14) < 1; });
    // Dark wedge that closes the outer corner of the eye.
    paintRegion(canvas, part("Face")->mesh, fabric(0x3A1A1C, {0.8, 0.7, 0.7}, 0), [](V c) {
        const double t = (83.5 - std::abs(c.x)) / 15;
        return c.z > 0 && t > 0 && t < 1 && c.y > 1496 - 17 * std::pow(t, 1.3) && c.y < 1496 + 9 * std::pow(t, 1.3);
    });
    // The crease of the upper lid, a thin line over a soft shadow.
    const auto crease = [](V c) {
        static const Curve arc{{29, 1506}, {34, 1510.5}, {41, 1514}, {49, 1515.6}, {58, 1515.4}};
        const double x = std::abs(c.x);
        return c.z > 40 && x > 29 && x < 58 ? sample(arc, x) - c.y : 99;
    };
    const auto swell = [](V c) { return std::sin(avatar::pi * std::pow((std::abs(c.x) - 29) / 29, 0.7)); };
    paintRegion(canvas, part("Face")->mesh, fabric(0xF6C2B0, {0.9, 0.8, 0.78}, 0), [&](V c) { return crease(c) > -0.3 && crease(c) < 1.8 * swell(c); });
    paintRegion(canvas, part("Face")->mesh, fabric(0xC08478, {0.85, 0.75, 0.75}, 0), [&](V c) { return std::abs(crease(c)) < 0.45 * swell(c); });
    paintRegion(canvas, part("Face")->mesh, fabric(0x7A2F33, {0.7, 0.6, 0.6}, 0), [](V c) {
        const double cavity = 88 + (c.y - 1403.8) * 0.39 - 0.012 * c.x * c.x;
        return std::abs(c.x) < 22 && c.y > 1411 && c.y < 1442 && c.z > 40 && c.z < cavity;
    });
    // The drawn smile runs past the corners of the lips and swells towards its ends.
    paintRegion(canvas, part("Face")->mesh, fabric(0x4A1D20, {0.75, 0.62, 0.62}, 0), [](V c) {
        const double x = std::abs(c.x), half = avatar::mix(0.45, 0.95, smoothstep(4, 13, x)) * std::sqrt(std::max(0.0, 1 - std::pow(x / 18.5, 6)));
        return c.z > 40 && x < 18.5 && std::abs(c.y - 1425 - 0.0115 * c.x * c.x) < half;
    });
    paintRegion(canvas, part("MouthInner")->mesh, fabric(0xE58A88, {0.85, 0.7, 0.7}, 0), isTongue);
    saveAtlas(canvas, "Tex_Skin");
}

}
