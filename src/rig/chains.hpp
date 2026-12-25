#pragma once
#include "../model/shape.hpp"
#include "skeleton_template.hpp"
#include "skinning.hpp"
#include <map>
#include <numeric>

namespace vesper {

inline avatar::skinning::VertexSkin strongest(const std::map<int, double>& weight) {
    std::vector<std::pair<double, int>> top;
    for (const auto& [joint, w] : weight) top.push_back({w, joint});
    std::sort(top.rbegin(), top.rend());
    top.resize(std::min<size_t>(4, top.size()));
    double sum = 0;
    for (const auto& t : top) sum += t.first;
    avatar::skinning::VertexSkin v;
    v.weights = {};
    for (size_t k = 0; k < top.size(); ++k) {
        v.joints[k] = uint16_t(top[k].second);
        v.weights[k] = float(top[k].first / sum);
    }
    return v;
}

struct Chain {
    // The joints start with the parent, so joint k turns the segment that ends at point k.
    std::vector<int> joints;
    std::vector<V> at;

    // Distance of a point, and its place along the chain in segments, negative before the root.
    std::pair<double, double> nearest(V p) const {
        std::pair<double, double> best{INFINITY, 0};
        for (size_t k = 0; k + 1 < at.size(); ++k) {
            const V d = at[k + 1] - at[k];
            const double t = avatar::dot(p - at[k], d) / avatar::mag2(d), end = std::clamp(t, 0.0, 1.0), far = std::sqrt(avatar::mag2(p - at[k] - d * end));
            if (far < best.first) best = {far, k + (k ? end : std::min(t, 1.0))};
        }
        return best;
    }

    // Each joint hands over to the next across a whole segment, so the chain bends in an arc.
    void weigh(V p, double share, std::map<int, double>& weight) const {
        const double place = nearest(p).second;
        double held = 1;
        for (size_t k = 0; k + 2 < joints.size(); ++k) {
            const double passed = smoothstep(k - 0.5, k + 0.5, place);
            weight[joints[k]] += share * (held - passed);
            held = passed;
        }
        weight[joints[joints.size() - 2]] += share * held;
    }
};

inline std::vector<Chain> chainsNamed(const avatar::skeleton_template::SkeletonPack& skeleton, const std::string& prefix) {
    std::vector<Chain> chains;
    for (const auto& spring : skeleton.springs) {
        if (spring.name.rfind(prefix, 0) != 0) continue;
        Chain c{{skeleton.joints[spring.joints[0].jointIndex].parentIndex}, {}};
        for (const auto& joint : spring.joints) {
            c.joints.push_back(joint.jointIndex);
            c.at.push_back(skeleton.joints[joint.jointIndex].worldPosMm);
        }
        chains.push_back(c);
    }
    return chains;
}

// The two chains nearest to a strand share it by one ratio along its whole length. A share fades out where a third chain comes as near,
// so no weight jumps when the pair changes. At an infinite `side` a strand keeps to one chain: half-way between two that part, it would
// cut through the body.
inline avatar::skinning::MeshSkin skinChains(const std::vector<V>& points, const std::vector<int>& strands, const std::vector<Chain>& chains, double side) {
    std::vector<std::vector<double>> far(*std::max_element(strands.begin(), strands.end()) + 1, std::vector<double>(chains.size()));
    for (size_t i = 0; i < points.size(); ++i)
        for (size_t c = 0; c < chains.size(); ++c) far[strands[i]][c] += chains[c].nearest(points[i]).first;
    avatar::skinning::MeshSkin skin;
    for (size_t i = 0; i < points.size(); ++i) {
        std::map<int, double> weight;
        std::vector<std::pair<double, size_t>> near;
        for (size_t c = 0; c < chains.size(); ++c) near.push_back({far[strands[i]][c], c});
        std::sort(near.begin(), near.end());
        const auto room = [&](size_t n) { return near[2].first - near[n].first; };
        const double first = near.size() > 1 ? 1 / (1 + std::pow(room(1) / room(0), side)) : 1;
        chains[near[0].second].weigh(points[i], first, weight);
        if (first < 1) chains[near[1].second].weigh(points[i], 1 - first, weight);
        skin.verts.push_back(strongest(weight));
    }
    return skin;
}

inline avatar::skinning::MeshSkin skinChains(const Mesh& mesh, const std::vector<Chain>& chains) {
    std::vector<int> strands(mesh.p.size());
    std::iota(strands.begin(), strands.end(), 0);
    return skinChains(mesh.p, strands, chains, 3);
}

}
