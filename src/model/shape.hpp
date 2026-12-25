#pragma once
#include "topology_kit.hpp"
#include <functional>

namespace vesper {
using avatar::Grid;
using avatar::Loop;
using avatar::Mesh;
using avatar::V;
using avatar::pi;
using avatar::topology_kit::smoothstep;
using avatar::tau;

using Curve = std::vector<std::pair<double, double>>;

inline double sample(const Curve& c, double x) {
    if (x <= c.front().first) return c.front().second;
    if (x >= c.back().first) return c.back().second;
    size_t i = 1;
    while (c[i].first < x) ++i;
    const auto slope = [&](size_t k) {
        const size_t a = k ? k - 1 : k, b = std::min(k + 1, c.size() - 1);
        return (c[b].second - c[a].second) / (c[b].first - c[a].first);
    };
    const double h = c[i].first - c[i - 1].first, t = (x - c[i - 1].first) / h, t2 = t * t, t3 = t2 * t;
    return (2 * t3 - 3 * t2 + 1) * c[i - 1].second + (t3 - 2 * t2 + t) * h * slope(i - 1)
         + (3 * t2 - 2 * t3) * c[i].second + (t3 - t2) * h * slope(i);
}

struct Section { double w, front, back, n = 2.2; };
inline V onSection(const Section& s, double a, double y) {
    const double e = 2 / s.n;
    return {s.w * avatar::power(std::sin(a), e), y, (s.front + s.back) / 2 + (s.front - s.back) / 2 * avatar::power(std::cos(a), e)};
}

// Tube through a point function; the seam column is duplicated so it can carry its own UV.
inline Grid tube(Mesh& m, int cols, int rows, const std::function<V(double, double)>& at, V uv0 = {0, 0, 0}, V uv1 = {1, 1, 0}, bool flip = false) {
    Grid g;
    for (int r = 0; r < rows; ++r) {
        Loop row;
        const double t = double(r) / (rows - 1);
        for (int c = 0; c <= cols; ++c)
            row.push_back(m.add(at(double(c % cols) / cols, t), {avatar::mix(uv0.x, uv1.x, double(c) / cols), avatar::mix(uv0.y, uv1.y, t), 0}));
        g.push_back(row);
    }
    for (int r = 0; r + 1 < rows; ++r) m.strip(g[flip ? r + 1 : r], g[flip ? r : r + 1], false);
    return g;
}

inline void shell(Mesh& m, const Grid& outer, const Grid& inner) {
    const auto border = [](const Grid& g) {
        Loop l(g[0]);
        for (size_t r = 1; r < g.size(); ++r) l.push_back(g[r].back());
        for (int c = int(g[0].size()) - 2; c >= 0; --c) l.push_back(g.back()[c]);
        for (int r = int(g.size()) - 2; r > 0; --r) l.push_back(g[r][0]);
        return l;
    };
    for (size_t r = 0; r + 1 < outer.size(); ++r) {
        m.strip(outer[r], outer[r + 1], false);
        m.strip(inner[r + 1], inner[r], false);
    }
    m.strip(border(inner), border(outer));
}

inline V along(const std::vector<V>& path, double t) {
    Curve x, y, z;
    double l = 0;
    for (size_t i = 0; i < path.size(); ++i) {
        if (i) l += std::sqrt(avatar::mag2(path[i] - path[i - 1]));
        x.push_back({l, path[i].x});
        y.push_back({l, path[i].y});
        z.push_back({l, path[i].z});
    }
    return {sample(x, t * l), sample(y, t * l), sample(z, t * l)};
}

inline void rope(Mesh& m, const std::vector<V>& path, const std::function<double(double)>& radius, int cols, int rows, V uv0, V uv1) {
    std::vector<V> points;
    std::vector<double> radii;
    for (int r = 0; r < rows; ++r) {
        points.push_back(along(path, double(r) / (rows - 1)));
        radii.push_back(radius(double(r) / (rows - 1)));
    }
    const int first = m.num();
    avatar::cord(m, points, radii, cols);
    for (int i = 0; i < m.num() - first; ++i) {
        const double u = 1 - std::abs(2.0 * (i % cols) / cols - 1), t = std::min(1.0, double(i / cols) / (rows - 1));
        m.uv[first + i] = {avatar::mix(uv0.x, uv1.x, u), avatar::mix(uv0.y, uv1.y, t), 0};
    }
}

struct ArmSection { double x, y, ry, rz, z; };

// Side is +1 for her left; the turn order matches the loop that Mesh::hole returns.
inline V armPoint(const ArmSection& k, double side, double turn) {
    const double a = -pi / 2 + side * (pi / 4 - tau * turn);
    return {side * k.x, k.y + k.ry * std::sin(a), k.z + k.rz * std::cos(a)};
}

inline Loop armRing(Mesh& m, const ArmSection& k, double side, int n) {
    Loop l;
    for (int i = 0; i < n; ++i) l.push_back(m.add(armPoint(k, side, double(i) / n)));
    return l;
}

}
