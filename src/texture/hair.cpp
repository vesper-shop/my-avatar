#include "bake.hpp"
#include "canvas.hpp"
#include "../model/parts/hair.hpp"

namespace vesper {

void bakeHair() {
    using avatar::topology_kit::smoothstep;
    using avatar::tex_bake::detail::vnoise;
    avatar::hair_template::HairBakeSpec s;
    s.size = 2048;
    auto maps = avatar::hair_template::bakeHairMapsV2(s);
    // Each card is one lock: dark edges, broad planes split by few lines, and a broken highlight band.
    struct CardPaint { double tone, length; std::vector<double> lines; };
    const CardPaint paints[] = {{0.95, 1, {}}, {1, 1, {-0.35, 0.3}}, {0.7, 1, {0.1}}, {1, 0.8, {-0.2, 0.45}}, {1, 0.8, {}}, {1, 0.25, {0.25}}};
    const V root = hex(0x3B3533), middle = hex(0x463E3B), brown = hex(0x93765E), gold = hex(0xF3CD88), warm = hex(0x6E584C), highlight = hex(0x968680), shade{0.86, 0.78, 0.72};
    for (int y = 0; y < s.size; ++y)
        for (int x = 0; x < s.size; ++x) {
            const double u = double(x) / s.size * cards, v = double(y) / s.size;
            const int card = int(u);
            if (card >= int(std::size(paints))) continue;
            const auto& paint = paints[card];
            const double q = 2 * (u - card) - 1, t = v / paint.length, fade = v + 0.07 * (vnoise(u * 5, 3.5, 5) - 0.5), turn = smoothstep(0.55, 0.75, fade);
            // The locks start alike, so they do not fan out like spokes on the crown.
            const double apart = smoothstep(0.08, 0.22, v);
            double tone = avatar::mix(0.95, paint.tone, apart) * (1 - 0.4 * smoothstep(0.84, 0.97, std::abs(q)) * apart);
            int plane = card;
            for (double line : paint.lines) {
                const double at = line + 0.08 * std::sin(t * 5 + line * 9), width = 0.035 * smoothstep(0.15, 0.6, t + 0.3 * line);
                plane += q > at;
                tone *= 1 - 0.4 * (width > 0 ? smoothstep(width, width * 0.4, std::abs(q - at)) : 0);
            }
            tone *= avatar::mix(1.0, plane % 2 ? 1.04 : 0.92, apart);
            const auto band = [&](double centre, double reach) {
                const double tooth = vnoise(u * 24, centre * 40, 7);
                return smoothstep(0, 0.6, 1 - std::abs(v - centre - 0.005 * std::sin(u * 19)) / (reach * tooth)) * smoothstep(0.35, 0.6, vnoise(u * 6, centre * 21, 11));
            };
            const double shine = card == underCard ? 0 : 0.75 * band(0.14, 0.022);
            V colour = avatar::mix(avatar::mix(avatar::mix(root, middle, smoothstep(0, 0.4, v)), brown, turn), gold, smoothstep(0.66, 0.92, fade));
            if (card == bangCard) colour = avatar::mix(colour, warm, smoothstep(0.6, 1.1, t));
            // Gold darkens less than the dark hair, and towards brown.
            tone = std::pow(tone, 1 - 0.4 * turn);
            colour = {colour.x * std::pow(tone, 1 - 0.2 * turn), colour.y * tone, colour.z * std::pow(tone, 1 + 0.2 * turn)};
            const auto put = [&](auto& map, V c) {
                const double channel[3] = {c.x, c.y, c.z};
                for (int k = 0; k < 3; ++k) map.rgba[(size_t(y) * s.size + x) * 4 + k] = uint8_t(std::lround(255 * std::min(1.0, channel[k])));
            };
            put(maps.baseColor, avatar::mix(colour, highlight, shine));
            put(maps.shadeColor, avatar::mix(V{colour.x * shade.x, colour.y * shade.y, colour.z * shade.z}, highlight, 0.4 * shine));
        }
    save("Tex_Hair_BaseColor", maps.baseColor);
    save("Tex_Hair_Shade", maps.shadeColor);
    save("Tex_Hair_Matcap", maps.angelRingMatcap);
}

}
