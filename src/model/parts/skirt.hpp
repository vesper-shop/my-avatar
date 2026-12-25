#pragma once
#include "../shape.hpp"

namespace vesper {

// A pleat rises slowly to its crest and drops back at the fold. The left half mirrors the right one, so the folds open evenly to both sides;
// the first pleat is a half one, or it would make a panel of double width with its mirror image.
constexpr int pleats = 18, pleatPoints = 6, halfSkirt = pleats * pleatPoints / 2;
constexpr double pleatAt[pleatPoints] = {0, 0.22, 0.44, 0.66, 0.88, 0.94}, pleatRise[pleatPoints] = {0, 0.25, 0.5, 0.75, 1, 0.5};

inline bool isPleatFold(size_t face) {
    const size_t column = face % (2 * halfSkirt), k = column % pleatPoints;
    return column < halfSkirt ? k >= 4 : k < 2;
}

// Past the hem the cloth turns back up as its own inside.
constexpr int skirtRows = 28, hemRow = 19;

inline bool isSkirtInside(size_t face) { return face / (2 * halfSkirt) >= hemRow; }

inline Mesh buildSkirt() {
    Mesh m{"Skirt"};
    tube(m, 2 * halfSkirt, skirtRows, [](double u, double along) {
        const double row = along * (skirtRows - 1);
        const bool inside = row > hemRow + 0.5;
        const double t = inside ? avatar::mix(1.0, 0.3, (row - hemRow) / (skirtRows - 1 - hemRow)) : row / hemRow;
        const int point = int(std::lround(u * 2 * halfSkirt)), same = std::min(point, 2 * halfSkirt - point), id = same / pleatPoints, k = same % pleatPoints;
        const double turn = (id ? id + pleatAt[k] - 0.5 : pleatAt[k] / 2) / (pleats - 1);
        const double rise = id || k == 5 ? pleatRise[k] : (1 + pleatRise[k]) / 2, a = tau * (point == same ? turn : 1 - turn) + pi, hem = 702 - 28 * std::pow(std::abs(std::cos(a)), 1.4);
        static const Curve w{{0, 146}, {0.2, 153}, {0.45, 177}, {1, 209}}, f{{0, 104}, {0.2, 114}, {0.45, 134}, {1, 163}}, b{{0, -101}, {0.1, -103}, {0.16, -104.5}, {0.21, -109}, {0.45, -135}, {1, -156}};
        const double sway = t * (5 * std::sin(3 * a + 0.6) + 3 * std::sin(5 * a + 1.9) + 2.5 * std::sin(id * 2.4));
        const double r = avatar::mix(1.5, 13.0, std::pow(t, 0.8)) * rise + sway - (inside ? 1.5 : 0);
        return onSection({sample(w, t) + r, sample(f, t) + r, sample(b, t) - r, 2.1}, a, avatar::mix(866.0, hem - 5 * rise, t));
    }, {0, 0, 0}, {1, 1, 0}, true);
    return m;
}

}
