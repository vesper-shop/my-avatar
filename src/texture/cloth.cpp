#include "bake.hpp"
#include "canvas.hpp"
#include "../model/parts/ears.hpp"
#include "../model/parts/jewelry.hpp"
#include "../model/parts/legwear.hpp"
#include "../model/parts/skirt.hpp"

namespace vesper {

namespace {

constexpr double bodyHeight = 1704.9;

// Keeps the shade of the painted folds, but not their hue, which would stain the cream cloth: a closing removes the drawn
// lines, and hair, cords, the outline, the flanks and the hem band fade into the plain colour.
void isolateCloth(avatar::tex_bake::OrthoViewImage& view, V plain) {
    const int w = view.img.width, h = view.img.height;
    const auto spread = [&](std::vector<float>& image, int channels, int reach, auto pick) {
        for (const bool across : {true, false}) {
            const auto source = image;
            const int count = across ? w : h;
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    for (int c = 0; c < channels; ++c) {
                        const int i = across ? x : y;
                        float value = 0;
                        for (int k = std::max(0, i - reach), n = 0; k <= std::min(count - 1, i + reach); ++k)
                            value = pick(value, source[(size_t(across ? y : k) * w + (across ? k : x)) * channels + c], n++);
                        image[(size_t(y) * w + x) * channels + c] = value;
                    }
        }
    };
    const V tone = avatar::tex_bake::detail::srgbToLinear3(plain);
    const double fill[3] = {tone.x, tone.y, tone.z}, warmth[3] = {0.72, 1.1, 1.35};
    // Cream gets warmer in the shade; what stays neutral there is a strand of hair.
    const auto bluish = [](const float* c) { return c[2] > (0.5 + 0.4 * (0.3 * c[0] + 0.59 * c[1] + 0.11 * c[2])) * c[0]; };
    for (size_t i = 0; i < view.linearRgb.size(); ++i)
        if (!view.fgEroded[i / 3] || bluish(&view.linearRgb[i / 3 * 3])) view.linearRgb[i] = float(fill[i % 3]);
    const auto mean = [](float a, float b, int n) { return (a * n + b) / (n + 1); };
    spread(view.linearRgb, 3, 4, [](float a, float b, int) { return std::max(a, b); });
    spread(view.linearRgb, 3, 4, [](float a, float b, int n) { return n ? std::min(a, b) : b; });
    std::vector<float> cloth(size_t(w) * h);
    for (size_t i = 0; i < cloth.size(); ++i) {
        const float* c = &view.linearRgb[i * 3];
        cloth[i] = view.fgEroded[i] && 0.3 * c[0] + 0.59 * c[1] + 0.11 * c[2] > 0.4 && c[2] > 0.45 * c[0];
    }
    spread(cloth, 1, 22, mean);
    spread(view.linearRgb, 3, 2, mean);
    for (size_t i = 0; i < cloth.size(); ++i) {
        const double y = (view.yMaxPx - double(i / w)) * bodyHeight / (view.yMaxPx - view.yMinPx);
        const double x = std::abs(double(i % w) - w / 2.0) * bodyHeight / (view.yMaxPx - view.yMinPx);
        const double part = y < 815 ? 1 : x > 185 ? smoothstep(185, 240, x) : smoothstep(892, 930, y) * smoothstep(1040, 1000, y) * smoothstep(0.8, 0.6, x / hoodieSection(y).w);
        float* c = &view.linearRgb[i * 3];
        const double drawn = std::min(1.0, (0.3 * c[0] + 0.59 * c[1] + 0.11 * c[2]) / (0.3 * fill[0] + 0.59 * fill[1] + 0.11 * fill[2]));
        const double shade = avatar::mix(1.0, drawn, part * smoothstep(0.5, 1, cloth[i]));
        for (int k = 0; k < 3; ++k) c[k] = float(fill[k] * std::pow(shade, warmth[k]));
    }
}

// The tights are drawn dark towards the outline, the skirt and the socks; all three fade into the plain colour, so the legs stay even
// from every side.
void isolateTights(avatar::tex_bake::OrthoViewImage& view, V plain) {
    const V tone = avatar::tex_bake::detail::srgbToLinear3(plain);
    const double fill[3] = {tone.x, tone.y, tone.z};
    const int w = view.img.width, feet = view.yMaxPx;
    const double mm = bodyHeight / (view.yMaxPx - view.yMinPx);
    for (int row = view.yMinPx; row < feet; ++row) {
        const double y = (feet - row) * mm;
        const auto leg = legAt(y);
        for (int x = 0; x < w; ++x) {
            const double out = std::abs(std::abs(x - w / 2.0) * mm - leg.x) / leg.hw;
            const double keep = avatar::topology_kit::smoothstep(0.85, 0.35, out) * avatar::topology_kit::smoothstep(650, 560, y) * avatar::topology_kit::smoothstep(310, 350, y);
            for (int c = 0; c < 3; ++c) {
                float& value = view.linearRgb[(size_t(row) * w + x) * 3 + c];
                value = float(avatar::mix(fill[c], value, keep));
            }
        }
    }
}

}

void bakeCloth(const PartLookup& part) {
    OrthoProjectionRig body;
    if (body.loadViewsDir("views") != 4) throw std::runtime_error("Missing body view");
    body.setWorldBounds(0, bodyHeight);
    body.useImageCenterCx = true;
    body.delightStrength = 0;
    auto folds = body, tights = body;
    const auto shown = [](V, V) { return false; };
    // Seen from the side, the drawn folds would smear along the flank, and on the back they are only the shadow of the hair.
    const auto sideways = [](V p, V) { return std::abs(p.x) < 185 && (p.z < 0 || std::abs(p.x) > 0.8 * hoodieSection(p.y).w); };
    for (auto* view : {&folds.front, &folds.back, &folds.left, &folds.right}) isolateCloth(*view, hex(0xF6EBD6));
    for (auto* view : {&tights.front, &tights.back}) isolateTights(*view, hex(0x2C2523));

    const auto light = [](V c) { return 0.3 * c.x + 0.59 * c.y + 0.11 * c.z; };
    const auto darkOnly = [&](double brightest, double top) {
        return [=](V p, V rgb) { return light(rgb) > brightest || p.y > top || (p.z < 0 && p.y > 740 && p.x < -30 && p.x > -160); };
    };
    const V cream{0.93, 0.87, 0.8}, dark{0.62, 0.56, 0.58};
    const auto fur = fabric(0x3A3331, {0.72, 0.66, 0.68}, 0);
    // The drawings put the toe cap in a different place in every view, so the boots are painted by their shape instead.
    const auto leather = [&](int base) {
        auto s = fabric(base, dark, 0);
        s.baseRoughness = 0.45;
        return s;
    };
    const auto gold = [](int base) { return fabric(base, {0.78, 0.62, 0.42}, 0); };
    const auto earSheet = [](V, V, size_t face) { return isEarFront(face) ? 0 : 1; };
    auto canvas = rasterize({
        {part("Hoodie"), fabric(0xF6EBD6, cream, 0.35), 1,
         [](V c, V, size_t) { return (std::abs(c.x) < 153 ? 0 : c.x > 0 ? 2 : 4) + (std::abs(c.x) < 153 ? c.z < 15 : c.y < 1247); }, &folds, sideways},
        {part("Hoodie_Hood"), fabric(0xF6EBD6, cream, 0.35), 1, modelled, &body, everywhere},
        {part("Hoodie_Lining"), fabric(0xD6A95C, {0.88, 0.78, 0.68}, 0.35), 1, modelled, &body, everywhere},
        {part("Hoodie_Trim"), fabric(0xF6EBD6, cream, 0.35), 1.3, modelled, &folds, shown},
        {part("Skirt"), fabric(0x584E4D, dark, 0.35), 1, modelled, &body, everywhere},
        {part("Leggings"), fabric(0x2C2523, dark, 0.2), 0.6, [](V c, V, size_t) { return (c.x > 0 ? 0 : 2) + (c.z < (c.y < 748 ? legAt(c.y).z : -7)); }, &tights, darkOnly(0.4, 672)},
        {part("Socks"), fabric(0xF6EBD6, cream, 0.35, 1), 1, modelled, &folds, shown},
        {part("Boots"), leather(0x343332), 1, modelled, &body, everywhere},
        {part("Tail"), fur, 1, modelled, &body, everywhere},
        {part("AnimalEar_L"), fur, 2, earSheet, &body, everywhere},
        {part("AnimalEar_R"), fur, 2, earSheet, &body, everywhere},
        {part("EarTufts_L"), fabric(0xF6E7C8, cream, 0), 1, modelled, &body, everywhere},
        {part("EarTufts_R"), fabric(0xF6E7C8, cream, 0), 1, modelled, &body, everywhere},
        {part("HairStar"), gold(0xEFBB3E), 4, modelled, &body, everywhere},
        {part("Necklace"), gold(0xE2AC3C), 2, modelled, &body, everywhere},
    }, 2048);
    const auto paintFaces = [&](const std::string& name, const GarmentBakeStyle& style, const std::function<bool(size_t)>& chosen) {
        avatar::Mesh mesh = part(name)->mesh;
        const auto faces = std::exchange(mesh.faces, {});
        for (size_t i = 0; i < faces.size(); ++i)
            if (chosen(i)) mesh.faces.push_back(faces[i]);
        rasterizeMeshProjected(canvas, mesh, 0, OrthoProjectionRig{}, style);
    };
    paintFaces("Skirt", fabric(0x2E2627, dark, 0), [](size_t face) { return isPleatFold(face) || isSkirtInside(face); });
    const auto inner = fabric(0xBC8276, {0.84, 0.76, 0.76}, 0);
    paintFaces("AnimalEar_L", inner, [](size_t face) { return isEarHollow(face, 1); });
    paintFaces("AnimalEar_R", inner, [](size_t face) { return isEarHollow(face, -1); });
    paintRegion(canvas, part("Tail")->mesh, fabric(0xF1D08E, {0.88, 0.74, 0.62}, 0), [](V p) {
        const double tooth = (p.y + p.z) / 13;
        return p.x < -372 + 14 * std::abs(tooth - std::round(tooth));
    });
    // Every arm of the star has a bright and a dark facet, and the cross is lit from its upper left.
    paintRegion(canvas, part("HairStar")->mesh, gold(0xFFF0AE), [star = starFrame()](V p) {
        const V d = p - star.at;
        const double a = std::atan2(avatar::dot(d, star.y), avatar::dot(d, star.x));
        return std::sin(4 * a) < 0 && std::sqrt(avatar::mag2(d)) < 26;
    });
    paintRegion(canvas, part("Necklace")->mesh, gold(0xFFEBA0), [](V p) { return p.y < 1258 && (std::abs(p.x) < 3.3 ? p.x < 0 : p.y > 1244 && p.y < 1250); });
    // Seams, cord ends and ribs are drawn as lines.
    const auto line = [&](const char* name, int colour, const std::function<bool(V)>& inside) { paintRegion(canvas, part(name)->mesh, fabric(colour, cream, 0), inside); };
    const auto pocketEdge = [](V p) { return p.y > pocketTop + 2 ? 99 : std::min(0.9 * (pocketHalf(std::clamp(p.y, pocketLow, pocketTop)) - std::abs(p.x)), pocketTop - p.y); };
    line("Hoodie_Trim", 0x9A7F6E, [&](V p) { return std::abs(pocketEdge(p) - 2.2) < 0.7; });
    line("Hoodie_Trim", 0xD0B9A0, [&](V p) { return std::abs(pocketEdge(p) - 10) < 0.6; });
    line("Hoodie_Trim", 0xB89B7E, [](V p) { return p.y > 1110 && (p.y < 1174 || std::abs(std::hypot(std::abs(p.x) - 41, p.y - 1299) - 5.6) < 1.4); });
    line("Hoodie", 0xB59C86, [](V p) { return std::abs(p.x) < 185 && std::abs(p.y - pocketLow) < 0.9; });
    line("Socks", 0xD9C6AA, [](V p) {
        const auto leg = legAt(p.y);
        return std::abs(std::sin(9 * std::atan2(std::abs(p.x) - leg.x, p.z - leg.z))) < 0.14;
    });
    const auto paintBoots = [&](int colour, const std::function<bool(V)>& inside) { paintRegion(canvas, part("Boots")->mesh, leather(colour), inside); };
    // Elastic panel at the ankle, toe seam, shine on the toe, sole.
    const auto panel = [](V p, double grow) { return std::hypot(p.z + 28, std::min(0.0, p.y - 104)) < 22 + grow && p.y < 196; };
    const auto heelCap = [](V p) { return p.z < -44 ? std::hypot((std::abs(p.x) - 69) / 33, (p.y - 40) / 64) : 99; };
    paintBoots(0x1E1D1D, [&](V p) { return panel(p, 1.5); });
    paintBoots(0x3D3B38, [&](V p) { return panel(p, 0); });
    paintBoots(0x1E1D1D, [&](V p) { return std::abs(p.z - 48 - 0.45 * (p.y - 53)) < 1.1 || std::abs(heelCap(p) - 1) < 0.02; });
    paintBoots(0x5C5A58, [](V p) { return std::hypot((std::abs(p.x) - 71) / 20, (p.y - 80) / 3.5) < 1 && p.z > 60; });
    paintBoots(0x494744, [](V p) { return p.z > 0 && std::abs(std::abs(p.x) - 74 + 0.12 * (p.y - 150)) < 4 * smoothstep(204, 190, p.y) * smoothstep(116, 134, p.y); });
    paintBoots(0x45403B, [](V p) { return p.y < 43.5; });
    paintBoots(0x24211F, [](V p) { return p.y < 43.5 && std::abs(p.y - 35) < 1; });
    saveAtlas(canvas, "Tex_Cloth");
}

}
