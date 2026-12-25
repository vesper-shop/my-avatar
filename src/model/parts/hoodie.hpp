#pragma once
#include "../shape.hpp"
#include "texture_bake.hpp"

namespace vesper {

inline Section hoodieSection(double y) {
    static const Curve w{{829, 168}, {860, 172}, {889, 170}, {906, 178}, {928, 181}, {975, 173}, {1028, 161}, {1095, 154}, {1166, 152}, {1260, 151}, {1334, 150}};
    static const Curve f{{829, 136}, {860, 140}, {889, 141}, {906, 154}, {928, 158}, {975, 151}, {1028, 141}, {1095, 138}, {1166, 139}, {1205, 138}, {1240, 128}, {1270, 113}, {1296, 97}, {1340, 78}};
    static const Curve b{{829, -114}, {860, -116}, {889, -114}, {906, -122}, {928, -124}, {975, -116}, {1028, -103}, {1095, -100}, {1166, -106}, {1240, -108}, {1300, -98}, {1365, -78}};
    return {sample(w, y), sample(f, y), sample(b, y), 2.25};
}

inline double chestFront(double x, double y) {
    const Section s = hoodieSection(y);
    const double r = std::min(1.0, std::abs(x) / s.w);
    return (s.front + s.back) / 2 + (s.front - s.back) / 2 * std::pow(1 - std::pow(r, s.n), 1 / s.n);
}

inline ArmSection sleeveAt(double x) {
    static const Curve cy{{150, 1250}, {330, 1248}, {478, 1246}, {503, 1243}, {553, 1242}};
    static const Curve ry{{150, 84}, {172, 79}, {200, 73}, {240, 67}, {285, 61}, {330, 57}, {375, 54.5}, {415, 53}, {450, 54}, {478, 55}, {493, 50}, {503, 38}, {509, 34}, {553, 33.5}};
    static const Curve rz{{150, 62}, {200, 64}, {285, 60}, {375, 54}, {450, 53}, {478, 54}, {493, 49}, {503, 37}, {509, 33}, {553, 32.5}};
    static const Curve cz{{150, -12}, {240, -18}, {553, -22}};
    return {x, sample(cy, x), sample(ry, x), sample(rz, x), sample(cz, x)};
}

inline void foldHoodie(Mesh& m) {
    const auto n = avatar::tex_bake::detail::computeVertexNormals(m);
    for (int i = 0; i < m.num(); ++i) {
        V& p = m.p[i];
        const double x = std::abs(p.x), s = p.x < 0 ? -1 : 1;
        double d = 0;
        if (x > 165) {
            const auto k = sleeveAt(x);
            const double a = std::atan2(p.z - k.z, p.y - k.y), on = smoothstep(165, 215, x) * smoothstep(502, 488, x);
            d += on * 3.4 * std::sin(x / 15.5 + 1.7 * std::sin(a + 0.6 * s) + s) * (0.45 + 0.55 * std::sin(a * 1.0 + x / 60.0 + 1.1));
            d += on * smoothstep(400, 470, x) * 3.0 * std::sin(x / 7.5 + 2.2 * std::cos(a));
            d += smoothstep(508, 514, x) * smoothstep(551, 546, x) * 0.7 * std::sin(a * 22);
        } else {
            const double a = std::atan2(p.x, p.z);
            d += smoothstep(893, 903, p.y) * smoothstep(985, 915, p.y) * 3.2 * std::sin(a * 13 + 1.2 * std::sin(a * 5));
            const double pull = smoothstep(1000, 1090, p.y) * smoothstep(1215, 1150, p.y) * smoothstep(70, 130, x);
            d += pull * 4.2 * std::sin((p.y - x * 1.1) / 17.0 + (p.z > 0 ? 0 : 1.4));
            d += smoothstep(930, 990, p.y) * smoothstep(1120, 1040, p.y) * 2.6 * std::sin(p.y / 26.0 + p.x / 38.0 + 0.8 * std::sin(p.x / 21.0));
        }
        p += n[i] * d;
    }
}

struct Hoodie {
    Mesh cloth{"Hoodie"}, hood{"Hoodie_Hood"}, lining{"Hoodie_Lining"}, trim{"Hoodie_Trim"};
};

inline Mesh buildHoodieCloth() {
    Mesh m{"Hoodie"};
    const int cols = 40, armRows = 6, armFirst = 7, armLast = 13;
    const std::vector<double> lower{829, 846, 868, 884, 890, 897, 908, 928, 955, 990, 1028, 1065, 1100, 1134, 1166};
    Grid g;
    const auto ring = [&](const std::function<V(double)>& f) {
        Loop l;
        for (int c = 0; c < cols; ++c) l.push_back(m.add(f(tau * c / cols)));
        return l;
    };
    const auto inset = [](Section s, double d) { return Section{s.w - d, s.front - d, s.back + d, s.n}; };
    extend(m, g, ring([&](double a) { return onSection(inset(hoodieSection(868), 9), a, 866); }));
    extend(m, g, ring([&](double a) { return onSection(inset(hoodieSection(829), 7), a, 832); }));
    for (double y : lower) extend(m, g, ring([&](double a) { return onSection(hoodieSection(y), a, y); }));
    const int arm0 = int(g.size()) - 1;
    const auto height = [&](double t, double a) {
        const double side = 1166 + 168 * t, front = 1166 + 109 * t, back = 1166 + 142 * t, c = std::cos(a);
        return avatar::mix(side, c > 0 ? front : back, c * c);
    };
    for (int r = 1; r <= armRows; ++r)
        extend(m, g, ring([&](double a) {
            const double y = height(double(r) / armRows, a);
            return onSection(hoodieSection(y), a, y);
        }));
    const int arm1 = int(g.size()) - 1;
    for (int r = 1; r <= 4; ++r) {
        const double t = r / 4.0;
        extend(m, g, ring([&](double a) {
            const double c = std::cos(a), neckY = avatar::mix(1356.0, c > 0 ? 1290.0 : 1352.0, c * c);
            const V top = m.p[g[arm1][int(std::lround(a / tau * cols))]], neck = onSection({76, 96, -84, 2.1}, a, neckY);
            V p = avatar::mix(top, neck, t);
            p.y += 7 * std::sin(pi * t) * (1 - c * c);
            return p;
        }));
    }
    std::vector<bool> pinned(m.p.size());
    std::vector<Loop> rims;
    for (double side : {1.0, -1.0}) {
        rims.push_back(m.hole(g, arm0, arm1, side > 0 ? armFirst : cols - armLast, armLast - armFirst));
        for (size_t i = 0; i < rims.back().size(); ++i) {
            V p = armPoint(sleeveAt(150), side, double(i) / rims.back().size());
            p.x -= side * 4 * (p.y - 1250) / 84;
            m.p[rims.back()[i]] = p;
            pinned[rims.back()[i]] = true;
        }
    }
    std::vector<std::vector<int>> near(m.p.size());
    for (const auto& f : m.faces)
        for (int i = 0; i < 4; ++i) {
            near[f[i]].push_back(f[(i + 1) % 4]);
            near[f[(i + 1) % 4]].push_back(f[i]);
        }
    std::vector<bool> move(m.p.size(), false);
    for (int r = arm0 - 2; r < int(g.size()) - 1; ++r)
        for (int c = 0; c < cols; ++c)
            for (int k : {c, (cols - c) % cols})
                if (k >= armFirst - 3 && k <= armLast + 3 && !pinned[g[r][c]] && !near[g[r][c]].empty()) move[g[r][c]] = true;
    for (int pass = 0; pass < 14; ++pass) {
        auto next = m.p;
        for (size_t i = 0; i < m.p.size(); ++i) {
            if (!move[i]) continue;
            V s{};
            for (int j : near[i]) s += m.p[j];
            next[i] = avatar::mix(m.p[i], s / double(near[i].size()), 0.5);
        }
        m.p = next;
    }
    for (int side = 0; side < 2; ++side) {
        const size_t first = m.cursor();
        Loop prev = rims[side];
        const auto sleeve = [&](double x, double shrink) {
            ArmSection k = sleeveAt(x);
            k.ry -= shrink;
            k.rz -= shrink;
            const Loop l = armRing(m, k, side ? -1 : 1, int(prev.size()));
            m.strip(prev, l);
            prev = l;
        };
        for (double x : {172., 196., 222., 250., 280., 311., 342., 373., 403., 432., 457., 478., 492., 501., 506., 520., 540., 553.}) sleeve(x, 0);
        sleeve(551, 4);
        sleeve(520, 5);
        m.mark(first, 1 + side);
    }
    m.compact();
    m.subdivide(1);
    foldHoodie(m);
    return m;
}

inline double clothFront(const Hoodie& h, double x, double y) {
    double z = chestFront(x, y);
    for (const Mesh* m : {&h.cloth, &h.hood, &h.lining})
        for (const V& p : m->p)
            if (p.z > z && std::hypot(std::abs(p.x) - std::abs(x), p.y - y) < 13) z = p.z;
    return z;
}

// The pocket reaches from the hem band to the waist and narrows upwards.
constexpr double pocketLow = 890, pocketTop = 1027;
inline double pocketHalf(double y) {
    const double t = (y - pocketLow) / (pocketTop - pocketLow);
    return t < 0.25 ? 134 : avatar::mix(134.0, 90.0, (t - 0.25) / 0.75);
}

inline Hoodie buildHoodie() {
    Hoodie h;
    h.cloth = buildHoodieCloth();
    struct HoodRing { double w, front, back, yFront, ySide, yBack; };
    const std::vector<HoodRing> k{{60, 74, -62, 1268, 1302, 1312}, {67, 83, -72, 1288, 1354, 1360}, {77, 89, -86, 1293, 1373, 1380},
        {93, 97, -108, 1294, 1379, 1386}, {115, 104, -131, 1291, 1370, 1370}, {135, 108, -147, 1287, 1344, 1326}, {139, 107, -147, 1282, 1326, 1270}, {127, 98, -125, 1276, 1318, 1238}};
    const auto hood = [&](double u, double t) {
        const double a = u * tau + pi;
        const auto c = [&](double HoodRing::*f) {
            Curve q;
            for (size_t i = 0; i < k.size(); ++i) q.push_back({double(i), k[i].*f});
            return sample(q, t * (k.size() - 1));
        };
        const double s = std::sin(a), co = std::cos(a), side = c(&HoodRing::ySide);
        const double y = co > 0 ? avatar::mix(c(&HoodRing::yFront), side, std::pow(std::abs(s), 0.95)) : avatar::mix(side, c(&HoodRing::yBack), co * co);
        V p = onSection({c(&HoodRing::w), c(&HoodRing::front), c(&HoodRing::back), 2.1}, a, y);
        const double soft = smoothstep(0.45, 0.65, t) * smoothstep(0.99, 0.85, t) * smoothstep(0.12, 0.5, std::abs(s) + (co < 0 ? 1 : 0));
        p.y += soft * 3.0 * std::sin(a * 7 + t * 9);
        return p;
    };
    // The rim sits a third of the way along, between the lining and the outside.
    tube(h.lining, 72, 9, [&](double u, double t) { return hood(u, t / 3); }, {0, 0, 0}, {1, 1, 0}, true);
    tube(h.hood, 72, 17, [&](double u, double t) { return hood(u, (1 + 2 * t) / 3); }, {0, 0, 0}, {1, 1, 0}, true);

    const int pc = 22, pr = 12;
    const auto pocket = [&](double lift) {
        Grid g;
        for (int r = 0; r <= pr; ++r) {
            const double t = double(r) / pr, y = avatar::mix(pocketLow, pocketTop, t), half = pocketHalf(y);
            Loop row;
            for (int c = 0; c <= pc; ++c) {
                const double x = half * (2.0 * c / pc - 1), edge = std::min({double(c), double(pc - c), double(r), double(pr - r)});
                row.push_back(h.trim.add({x, y, chestFront(x, y) + 4 + lift * (edge > 0 ? 1.0 : 0.45)}, {0.02 + 0.5 * c / pc, 0.5 - 0.48 * t, 0}));
            }
            g.push_back(row);
        }
        return g;
    };
    const Grid top = pocket(3), low = pocket(-10);
    shell(h.trim, low, top);

    // The cords come out of two eyelets in the hood.
    for (double s : {-1.0, 1.0}) {
        std::vector<V> path;
        for (double y : {1297., 1288., 1262., 1230., 1195., 1160.}) {
            const double x = s * (41 + 4 * smoothstep(1290, 1160, y));
            path.push_back({x, y, clothFront(h, x, y) + (y > 1290 ? 0 : 6)});
        }
        const double u = s < 0 ? 0.56 : 0.66;
        rope(h.trim, path, [](double t) { return t > 0.86 ? 3.5 : 4.2; }, 10, 22, {u, 0.02, 0}, {u + 0.08, 0.98, 0});
        std::vector<V> eyelet;
        const double cz = clothFront(h, s * 41, 1299);
        for (int i = 0; i <= 12; ++i) eyelet.push_back({s * 41 + 5.6 * std::cos(tau * i / 12), 1299 + 5.6 * std::sin(tau * i / 12), cz + 3 - 2 * std::sin(tau * i / 12)});
        rope(h.trim, eyelet, [](double) { return 1.3; }, 6, 20, {s < 0 ? 0.78 : 0.88, 0.02, 0}, {s < 0 ? 0.86 : 0.96, 0.4, 0});
    }
    return h;
}

}
