#pragma once
#include "../model/model.hpp"
#include "expressions_template.hpp"

namespace vesper {

// A shut eye is a slim line that tapers towards the nose; the engine keeps the full height of the open lash.
inline void slimLashes(const Mesh& lashes, std::vector<avatar::expressions_template::MorphTarget>& morphs) {
    const Curve seam{{25, 1486}, {30, 1483.4}, {35, 1482.4}, {45, 1483.2}, {60, 1484.4}, {70, 1486}, {76, 1487.4}, {84, 1492}};
    const Curve height{{24, 0.2}, {32, 0.62}, {50, 0.75}, {70, 0.68}, {80, 0.75}, {88, 1}};
    for (auto& morph : morphs) {
        if (morph.name.rfind("EA_blink", 0) != 0) continue;
        for (size_t i = 0; i < lashes.p.size(); ++i) {
            const V& p = lashes.p[i];
            if (p.y > 1518 || morph.name.back() == (p.x > 0 ? 'R' : 'L')) continue;
            const double x = std::abs(p.x), low = sample(seam, x);
            morph.deltaPosMm[i].y = low + (p.y + morph.deltaPosMm[i].y - low) * sample(height, x) - p.y;
        }
    }
}

// Bends the closed lids into an upward arc, and lets a happy face close its eyes.
inline void archSmile(avatar::expressions_template::ExpressionPack& pack, const Head& head) {
    const auto arch = [&](const Mesh& mesh, std::vector<avatar::expressions_template::MorphTarget>& morphs) {
        for (auto& morph : morphs) {
            if (morph.name.rfind("EA_blink_smile", 0) != 0) continue;
            for (size_t i = 0; i < mesh.p.size(); ++i) {
                const V p = mesh.p[i] + morph.deltaPosMm[i], c = p.x > 0 ? head.pack.leftEyeCenter : head.pack.rightEyeCenter;
                if (morph.name.back() == (p.x > 0 ? 'R' : 'L')) continue;
                const double u = (std::abs(p.x) - 50) / 27, lift = 8 * std::max(0.0, 1 - u * u) * avatar::bell(std::max(0.0, std::abs(p.y - c.y) - 8) / 14);
                morph.deltaPosMm[i] += V{0, lift, 0.22 * lift};
            }
        }
    };
    arch(head.pack.face, pack.faceMorphs);
    arch(head.eyes.browsLashes, pack.browsLashesMorphs);
    for (auto& expression : pack.expressions)
        if (expression.name == "happy") {
            expression.morphWeights[0].first = "EA_blink_smile";
            expression.morphWeights.push_back({"EA_aa", 1.0f});
        }
}

// The engine drops the whole lower lip, which leaves a straight edge at each mouth corner; the lips meet there instead.
inline void roundMouth(const Mesh& face, std::vector<avatar::expressions_template::MorphTarget>& morphs) {
    const auto nearest = [&](V at) {
        return std::min_element(face.p.begin(), face.p.end(), [&](const V& a, const V& b) { return avatar::mag2(a - at) < avatar::mag2(b - at); }) - face.p.begin();
    };
    const auto upper = nearest({0, 1425.7, 98}), lower = nearest({0, 1424.6, 97.4});
    const auto cornerTop = nearest({12.6, 1427, 97.7}), cornerBottom = nearest({13.8, 1427.2, 97.5});
    // The engine moves both corners down with the lips; a frown needs them lower than the middle.
    const std::map<std::string, double> frown{{"EA_sad_mouth", 3}, {"EA_angry_mouth", 2.4}};
    const auto open = std::find_if(morphs.begin(), morphs.end(), [](const auto& m) { return m.name == "EA_aa"; })->deltaPosMm;
    for (const char* name : {"EA_aa", "EA_ih", "EA_ou", "EA_ee", "EA_oh", "EA_happy_mouth", "EA_angry_mouth", "EA_sad_mouth", "EA_relaxed_mouth", "EA_surprised_mouth"}) {
        auto& delta = std::find_if(morphs.begin(), morphs.end(), [&](const auto& m) { return m.name == name; })->deltaPosMm;
        const double drop = frown.count(name) ? frown.at(name) : 0, top = delta[upper].y + drop, bottom = delta[lower].y + drop, corner = (delta[cornerTop].y + delta[cornerBottom].y) / 2 - drop;
        for (size_t i = 0; i < face.p.size(); ++i) {
            const V& p = face.p[i];
            const double u = p.x / 13.9, gape = std::sqrt(std::max(0.0, 1 - u * u));
            const double near = p.z < 60 ? 0 : avatar::bell((p.y - 1426) / 13) * avatar::bell(std::max(0.0, std::abs(p.x) - 14) / 18);
            delta[i].y += near * (corner + ((open[i].y > 0 ? top : bottom) - corner) * gape - delta[i].y);
        }
    }
}

// The tongue stays in sight between the teeth instead of dropping with the jaw.
inline void raiseTongue(const Mesh& mouth, std::vector<avatar::expressions_template::MorphTarget>& morphs) {
    for (auto& morph : morphs)
        for (size_t i = 0; i < mouth.p.size(); ++i)
            if (isTongue(mouth.p[i])) morph.deltaPosMm[i].y *= 0.35;
}

// Brows and lids carry anger and sorrow; the engine's own shapes barely move them.
inline void strengthenMoods(std::vector<avatar::expressions_template::MorphTarget>& morphs) {
    static const std::map<std::string, double> strength{{"EA_brow_angry", 2.4}, {"EA_brow_sad", 3}, {"EA_sad_eye", 1.7}};
    for (auto& morph : morphs)
        if (strength.count(morph.name))
            for (V& delta : morph.deltaPosMm) delta = delta * strength.at(morph.name);
}

inline avatar::expressions_template::ExpressionPack buildExpressions(std::vector<avatar::vrm_export::MeshPart>& parts, const Model& m) {
    namespace ex = avatar::expressions_template;
    const auto shape = ex::fromHeadParams(headParams(), m.head.pack, m.head.eyes);
    auto pack = ex::buildDefaultExpressions(m.head.pack.face, shape, &m.head.eyes.browsLashes, nullptr, &m.head.pack.mouthInner);
    slimLashes(m.head.eyes.browsLashes, pack.browsLashesMorphs);
    archSmile(pack, m.head);
    roundMouth(m.head.pack.face, pack.faceMorphs);
    raiseTongue(m.head.pack.mouthInner, pack.mouthInnerMorphs);
    strengthenMoods(pack.faceMorphs);
    strengthenMoods(pack.browsLashesMorphs);
    for (auto& part : parts) {
        if (part.mesh.name == "Face") part.morphTargets = pack.faceMorphs;
        if (part.mesh.name == "Brows_Lashes") part.morphTargets = pack.browsLashesMorphs;
        if (part.mesh.name == "MouthInner") part.morphTargets = pack.mouthInnerMorphs;
    }
    return pack;
}

}
