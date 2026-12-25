#pragma once
#include "hair_template.hpp"
#include "head.hpp"
#include "../shape.hpp"

namespace vesper {
inline double hairHalfWidth(double y) {
    static const Curve c{{930, 225}, {1020, 243}, {1100, 256}, {1176, 242}, {1244, 212}, {1300, 184}, {1345, 162}, {1400, 144},
                         {1450, 135}, {1505, 128}, {1570, 121}, {1610, 108}, {1626, 98}, {1640, 86}, {1650, 74}, {1658, 60}, {1664, 46}, {1668, 33}, {1670.5, 20}, {1671.6, 8}, {1672, 1}};
    return sample(c, y);
}
inline double hairBackZ(double y) {
    static const Curve c{{930, -228}, {1028, -246}, {1123, -244}, {1218, -222}, {1313, -189}, {1360, -174}, {1407, -162},
                         {1450, -153}, {1502, -146}, {1549, -140}, {1600, -126}, {1620, -114},
                         {1634, -101}, {1646, -86}, {1656, -70}, {1664, -55}, {1668, -45}, {1670.5, -36}, {1672, -26}};
    return sample(c, y);
}
inline double hairSideZ(double y) {
    static const Curve c{{930, -140}, {1100, -128}, {1250, -108}, {1336, -86}, {1385, -78}, {1440, -72}, {1475, -68}, {1505, -56}, {1540, -24}, {1575, 4}, {1620, 6}, {1668, 0}};
    return sample(c, y);
}
inline double hairFrontZ(double y) {
    static const Curve c{{1420, 118}, {1500, 123}, {1540, 125}, {1575, 121}, {1610, 106}, {1638, 84}, {1650, 70}, {1662, 50}, {1668, 32}, {1670.5, 20}, {1671.6, 10}, {1672, 3}};
    return sample(c, y);
}

inline V backPoint(double phi, double y, double lift) {
    const double a = phi * avatar::pi / 2, side = hairSideZ(y), w = hairHalfWidth(y), d = hairBackZ(y) - side;
    // All locks start from a short parting on the crown, where the outer ones lie on top.
    const double crown = smoothstep(1615, 1670, y);
    const V n = avatar::unit(V{std::sin(a) / w, 0, std::cos(a) / d});
    return V{w * std::sin(a), y + 0.12 * lift * crown, side + d * std::cos(a)} + n * (lift * (1 - crown));
}

inline V hairOutward(V p) {
    const double z = p.z + 120 * smoothstep(8, 60, p.z) * smoothstep(1460, 1150, p.y);
    return avatar::unit(V{p.x, 1.15 * std::max(0.0, p.y - 1545), z});
}

// The colour follows the height, so neighbouring locks turn from dark to gold on one line. The roots keep clear of the texture's
// edge, where the gold of the tips would bleed in.
inline double hairV(double y, double reach) {
    static const Curve c{{0, 0.06}, {0.66, 0.55}, {0.8, 0.9}, {1.1, 0.98}};
    return sample(c, (1680 - y) / reach);
}

struct LockPoint { V p; double width; };

// The hair atlas holds one painted card per kind of lock; the engine keeps the eighth for a dye.
enum Card { scalpCard, backCard, underCard, frontCard, thinCard, bangCard };
constexpr int cards = 8;

struct LockStyle {
    double thick = 7;
    int card = backCard;
    int rings = 20;
    double curvature = 115;
    double reach = 720;
};

struct HairPack {
    Mesh base{"Hair_Base"}, dynamic{"Hair_Dynamic"};
    std::vector<V> normals, cores;
    std::vector<int> strands;
    int count = 0;
};

inline void addLock(HairPack& h, const std::vector<LockPoint>& key, const LockStyle& s) {
    Mesh& m = h.dynamic;
    std::vector<double> at{0};
    for (size_t i = 1; i < key.size(); ++i) at.push_back(at.back() + std::sqrt(avatar::mag2(key[i].p - key[i - 1].p)));
    Curve cx, cy, cz, cw;
    for (size_t i = 0; i < key.size(); ++i) {
        cx.push_back({at[i], key[i].p.x});
        cy.push_back({at[i], key[i].p.y});
        cz.push_back({at[i], key[i].p.z});
        cw.push_back({at[i], key[i].width});
    }
    const auto pos = [&](double l) { return V{sample(cx, l), sample(cy, l), sample(cz, l)}; };
    static const double profile[8][2] = {{-1, 0}, {-0.62, 0.66}, {0, 1}, {0.62, 0.66}, {1, 0}, {0.55, -0.35}, {0, -0.5}, {-0.55, -0.35}};
    const double total = at.back(), mirror = h.count % 2 ? -1 : 1;
    const auto cap = [&](const Loop& ring, V core) {
        m.gridCap(ring);
        h.normals.resize(m.p.size(), hairOutward(core));
        h.cores.resize(m.p.size(), core);
        h.strands.resize(m.p.size(), h.count);
    };
    Loop prev;
    for (int i = 0; i < s.rings; ++i) {
        // Rings lie closer together at the crown and in the curls.
        const double t = double(i) / (s.rings - 1), l = total * (t - 0.6 * std::sin(tau * t) / tau);
        const V p = pos(l), tan = avatar::unit(pos(std::min(total, l + 2)) - pos(std::max(0.0, l - 2)));
        const V out = hairOutward(p), side = avatar::unit(avatar::cross(tan, out)), nrm = avatar::unit(avatar::cross(side, tan));
        const double w = std::max(0.7, sample(cw, l) / 2), crown = smoothstep(1600, 1662, p.y);
        // Locks thin out with their width, and lie flat where they meet at the crown.
        const double thick = std::max(0.5, s.thick * std::min(1.0, w / (1.8 * s.thick)) * (1 - 0.9 * crown));
        Loop ring;
        for (const auto& q : profile) {
            const double sx = q[0] * w;
            ring.push_back(m.add(p + side * sx + nrm * (thick * q[1] - sx * sx / (2 * s.curvature)),
                                 {(s.card + 0.5 + 0.47 * mirror * q[0]) / cards, hairV(p.y, s.reach), 0}));
            h.normals.push_back(avatar::unit((nrm + side * q[0]) * (0.5 * (1 - crown)) + out * 0.5) * (q[1] < -0.01 ? -1.0 : 1.0));
            h.cores.push_back(p);
            h.strands.push_back(h.count);
        }
        if (prev.empty()) cap(ring, p);
        else m.strip(prev, ring);
        prev = ring;
    }
    cap(prev, h.cores.back());
    ++h.count;
}

// Closed sheet deep under the back locks; it ends at the hood, where the locks part.
inline void addBackSheet(HairPack& h) {
    Mesh& m = h.dynamic;
    const int cols = 40, rows = 20;
    const auto grid = [&](double lift) {
        avatar::Grid g;
        for (int r = 0; r < rows; ++r) {
            Loop row;
            for (int c = 0; c <= cols; ++c) {
                const double phi = 2.0 * c / cols - 1, t = double(r) / (rows - 1);
                const double y = 1660 - (1660 - 1380 - 12 * std::sin(phi * 23)) * std::pow(t, 1.35);
                const V p = backPoint(phi, y, lift);
                row.push_back(m.add(p, {(underCard + 0.08 + 0.84 * (c % 10) / 10.0) / cards, hairV(y, 720), 0}));
                h.normals.push_back(hairOutward(p) * (lift < -20 ? -1.0 : 1.0));
                h.cores.push_back(p);
                h.strands.push_back(h.count + c);
            }
            g.push_back(row);
        }
        return g;
    };
    const auto outer = grid(-17), inner = grid(-22);
    shell(m, outer, inner);
    h.count += cols + 1;
}

// A back lock follows the head from its root and swings into its own curved tip.
struct BackLock {
    double root, share, lift;
    std::vector<std::pair<double, double>> tail;
};

inline void addBackLock(HairPack& h, const BackLock& lock, double side, const LockStyle& style) {
    const double tip = lock.tail.back().second;
    std::vector<LockPoint> keys;
    const auto key = [&](double phi, double y) {
        const double arc = 1.35 * std::hypot(hairHalfWidth(y), hairBackZ(y) - hairSideZ(y)) * lock.share;
        const double width = y > 1600 ? arc : arc * std::pow(std::min(1.0, (y - tip) / 190), 0.75);
        keys.push_back({backPoint(side * phi, y, lock.lift), std::clamp(width, 1.5, 78.0)});
    };
    for (double y : {1672.0, 1670.5, 1668.0, 1664.0, 1657.0, 1647.0, 1633.0, 1615.0, 1590.0, 1540.0, 1470.0, 1400.0}) key(lock.root, y);
    for (const auto& [phi, y] : lock.tail) key(phi, y);
    addLock(h, keys, style);
}

inline void addBackHair(HairPack& h) {
    addBackSheet(h);
    static const std::vector<BackLock> under{
        {0.14, 0.24, -9, {{0.12, 1310}, {0.09, 1220}, {0.11, 1130}, {0.13, 1050}, {0.09, 985}, {0.14, 940}}},
        {0.39, 0.26, -8, {{0.35, 1310}, {0.29, 1220}, {0.27, 1130}, {0.32, 1050}, {0.28, 995}, {0.35, 958}}},
        {0.62, 0.26, -9, {{0.59, 1310}, {0.53, 1220}, {0.48, 1130}, {0.51, 1060}, {0.43, 1005}, {0.5, 972}}},
        {0.85, 0.26, -8, {{0.83, 1310}, {0.77, 1220}, {0.7, 1130}, {0.68, 1080}, {0.56, 1025}, {0.62, 990}}}};
    static const std::vector<BackLock> over{
        {0.27, 0.3, 4, {{0.2, 1310}, {0.14, 1220}, {0.17, 1130}, {0.24, 1050}, {0.22, 985}, {0.15, 948}}},
        {0.5, 0.26, 0, {{0.46, 1310}, {0.41, 1220}, {0.38, 1130}, {0.43, 1050}, {0.4, 1000}, {0.29, 962}}},
        {0.72, 0.25, 5, {{0.7, 1310}, {0.64, 1220}, {0.58, 1130}, {0.59, 1070}, {0.49, 1020}, {0.4, 988}}},
        {0.89, 0.22, 0, {{0.88, 1310}, {0.84, 1220}, {0.79, 1130}, {0.81, 1085}, {0.66, 1035}, {0.69, 1005}, {0.82, 988}}},
        {0.98, 0.2, -2, {{0.98, 1310}, {0.97, 1220}, {0.98, 1130}, {1.0, 1080}, {0.94, 1040}, {0.76, 1012}}}};
    addBackLock(h, {0, 0.3, -2, {{-0.03, 1310}, {0.01, 1220}, {0.04, 1130}, {0.02, 1050}, {0.07, 985}, {0.1, 928}}}, 1, {11, backCard, 46, 95});
    for (double side : {-1.0, 1.0})
        for (const auto* layer : {&under, &over})
            for (size_t i = 0; i < layer->size(); ++i) {
                BackLock lock = (*layer)[i];
                const double shift = 9 * std::sin(i * 2.7 + side * 1.4);
                for (auto& [phi, y] : lock.tail) y += shift * smoothstep(1200, 1050, y);
                addBackLock(h, lock, side, {10, layer == &under ? underCard : backCard, layer == &under ? 34 : 44, 95});
            }
    // Loose strands lie over the locks and leave them near the tips.
    for (int i = 0; i < 5; ++i) {
        const double phi = -0.72 + 0.36 * i, sway = 0.05 * std::sin(i * 2.1 + 1);
        addBackLock(h, {phi, 0.05, 11, {{phi + sway, 1310}, {phi + 0.4 * sway, 1220}, {phi - 0.5 * sway, 1130}, {phi + 0.3 * sway, 1070},
                                          {phi + sway, 1015 + 20 * std::sin(i * 4.3)}}}, 1, {4, thinCard, 36, 200});
    }
    for (double s : {-1.0, 1.0}) {
        // Hair tucked behind the ear covers the nape from the side.
        addLock(h, {{{s * 104, 1575, -30}, 18}, {{s * 106, 1518, -60}, 40}, {{s * 102, 1470, -64}, 50}, {{s * 104, 1430, -67}, 54}, {{s * 116, 1392, -74}, 52}, {{s * 142, 1346, -92}, 46},
                    {{s * 160, 1300, -106}, 40}, {{s * 182, 1240, -118}, 34}, {{s * 204, 1170, -130}, 24}, {{s * 212, 1105, -138}, 1.5}}, {7, underCard, 34, 95});
        addLock(h, {{backPoint(s * 0.96, 1560, 2), 8}, {{s * 142, 1450, -58}, 11}, {{s * 168, 1385, -76}, 12}, {{s * 194, 1325, -94}, 12}, {{s * 214, 1262, -110}, 12},
                    {{s * 246, 1200, -126}, 12}, {{s * 262, 1150, -138}, 10}, {{s * 256, 1105, -144}, 1.5}}, {4, thinCard, 40, 200});
        addLock(h, {{backPoint(s * 0.9, 1540, 3), 8}, {{s * 146, 1420, -78}, 9}, {{s * 170, 1330, -104}, 10}, {{s * 208, 1235, -128}, 10},
                    {{s * 248, 1140, -148}, 10}, {{s * 272, 1080, -156}, 9}, {{s * 266, 1035, -160}, 1.5}}, {4, thinCard, 40, 200});
    }
}

// Keys are pixels of the front head view: position and width.
struct FrontKey { double x, y, w; };

inline void addBang(HairPack& h, const std::vector<FrontKey>& keys, double side, double lift, const LockStyle& style) {
    const double mm = 0.2755;
    const double root = (keys[0].x - 1024) * mm * side;
    std::vector<LockPoint> k{{{0.05 * root, 1671 + 0.05 * lift, 26 - 0.9 * std::abs(root)}, 6}, {{0.6 * root, 1668.5 + 0.05 * lift, 40}, 0.6 * mm * keys[0].w}};
    for (const auto& q : keys) {
        const double x = (q.x - 1024) * mm * side, y = 1385 + (1284.8 - q.y) * mm, r = std::min(1.0, std::abs(x) / std::min(hairHalfWidth(y), 103.0));
        k.push_back({{x, y, hairFrontZ(y) * std::pow(1 - std::pow(r, 2.4), 1 / 2.4) + lift}, q.w * mm});
    }
    addLock(h, k, style);
}

inline void addFrontHair(HairPack& h, const std::function<double(double, double)>& chestZ) {
    // The middle of the bangs sweeps to one side; an open notch on each side shows the forehead.
    addBang(h, {{1012, 300, 58}, {1000, 420, 110}, {1000, 560, 150}, {1012, 690, 140}, {1006, 780, 104}, {978, 845, 56}, {936, 884, 4}}, 1, 5, {7, bangCard, 24, 75});
    addBang(h, {{985, 302, 42}, {950, 430, 80}, {935, 570, 74}, {942, 690, 60}, {945, 780, 36}, {925, 850, 3}}, 1, 0, {6, bangCard, 22, 75});
    addBang(h, {{1045, 304, 48}, {1070, 430, 90}, {1090, 570, 110}, {1086, 690, 76}, {1064, 790, 40}, {1012, 879, 3}}, 1, 1, {6, bangCard, 22, 75});
    addBang(h, {{1060, 306, 42}, {1110, 430, 80}, {1128, 570, 66}, {1126, 680, 58}, {1106, 780, 36}, {1066, 864, 3}}, 1, 4, {6, bangCard, 22, 75});
    addBang(h, {{1050, 330, 11}, {1072, 420, 20}, {1080, 520, 28}, {1064, 620, 28}, {1025, 700, 18}, {978, 764, 3}}, 1, 12, {4, thinCard, 24, 110});
    for (double s : {-1.0, 1.0}) {
        const double d = s > 0 ? 0 : 8;
        addBang(h, {{1072, 312, 45}, {1138, 420, 84}, {1186, 560, 82}, {1214, 670, 62}, {1238, 760, 30}, {1242 + d, 826, 3}}, s, 3, {6, bangCard, 24, 80});
        addBang(h, {{1086, 318, 53}, {1182, 430, 100}, {1246, 570, 104}, {1284, 690, 76}, {1306, 785, 36}, {1324 - d, 852, 3}}, s, 7, {6.5, bangCard, 24, 80});
        const auto drape = [&](double x, double y, double z) { return V{s * x, y, y > 1325 ? z : std::max(z, chestZ(s * x, y) + 7)}; };
        // A broad lock covers the ear from the front and curls over the cheek, with a shorter one inside it.
        addLock(h, {{{s, 1670, 12}, 6}, {{s * 16, 1667, 40}, 18}, {{s * 38, 1658, 48}, 26}, {{s * 60, 1642, 54}, 34}, {{s * 90, 1602, 52}, 54},
                    {{s * 104, 1555, 44}, 56}, {{s * 108, 1510, 44}, 49},
                    {{s * 106, 1480, 48}, 40}, {{s * 99, 1457, 56}, 28}, {{s * 88, 1438, 66}, 15}, {{s * 74, 1424 - d / 2, 77}, 1.2}}, {6.5, frontCard, 34, 80});
        addLock(h, {{{s * 30, 1650, 56}, 7}, {{s * 74, 1610, 62}, 30}, {{s * 92, 1560, 60}, 36}, {{s * 95, 1510, 60}, 36}, {{s * 94, 1482, 63}, 35},
                    {{s * 89, 1462, 67}, 27}, {{s * 78, 1444 - d / 2, 74}, 1.5}}, {5.5, frontCard, 28, 80});
        // A temple lock closes the side of the forehead between the bangs and the ear.
        addLock(h, {{{s, 1670, 18}, 6}, {{s * 20, 1666, 46}, 18}, {{s * 62, 1638, 72}, 36}, {{s * 86, 1602, 80}, 62}, {{s * 95, 1565, 78}, 66}, {{s * 97, 1540, 70}, 46}, {{s * 95, 1514, 62}, 24},
                    {{s * 89, 1484, 58}, 1.2}}, {6, frontCard, 26, 80});
        // Between the front and the back hair a flat lock closes the crown.
        addLock(h, {{{s, 1670, -4}, 6}, {{s * 34, 1666.5, 6}, 30}, {{s * 56, 1656, 8}, 38}, {{s * 76, 1645, 8}, 44}, {{s * 101, 1602, 2}, 44},
                    {{s * 113, 1560, -8}, 30}, {{s * 115, 1520, -14}, 1.5}}, {5, frontCard, 22, 80});
        // Two locks fall over the chest and part above their tips.
        addLock(h, {{{s, 1670, 4}, 6}, {{s * 20, 1669, 24}, 18}, {{s * 48, 1658, 29}, 28}, {{s * 70, 1643, 30}, 35}, {{s * 102, 1600, 16}, 48}, {{s * 116, 1550, 8}, 48}, {{s * 118, 1490, 7}, 42},
                    {{s * 117, 1440, 16}, 40}, {{s * 116, 1405, 33}, 36}, {drape(116, 1375, 51), 34}, {drape(116, 1340, 66), 31}, {drape(114, 1300, 80), 28},
                    {drape(116, 1260, 92), 25}, {drape(121, 1220, 99), 20}, {drape(120, 1185, 102), 12}, {drape(106, 1152, 108), 1.5}}, {8, frontCard, 44, 60, 580});
        addLock(h, {{{s * 60, 1640, 40}, 7}, {{s * 92, 1600, 30}, 26}, {{s * 104, 1550, 23}, 32}, {{s * 106, 1490, 28}, 30}, {{s * 103, 1440, 41}, 27},
                    {{s * 100, 1405, 53}, 24}, {drape(97, 1370, 66), 22}, {drape(94, 1330, 85), 21}, {drape(89, 1290, 100), 19}, {drape(86, 1250, 113), 15},
                    {drape(90, 1215, 121), 9}, {drape(101, 1186, 122), 1.5}}, {7, frontCard, 40, 60, 580});
        addLock(h, {{{s * 121, 1500, 10}, 8}, {{s * 122, 1440, 21}, 11}, {drape(124, 1400, 34), 12}, {drape(128, 1360, 48), 12}, {drape(133, 1310, 63), 11},
                    {drape(134, 1260, 75), 8}, {drape(124, 1212, 84), 1.5}}, {4, thinCard, 30, 160, 580});
    }
}

inline HairPack buildHair(const avatar::head_template::HeadParams& hp, const Head& head,
                          const std::function<double(double, double)>& chestZ) {
    namespace ht = avatar::hair_template;
    auto spec = ht::HairSpec::fromHeadParams(hp);
    spec.surfaceClearance = ht::makeSurfaceClearanceFn(head.pack.face);
    HairPack h;
    h.base = ht::buildHairBaseAndField(spec).hairBase;
    addBackHair(h);
    addFrontHair(h, chestZ);
    return h;
}

}
