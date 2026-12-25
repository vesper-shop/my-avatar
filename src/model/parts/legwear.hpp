#pragma once
#include "../shape.hpp"

namespace vesper {

struct LegKey { double x, hw, z, hd; };

inline LegKey legAt(double y) {
    static const Curve x{{180, 72}, {290, 76}, {350, 79}, {413, 80}, {450, 78}, {475, 74}, {507, 69}, {550, 71}, {600, 76}, {650, 79}, {748, 78}};
    static const Curve w{{180, 28}, {240, 31}, {290, 37}, {325, 41}, {350, 44}, {400, 49}, {450, 46.5}, {500, 48}, {550, 50}, {600, 57.5}, {650, 64.5}, {748, 71}};
    static const Curve z{{180, -34}, {290, -33}, {360, -28}, {413, -20}, {470, -9}, {507, -2}, {550, 1}, {668, 1}, {748, -6}};
    static const Curve d{{180, 33}, {240, 34}, {290, 37}, {360, 46}, {413, 51}, {470, 49}, {507, 50}, {550, 56}, {610, 64}, {668, 71}, {748, 84}};
    return {sample(x, y), sample(w, y), sample(z, y), sample(d, y)};
}

inline Mesh buildLeggings() {
    Mesh m{"Leggings"};
    const int n = 28;
    Loop prev;
    for (const auto& [y, w, f, b] : std::vector<std::array<double, 4>>{{872, 134, 90, -98}, {840, 140, 94, -106}, {806, 145, 94, -110}, {772, 147, 90, -104}}) {
        Loop l;
        for (int c = 0; c < n; ++c) l.push_back(m.add(onSection({w, f, b, 2.2}, tau * c / n, y)));
        if (!prev.empty()) m.strip(l, prev);
        prev = l;
    }
    Loop crotch;
    for (double t : {0.25, 0.5, 0.75}) crotch.push_back(m.add({0, 768 - 18 * std::sin(pi * t), avatar::mix(m.p[prev[0]].z, m.p[prev[n / 2]].z, t)}));
    for (int side = 0; side < 2; ++side) {
        Loop leg;
        for (int c = 0; c <= n / 2; ++c) leg.push_back(prev[side ? (n - c) % n : c]);
        for (int i = 2; i >= 0; --i) leg.push_back(crotch[i]);
        const int k = int(leg.size());
        std::vector<double> a0;
        const auto top = legAt(748);
        double last = 0;
        for (int i : leg) {
            double a = std::atan2((side ? -1 : 1) * m.p[i].x - top.x, m.p[i].z - top.z);
            while (!a0.empty() && a < last - pi) a += tau;
            a0.push_back(last = a);
        }
        for (const double y : {738., 712., 680., 645., 610., 575., 545., 522., 500., 478., 450., 415., 380., 345., 310., 275., 240., 200.}) {
            const auto q = legAt(y);
            const double even = smoothstep(738, 660, y);
            Loop l;
            for (int i = 0; i < k; ++i) {
                const double a = avatar::mix(a0[i], a0[0] + tau * i / k, even);
                l.push_back(m.add({(side ? -1 : 1) * (q.x + q.hw * std::sin(a)), y, q.z + q.hd * std::cos(a)}));
            }
            m.strip(l, leg);
            leg = l;
        }
    }
    m.subdivide(1);
    return m;
}

inline Mesh buildSocks() {
    Mesh m{"Socks"};
    for (double s : {-1.0, 1.0})
        tube(m, 56, 30, [&](double u, double t) {
            const double a = u * tau + pi, y = t < 0.1 ? avatar::mix(284.0, 297.0, t / 0.1) : avatar::mix(297.0, 186.0, (t - 0.1) / 0.9);
            const auto q = legAt(y);
            static const Curve slouch{{186, 5}, {200, 6}, {212, 12.5}, {224, 7}, {238, 14}, {252, 8.5}, {268, 12}, {284, 9.5}, {297, 9}};
            const double out = (t < 0.1 ? 5.0 : sample(slouch, y + 4 * std::sin(a * 2 + s))) + 0.9 * std::cos(a * 28) * smoothstep(0.02, 0.12, t);
            return V{s * (q.x + (q.hw + out) * std::sin(a)), y, q.z + (q.hd + out) * std::cos(a)};
        }, {s < 0 ? 0.01 : 0.51, 0.02, 0}, {s < 0 ? 0.49 : 0.99, 0.98, 0}, s > 0);
    return m;
}

inline V bootPoint(double a, double y, double grow) {
    static const Curve front{{0, 139}, {42, 139}, {54, 138}, {64, 134}, {73, 125}, {81, 108}, {87, 86}, {96, 62}, {110, 45}, {130, 31}, {152, 24}, {203, 20}};
    static const Curve back{{0, -84}, {40, -84}, {65, -86}, {90, -83}, {130, -77}, {203, -79}};
    static const Curve ball{{0, 49}, {50, 49}, {66, 47}, {80, 42}, {94, 38}, {125, 37}, {203, 40}};
    static const Curve heel{{0, 40}, {50, 40}, {70, 41}, {110, 37}, {203, 40}};
    const double f = sample(front, y) + grow, b = sample(back, y) - grow, mid = (f + b) / 2;
    const double z = mid + (f - b) / 2 * avatar::power(std::cos(a), 0.88);
    const double w = avatar::mix(sample(heel, y), sample(ball, y), smoothstep(-40, 55, z)) + grow;
    return {w * avatar::power(std::sin(a), 0.86), y, z};
}

inline Mesh buildBoots() {
    Mesh m{"Boots"};
    for (double s : {-1.0, 1.0}) {
        const double u0 = s < 0 ? 0.0 : 0.5;
        const auto place = [&](V p) {
            const double yaw = 0.07 * smoothstep(200, 60, p.y);
            return V{s * (65 + 8 * smoothstep(60, 200, p.y) + p.x * std::cos(yaw) + (p.z + 30) * std::sin(yaw)), p.y, (p.z + 30) * std::cos(yaw) - p.x * std::sin(yaw) - 30};
        };
        tube(m, 48, 32, [&](double u, double t) {
            static const Curve ys{{0, 34}, {0.1, 45}, {0.2, 55}, {0.3, 65}, {0.4, 75}, {0.5, 85}, {0.6, 101}, {0.7, 130}, {0.8, 166}, {0.9, 203}, {0.92, 204}, {1, 184}};
            const double a = u * tau + pi, y = sample(ys, t);
            const double crease = 2.4 * smoothstep(92, 106, y) * smoothstep(166, 136, y) * std::sin(y / 5.5 + 1.5 * std::cos(a));
            return place(bootPoint(a, y, t > 0.91 ? -2.5 : crease));
        }, {u0 + 0.01, 0.02, 0}, {u0 + 0.49, 0.6, 0}, s < 0);
        const int cols = 72;
        const Grid sole = tube(m, cols, 10, [&](double u, double t) {
            static const Curve ys{{0, 8}, {0.11, 0}, {0.22, 5}, {0.33, 11}, {0.44, 14}, {0.55, 18}, {0.78, 37}, {0.89, 42}, {1, 43}};
            // The tread runs around a recessed floor, cut into square lugs; the sole rises towards the heel and drops straight down to it.
            static const double lugAt[6] = {0, 1.8, 2, 3.3, 4.6, 5.8};
            const int column = int(std::lround(u * cols)), k = column % 6;
            const double a = tau * (column - k + lugAt[k]) / cols + pi, y = sample(ys, t);
            const bool floor = t < 0.1, notch = t < 0.25 && k < 2;
            V p = bootPoint(a, y, floor ? -3 : notch ? 1 : t > 0.95 ? -4 : 6.5);
            const double arch = std::max(20 * smoothstep(-22, -15, p.z) * smoothstep(30, 0, p.z), notch ? 7.0 : 0.0);
            p.y = std::max(p.y, arch * (1 - t) + p.y * t);
            return place(p);
        }, {u0 + 0.01, 0.64, 0}, {u0 + 0.49, 0.82, 0}, s < 0);
        Loop bottom;
        for (int c = 0; c < cols; ++c) bottom.push_back(m.add(m.p[sole[0][c]], {u0 + 0.25 + 0.2 * std::cos(tau * c / cols), 0.91 + 0.07 * std::sin(tau * c / cols), 0}));
        if (s > 0) std::reverse(bottom.begin(), bottom.end());
        m.gridCap(bottom);
    }
    return m;
}

}
