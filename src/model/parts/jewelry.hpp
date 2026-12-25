#pragma once
#include "hoodie.hpp"

namespace vesper {

inline Mesh buildNecklace(const Hoodie& hoodie) {
    Mesh m{"Necklace"};
    const V bail{0, 1262, clothFront(hoodie, 0, 1262) + 5};
    // From the nape along the neck, over the edge of the hood and down its front.
    std::vector<V> half{{0, 1364, -70}, {22, 1363, -60}, {35, 1360, -38}, {39.5, 1355, -8}, {40, 1349, 26}, {38, 1341, 60}, {35, 1333, 91}};
    for (const auto& [x, y] : {std::pair{31.0, 1324.0}, {23.0, 1303.0}, {14.0, 1281.0}, {6.0, 1266.0}}) half.push_back({x, y, clothFront(hoodie, x, y) + 3});
    std::vector<V> chain(half);
    chain.push_back(bail);
    for (auto p = half.rbegin(); p != half.rend(); ++p) chain.push_back({-p->x, p->y, p->z});
    rope(m, chain, [](double) { return 1.35; }, 6, 110, {0.02, 0.02, 0}, {0.1, 0.98, 0});
    const size_t cross = m.p.size();
    const auto bar = [&](V c, V h) {
        Loop v[2];
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i < 8; ++i) {
                static const double q[8][2] = {{-1, -0.8}, {-0.8, -1}, {0.8, -1}, {1, -0.8}, {1, 0.8}, {0.8, 1}, {-0.8, 1}, {-1, 0.8}};
                v[k].push_back(m.add(c + V{q[i][0] * h.x, q[i][1] * h.y, k ? h.z : -h.z}, {0.3 + 0.2 * q[i][0], 0.5 + 0.4 * q[i][1], 0}));
            }
        m.strip(v[0], v[1]);
        m.gridCap(v[0]);
        m.gridCap(v[1]);
    };
    const double z = bail.z + 1;
    bar({0, 1238, z}, {3.2, 22, 2.0});
    bar({0, 1244, z + 0.3}, {12.5, 3.2, 2.0});
    for (size_t i = cross; i < m.p.size(); ++i) m.p[i].z += chestFront(0, m.p[i].y) - chestFront(0, 1262);
    std::vector<V> ring;
    for (int i = 0; i <= 10; ++i) ring.push_back(V{0, 1262 + 4 * std::sin(tau * i / 10), z + 3 * std::cos(tau * i / 10)});
    rope(m, ring, [](double) { return 1.2; }, 6, 14, {0.02, 0.02, 0}, {0.1, 0.3, 0});
    return m;
}

// The star is clipped to the hair over her right temple.
struct StarFrame { V at, x, y, n; };

inline StarFrame starFrame() {
    const V n = avatar::unit(V{-0.8, 0.08, 0.6}), x = avatar::unit(avatar::cross(V{0, 1, 0}, n));
    return {{-104.5, 1550, 79}, x, avatar::cross(n, x), n};
}

inline Mesh buildStar() {
    Mesh m{"HairStar"};
    const auto [at, x, y, n] = starFrame();
    Loop rim, mid;
    for (int i = 0; i < 16; ++i) {
        const double a = tau * i / 16, r = i % 8 == 0 ? 17.5 : i % 8 == 4 ? 24 : i % 4 == 2 ? 6.8 : 9.4;
        const V d = x * std::cos(a) + y * std::sin(a);
        rim.push_back(m.add(at + d * r, {0.7 + 0.01 * r * std::cos(a), 0.5 + 0.015 * r * std::sin(a), 0}));
        mid.push_back(m.add(at + d * (r * 0.3) + n * 4.6, {0.7 + 0.003 * r * std::cos(a), 0.5 + 0.0045 * r * std::sin(a), 0}));
    }
    m.strip(rim, mid);
    m.gridCap(mid, 0.8);
    m.gridCap(rim);
    rope(m, {at - x * -6 - n * 1.0, at + x * -16 - n * 1.5, at + x * -31 - n * 4}, [](double) { return 1.7; }, 6, 8, {0.9, 0.1, 0}, {0.98, 0.9, 0});
    return m;
}

}
