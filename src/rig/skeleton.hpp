#pragma once
#include "../model/model.hpp"
#include "chains.hpp"

namespace vesper {

inline avatar::skeleton_template::SkeletonPack buildSkeleton(const Head& head) {
    auto skeleton = avatar::skeleton_template::loadFromAnatomyJson("config/anatomy.json");
    avatar::skeleton_template::snapEyesFromHeadPack(skeleton, head.pack.leftEyeCenter, head.pack.rightEyeCenter);
    avatar::skeleton_template::applySpringBonesJson(skeleton, "config/springbones.json");
    skeleton.validateVrm1Invariants();
    return skeleton;
}

// From the waist down the sweatshirt and the skirt hang from the same chains, so the thighs lift both and neither shows through the other.
inline avatar::skinning::MeshSkin skinTop(const Mesh& mesh, const avatar::skeleton_template::SkeletonPack& skeleton) {
    auto skin = avatar::skinning::skinBodyAnatomical(mesh, skeleton);
    const auto chains = skinChains(mesh, chainsNamed(skeleton, "Skirt"));
    const int hips = skeleton.findJoint("hips"), legs[2] = {skeleton.findJoint("leftUpperLeg"), skeleton.findJoint("rightUpperLeg")};
    for (size_t i = 0; i < mesh.p.size(); ++i) {
        const double hang = smoothstep(965, 870, mesh.p[i].y);
        std::map<int, double> weight;
        for (int k = 0; k < 4; ++k) {
            const int joint = skin.verts[i].joints[k];
            weight[joint == legs[0] || joint == legs[1] ? hips : joint] += (1 - hang) * skin.verts[i].weights[k];
            weight[chains.verts[i].joints[k]] += hang * chains.verts[i].weights[k];
        }
        skin.verts[i] = strongest(weight);
    }
    return skin;
}

inline void skinParts(std::vector<avatar::vrm_export::MeshPart>& parts, const Model& m, const avatar::skeleton_template::SkeletonPack& skeleton) {
    namespace sk = avatar::skinning;
    const auto body = sk::skinBodyAnatomical(m.body, skeleton);
    for (auto& part : parts) {
        const std::string& name = part.mesh.name;
        const auto rigid = [&](const char* bone) { return sk::skinRigid(part.mesh, skeleton.findJoint(bone), int(skeleton.joints.size())); };
        if (name == "Face") {
            part.skin = sk::skinFace(part.mesh, skeleton);
            sk::matchNeckSeamWeights(part.skin, m.head.pack.neckBottomLoop, part.mesh, m.body, body);
        } else if (name == "Body") {
            part.skin = body;
        } else if (name == "Eye_L") {
            part.skin = rigid("leftEye");
        } else if (name == "Eye_R") {
            part.skin = rigid("rightEye");
        } else if (name == "Brows_Lashes" || name == "MouthInner" || name == "Hair_Base" || name == "HairStar") {
            part.skin = rigid("head");
        } else if (name == "Hair_Dynamic") {
            // Bound by its core, each ring of a lock moves as one and cannot turn inside out between two chains.
            part.skin = skinChains(m.hair.cores, m.hair.strands, chainsNamed(skeleton, "Hair_"), INFINITY);
        } else if (name.rfind("AnimalEar_", 0) == 0 || name.rfind("EarTufts_", 0) == 0) {
            part.skin = skinChains(part.mesh, chainsNamed(skeleton, "Ear_" + name.substr(name.size() - 1)));
        } else if (name == "Tail") {
            part.skin = skinChains(part.mesh, chainsNamed(skeleton, "Tail"));
        } else if (name == "Skirt" || name.rfind("Hoodie", 0) == 0) {
            part.skin = skinTop(part.mesh, skeleton);
        } else {
            part.skin = sk::skinBodyAnatomical(part.mesh, skeleton);
        }
    }
}

// Hands fold about the back of the fingers, so a closed fist reaches the palm. Weights are bound before, about the middle of each finger, or the knuckles tear.
inline void raiseHandPivots(avatar::skeleton_template::SkeletonPack& skeleton) {
    const std::pair<const char*, V> shifts[] = {
        {"ThumbMetacarpal", {3, 1, 4}}, {"ThumbProximal", {3, 3, 3}}, {"ThumbDistal", {3, 4, 1.5}},
        {"Proximal", {0, 8, 0}}, {"Intermediate", {0, 6, 0}}, {"Distal", {0, 4, 0}},
    };
    for (auto& joint : skeleton.joints)
        for (const char* side : {"left", "right"})
            for (const char* finger : {"", "Index", "Middle", "Ring", "Little"})
                for (const auto& [bone, shift] : shifts)
                    if (joint.name == std::string(side) + finger + bone)
                        joint.worldPosMm += V{side[0] == 'l' ? shift.x : -shift.x, shift.y, shift.z};
}

}
