#pragma once
#include "eye_template.hpp"
#include "head_template.hpp"
#include "../shape.hpp"

namespace vesper {
using avatar::topology_kit::smoothstep;

inline avatar::head_template::HeadParams headParams() {
    using namespace avatar::head_template;
    HeadParams p = makeHeadPreset(HeadArchetype::AnimeMoeChibi);
    p.chinY = 1385.0;
    p.headHeight = 270.0;
    p.headHalfW = 91.0;
    p.craniumCenterZ = 10.0;
    p.faceFrontZ = 112.0;
    p.occiputBackZ = -124.0;
    p.chinRecessionMm = 23.0;
    p.neckRadiusX = 34.5;
    p.neckRadiusZ = 39.0;
    p.neckCenterZ = -6.0;
    p.jawVSharpness = 0.68;
    p.cheekFullness = 0.80;
    p.chinRoundness = 0.5;
    p.chinBowlRoundness = 0.0;
    p.jawLiftFrac = 0.18;
    p.lowerCheekPuffMm = 3.0;
    p.cheekTaperStartFrac = 0.38;
    p.noseHeightFrac = 0.257;
    p.noseProjection = 15.0;
    p.mouthHeightFrac = 0.148;
    p.mouthHalfW = 16.5;
    p.mouthSmileMm = 1.6;
    p.eyeApertureShape = EyeApertureShape::RoundMoe;
    p.eyeHeightFrac = 0.381;
    p.eyeCenterX = 50.0;
    p.eyeHalfW = 23.0;
    p.eyeTiltDeg = 3.0; p.eyeUpperOuterSlope = -0.18; p.eyeLowerPeakShiftU = -0.16; p.eyeUpperH = 17.2; p.eyeLowerH = 17.0;
    p.eyeballRadius = 34.0;
    p.irisAngleDeg = 26.5;
    p.lashThicknessMm = 6.2;
    p.lashWingLenMm = 6.0;
    p.lashWingWrapFactor = 0.3;
    p.lashStyle = 3;
    p.lashPeakPosFrac = 0.62;
    p.lashWingPitchDeg = 2.0;
    p.outerLashFeathers = 0;
    p.customLashTufts = {{.phiDeg = 48, .lengthMm = 6, .rootWidthMm = 4, .tipWidthFrac = 0.1, .angleDeg = 40, .curve = 0},
                         {.phiDeg = 68, .lengthMm = 6, .rootWidthMm = 4, .tipWidthFrac = 0.1, .angleDeg = 60, .curve = 0}};
    // The outer corner sits high and the lower lid runs up to it in a slant.
    p.customLidContour = {{.phiDeg = 0, .sigmaDeg = 25, .dYmm = 4}, {.phiDeg = -35, .sigmaDeg = 22, .dXmm = -1, .dYmm = 4}};
    p.lowerLashTicks = 2;
    p.lowerLashStartPhiDeg = -60;
    p.lowerLashEndPhiDeg = -44;
    p.lowerEyelinerSpanFrac = 0.7;
    p.lowerEyelinerOuterStopDeg = 30;
    p.browOffsetYMm = 43.0;
    p.browWidthMm = 2.2;
    p.buildEars = true;
    p.earHeightFrac = 0.335;
    p.earHeightMm = 62.0;
    p.earDepthMm = 34.0;
    p.earProjectionMm = 17.0;
    p.openNeckBottom = true;
    p.buildLegacyEyeBrows = false;
    return p;
}

struct Head {
    avatar::head_template::HeadPack pack;
    avatar::eye_template::EyePack eyes;
};

// Shapes the preset head by moving its surface away from a vertical axis: full cheeks that turn into a small round chin,
// flatter cheekbones, a higher crown and ears behind the jaw. The eyes and the mouth keep their place.
inline void shapeHead(avatar::head_template::HeadPack& pack, const avatar::head_template::HeadParams& p) {
    const double axis = 20;
    // Growth by height above the chin, one curve for each bearing from the front.
    static const std::vector<std::pair<double, Curve>> growth{
        {0, {{0, 0}, {270, 0}}},
        {20, {{12, 2}, {20, 4}, {32, 5.5}, {45, 3.8}, {60, 1}, {70, 0}, {270, 0}}},
        {40, {{12, 3}, {20, 8}, {30, 11.5}, {38, 10.5}, {50, 7}, {60, 4.4}, {70, 1.4}, {80, 0}, {190, 0}, {205, 0.8}, {270, 1}}},
        {60, {{12, 0}, {20, 4}, {30, 8.5}, {38, 9.4}, {50, 7.4}, {60, 5}, {70, 1.6}, {82, 0}, {170, 0}, {205, 1.3}, {245, 2.3}, {270, 1.5}}},
        {90, {{16, 2}, {24, 7}, {32, 7}, {45, 4}, {60, 1}, {70, -1.6}, {90, -4}, {103, -4.2}, {130, -2}, {173, 0}, {205, 2}, {245, 4}, {270, 3}}}};
    // Seen from the side: chin, lower lip, mouth, upper lip and the hollow under the nose.
    static const Curve profile{{4, 0}, {13, 1.8}, {25, -1.4}, {34, 1.7}, {40, -0.6}, {45, 1.8}, {58, -1.4}, {68, 0}};
    for (V& v : pack.face.p) {
        const double height = v.y - p.chinY, bearing = std::atan2(std::abs(v.x), v.z - axis) * 180 / avatar::pi, radius = std::hypot(v.x, v.z - axis);
        const double neck = height < 60 ? smoothstep(46, 36, radius) : 0;
        Curve section;
        for (const auto& [angle, curve] : growth) section.push_back({angle, sample(curve, height)});
        const double scale = 1 + sample(section, bearing) * smoothstep(135, 90, bearing) * (1 - neck) / std::max(radius, 1.0);
        v.x *= scale;
        v.z = axis + (v.z - axis) * scale;
        if (v.z > 60) v.z += sample(profile, height) * smoothstep(16, 5, std::abs(v.x));
        // The skull behind the ear gives way over a wide band, or it would fold over itself.
        const double ear = smoothstep(2.1, 1.1, std::hypot(v.z / (v.z > 0 ? 20 : 48), (height - p.earHeightFrac * p.headHeight) / 34)) * smoothstep(35, 75, std::abs(v.x));
        v = v - V{std::copysign(3 * ear, v.x), 0, 20 * ear};
        // The preset's lobe ends in a point.
        const double drop = std::clamp((85 - height) / 15, 0.0, 0.9) * smoothstep(81, 85, std::abs(v.x));
        v.z = -21 + (v.z + 21) * std::sqrt((1 + drop) / (1 - drop));
    }
}

inline void sculptNeck(avatar::head_template::HeadPack& pack, const avatar::head_template::HeadParams& p) {
    using avatar::V;
    namespace ht = avatar::head_template::detail;
    auto& pts = pack.face.p;
    const double bottom = ht::resolveNeckBottomY(p);

    std::vector<std::vector<int>> near(pts.size());
    for (const auto& f : pack.face.faces)
        for (size_t i = 0; i < f.size(); ++i) {
            near[f[i]].push_back(f[(i + 1) % f.size()]);
            near[f[(i + 1) % f.size()]].push_back(f[i]);
        }
    std::vector<double> weight(pts.size());
    for (size_t i = 0; i < pts.size(); ++i) {
        const V v = pts[i];
        const bool ear = std::abs(v.x) > 66.0 && v.y > p.chinY + 45.0;
        const double nape = smoothstep(10.0, -30.0, v.z) * smoothstep(p.chinY + 115.0, p.chinY + 75.0, v.y);
        const double throat = smoothstep(54.0, 28.0, v.z) * smoothstep(p.chinY + 18.0, p.chinY + 4.0, v.y);
        weight[i] = ear ? 0.0 : std::max(nape, throat) * smoothstep(bottom, bottom + 14.0, v.y);
    }
    for (int pass = 0; pass < 60; ++pass) {
        auto next = pts;
        for (size_t i = 0; i < pts.size(); ++i) {
            if (weight[i] <= 0.0) continue;
            V sum{};
            for (int j : near[i]) sum = sum + pts[j];
            next[i] = avatar::mix(pts[i], sum * (1.0 / near[i].size()), 0.5 * weight[i]);
        }
        pts = std::move(next);
    }

    double chin = p.chinY + p.headHeight;
    for (const V& v : pts)
        if (v.z > 60.0) chin = std::min(chin, v.y);
    for (V& v : pts) v.y -= (chin - p.chinY) * smoothstep(24.0, 56.0, v.z) * smoothstep(p.chinY + 38.0, p.chinY + 8.0, v.y) * smoothstep(p.chinY - 30.0, p.chinY - 6.0, v.y);

    const double top = p.chinY + 14.0;
    for (V& v : pts) {
        if (v.y >= top || v.z > 50.0) continue;
        const double t = (top - v.y) / (top - bottom);
        const double back = smoothstep(20.0, -40.0, v.z);
        v.x *= 1.0 - 0.05 * std::sin(avatar::pi * std::min(1.0, t * 1.3)) + 0.42 * std::pow(t, 3.0) * (0.55 + 0.45 * back);
        v.z -= 4.0 * t * t + 8.0 * back * std::pow(t, 3.0);
    }
}

// The tongue lies inside the arch of the lower teeth.
inline bool isTongue(V p) { return std::abs(p.x) < 14 && p.y < 1420 && p.z < 75.2 - 0.028 * p.x * p.x; }

// The engine's lash keeps its width down to the nose; the drawn one thins out there and overlaps the edge of the lid.
// Below the eye only the iris carries a line.
inline void taperLashes(Mesh& lashes, const avatar::eye_template::EyeParams& ep, const V& leftEye, const V& rightEye) {
    const Curve width{{-176, 0.15}, {-130, 0.3}, {-112, 2.6}, {-82, 2.6}, {-64, 1}, {95, 1}, {118, 0.9}, {140, 0.62}, {160, 0.3}, {176, 0.08}};
    for (V& v : lashes.p) {
        if (v.y > 1518) continue;
        const double side = v.x > 0 ? 1 : -1;
        const V eye = v.x > 0 ? leftEye : rightEye;
        std::pair<double, double> best{INFINITY, 0};
        for (double a = -176; a <= 176; a += 2) {
            const V rim = avatar::eye_common::evalCantLidRim(ep, eye, side, a * avatar::pi / 180, 0);
            best = std::min(best, {std::hypot(v.x - rim.x, v.y - rim.y), a});
        }
        const double a = best.second, turn = a * avatar::pi / 180, over = 0.9 * smoothstep(0, 20, a) * smoothstep(170, 140, a);
        const V rim = avatar::eye_common::evalCantLidRim(ep, eye, side, turn, 0);
        v.x = rim.x + (v.x - rim.x) * sample(width, a) - side * std::cos(turn) * over;
        v.y = rim.y + (v.y - rim.y) * sample(width, a) - std::sin(turn) * over;
    }
}

inline Head buildHead(const avatar::head_template::HeadParams& p) {
    namespace et = avatar::eye_template;
    Head h{avatar::head_template::build(p), {}};
    shapeHead(h.pack, p);
    sculptNeck(h.pack, p);
    // Upper teeth sit close behind the lip and lower ones below it, otherwise they slide out of the smile when seen from the side.
    for (V& v : h.pack.mouthInner.p) v = v + (v.y > 1424 ? V{0, 0, 8} : V{0, -4, 0});
    auto ep = et::fromHeadParams(p, h.pack.leftEyeCenter);
    ep.surfaceProject = et::makeOrbitalSurfaceProjector(h.pack.face, h.pack.leftEyeCenter, h.pack.rightEyeCenter);
    ep.irisOffsetXMm = -2.2;
    // On a hollow iris the slit pupil bends as soon as the head turns.
    ep.irisConcaveMm = 0;
    ep.pupilPitMm = 0;
    h.eyes = et::build(ep);
    taperLashes(h.eyes.browsLashes, ep, h.pack.leftEyeCenter, h.pack.rightEyeCenter);
    return h;
}

}
