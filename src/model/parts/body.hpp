#pragma once
#include "hand_template.hpp"
#include "head.hpp"
#include "../shape.hpp"

namespace vesper {

// The exporter rejects a Body in several pieces, so hidden arms join the neck to both hands.
inline Mesh buildBody(const avatar::head_template::HeadPack& head) {
    Mesh m{"Body"};
    std::vector<int> order(head.neckBottomLoop.begin(), head.neckBottomLoop.end());
    const auto& skin = head.face.p;
    const auto angle = [&](int i) { return std::atan2(skin[i].x, skin[i].z + 13); };
    std::sort(order.begin(), order.end(), [&](int a, int b) { return angle(a) < angle(b); });
    std::rotate(order.begin(), std::min_element(order.begin(), order.end(), [&](int a, int b) { return std::abs(angle(a)) < std::abs(angle(b)); }), order.end());
    const int n = int(order.size()) / 2, arm0 = 2, arm1 = 6, armFirst = 7, armLast = 11;
    struct Ring { double w, front, back, yFront, ySide, yBack; };
    const std::vector<Ring> k{{112, 80, -80, 1130, 1130, 1130}, {117, 84, -82, 1180, 1180, 1180}, {120, 82, -82, 1216, 1213, 1213}, {121, 80, -82, 1234, 1234, 1234},
        {120, 77, -81, 1250, 1255, 1253}, {116, 72, -80, 1266, 1276, 1272}, {104, 66, -78, 1282, 1300, 1292}, {80, 54, -70, 1300, 1313, 1310}, {57, 41, -62, 1312, 1319, 1318}};
    Grid g;
    for (const auto& q : k) {
        Loop row;
        for (int c = 0; c < n; ++c) {
            const double a = tau * c / n, co = std::cos(a);
            row.push_back(m.add(onSection({q.w, q.front, q.back, 2.15}, a, avatar::mix(q.ySide, co > 0 ? q.yFront : q.yBack, co * co))));
        }
        extend(m, g, row);
    }
    Loop neck;
    for (int c = 0; c < n; ++c) neck.push_back(m.add(skin[order[2 * c]]));
    extend(m, g, neck);
    const std::vector<ArmSection> arm{{118, 1256, 43, 38, -12}, {150, 1256, 39, 37, -13}, {200, 1254, 36, 35, -15}, {250, 1252, 34, 33, -17}, {300, 1250, 32, 31.5, -19},
        {340, 1249, 31, 31, -20}, {380, 1248, 30.5, 31, -21}, {430, 1247, 28, 29, -22}, {480, 1246, 23, 25.5, -22}, {520, 1245, 18, 22, -22}};
    for (double side : {1.0, -1.0}) {
        Loop prev = m.hole(g, arm0, arm1, side > 0 ? armFirst : n - armLast, armLast - armFirst);
        for (size_t i = 0; i < prev.size(); ++i) {
            V p = armPoint(arm[0], side, double(i) / prev.size());
            p.x -= side * 8 * (p.y - arm[0].y) / arm[0].ry;
            m.p[prev[i]] = p;
        }
        for (size_t i = 1; i < arm.size(); ++i) {
            const Loop l = armRing(m, arm[i], side, int(prev.size()));
            m.strip(prev, l);
            prev = l;
        }
        avatar::hand_template::HandParams p;
        p.wristCenter = {side * 553, 1244, -22};
        p.sideSign = side;
        p.handLength = 148;
        p.fingerSlenderness = 0.92;
        p.knuckleDefinition = 0.3;
        p.nailReliefMm = 0.6;
        p.subdivLevels = 0;
        avatar::hand_template::attachToBody(m, prev, p);
    }
    m.compact();
    m.subdivide(1);
    for (V& p : m.p) {
        if (p.y < 1319 || std::abs(p.x) > 60) continue;
        const int near = *std::min_element(order.begin(), order.end(), [&](int a, int b) { return avatar::mag2(skin[a] - p) < avatar::mag2(skin[b] - p); });
        if (avatar::mag2(skin[near] - p) < 9) p = skin[near];
    }
    return m;
}

}
