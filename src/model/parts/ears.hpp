#pragma once
#include "../shape.hpp"

namespace vesper {

struct CatEar { Mesh ear, tufts; };

// The hollow lies between two column lines of the front sheet. It stops short of the upright tip, or at the fold.
constexpr double earSlant = 0.9;
constexpr int earCols = 20, earRows = 30, hollowFrom = 5, hollowTo = 17;
constexpr size_t hollowTop(double side) { return side > 0 ? 19 : 27; }

// Sheets alternate row by row, the back one first; the rim between them comes last.
inline bool isEarFront(size_t face) { return face < 2 * earCols * earRows && (face / earCols) % 2; }

inline bool isEarHollow(size_t face, double side) {
    const size_t row = face / (2 * earCols), col = face % earCols;
    return isEarFront(face) && row < hollowTop(side) && col >= hollowFrom && col < hollowTo;
}

// Rows run from base to tip; the hollow starts at the given share of the width, and the left ear folds forward past 0.6.
struct EarKey { double t; V inner, outer; double cup, hollow; };

inline CatEar buildCatEar(double side) {
    static const std::vector<EarKey> folded{
        {0, {46, 1648, -14}, {120, 1566, -20}, 27, 0.4}, {0.22, {63, 1665, -16}, {128, 1600, -20}, 24, 0.36}, {0.45, {82, 1676, -15}, {135, 1636, -18}, 14, 0.32},
        {0.6, {97, 1682, -8}, {140, 1661, -10}, 2, 0.28}, {0.68, {95, 1674, 6}, {144, 1656, 4}, -6, 0.25}, {0.78, {95, 1659, 15}, {148, 1646, 12}, -8, 0.22},
        {0.9, {117, 1641, 21}, {152, 1633, 18}, -6, 0.2}, {0.97, {138, 1630, 23}, {153, 1626.5, 21}, -3, 0.2}, {1, {147, 1625, 23}, {152, 1624, 22}, 0, 0.2}};
    static const std::vector<EarKey> upright{
        {0, {-46, 1648, -14}, {-120, 1566, -20}, 27, 0.4}, {0.25, {-68, 1669, -16}, {-131, 1603, -18}, 24, 0.35}, {0.5, {-90, 1681, -18}, {-136.5, 1642, -18}, 18, 0.29},
        {0.75, {-109, 1691, -20}, {-135.5, 1675, -20}, 10, 0.22}, {0.93, {-121.5, 1698.5, -20}, {-131.5, 1695, -20}, 3, 0.18}, {1, {-125.5, 1702, -20}, {-128.5, 1701.5, -20}, 0, 0.18}};
    const auto& keys = side > 0 ? folded : upright;
    const auto along = [&](double t, const std::function<double(const EarKey&)>& value) {
        Curve c;
        for (const auto& k : keys) c.push_back({k.t, value(k)});
        return sample(c, t);
    };
    const auto surface = [&](double a, double t) {
        const V in{along(t, [](const EarKey& k) { return k.inner.x; }), along(t, [](const EarKey& k) { return k.inner.y; }), along(t, [](const EarKey& k) { return k.inner.z; })};
        const V out{along(t, [](const EarKey& k) { return k.outer.x; }), along(t, [](const EarKey& k) { return k.outer.y; }), along(t, [](const EarKey& k) { return k.outer.z; })};
        const V p = avatar::mix(in, out, (1 - std::cos(pi * a)) / 2) - V{0, 0, along(t, [](const EarKey& k) { return k.cup; }) * std::sin(pi * a)};
        // Slanted back towards the outer edge, so the ear opens sideways but looks the same from the front.
        return V{p.x, p.y, p.z - earSlant * (std::abs(p.x) - std::abs(in.x + out.x) / 2)};
    };
    const auto facing = [&](double a, double t) {
        const double e = 0.01;
        return avatar::unit(avatar::cross(surface(a + e, t) - surface(a - e, t), surface(a, t + e) - surface(a, t - e))) * side;
    };
    const auto hollowEdge = [&](double t) { return along(t, [](const EarKey& k) { return k.hollow; }); };

    CatEar ear{Mesh{side > 0 ? "AnimalEar_L" : "AnimalEar_R"}, Mesh{side > 0 ? "EarTufts_L" : "EarTufts_R"}};
    const auto sheet = [&](double rim, double floor) {
        Grid g;
        for (int r = 0; r <= earRows; ++r) {
            Loop row;
            const double t = 0.01 + 0.98 * r / earRows;
            const Curve column{{0, 0.02}, {hollowFrom, hollowEdge(t)}, {hollowTo, 0.9}, {earCols, 0.98}};
            for (int c = 0; c <= earCols; ++c) {
                const double a = sample(column, c), depth = c > hollowFrom && c < hollowTo && r < int(hollowTop(side)) ? floor : rim;
                row.push_back(ear.ear.add(surface(a, t) + facing(a, t) * (depth * std::sqrt(std::sin(pi * a)) * std::pow(1 - t, 0.3))));
            }
            g.push_back(row);
        }
        return g;
    };
    const Grid back = sheet(0, 0), front = sheet(9, 3);
    shell(ear.ear, back, front);

    const auto tuft = [&](Mesh& m, double a, double t, V direction, double length, double width) {
        const V normal = facing(a, t), root = surface(a, t) + normal * 8, d = avatar::unit(direction + normal * (0.12 - avatar::dot(direction, normal)));
        rope(m, {root - d * 4, root + d * (length * 0.45) + V{0, 0, 2.5}, root + d * length + V{0, -0.06 * length, 1}},
             [&](double s) { return 0.4 + width * std::sin(pi * (0.22 + 0.78 * std::pow(s, 0.8))); }, 6, 8, {0, 0, 0}, {1, 1, 0});
    };
    // Cream fur fans out of the inner edge in a long and a short layer.
    for (int layer = 0; layer < 2; ++layer)
        for (int i = 0; i < 7 - layer; ++i) {
            const double q = (i + 0.5 * layer) / 6, turn = avatar::mix(1.05, -1.0, q) + 0.2 * std::sin(i * 2.3 + layer);
            const double t = avatar::mix(side > 0 ? 0.28 : 0.46, 0.03, q);
            tuft(ear.tufts, hollowEdge(t) - 0.04, t, {side * std::cos(turn), std::sin(turn), -earSlant * std::cos(turn)}, (layer ? 18 : 30) + 7 * std::sin(i * 2.4 + 0.8), layer ? 5 : 5.6);
        }
    return ear;
}

}
