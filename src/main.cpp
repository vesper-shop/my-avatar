#include "rig/expressions.hpp"
#include "rig/skeleton.hpp"
#include "texture/bake.hpp"
#include <iostream>

int main() try {
    const auto model = vesper::buildModel();
    avatar::vrm_export::VrmScene scene;
    scene.parts = vesper::meshParts(model);
    scene.skeleton = vesper::buildSkeleton(model.head);
    vesper::skinParts(scene.parts, model, scene.skeleton);
    vesper::raiseHandPivots(scene.skeleton);
    scene.expressions = vesper::buildExpressions(scene.parts, model);
    vesper::bakeTextures(scene.parts);
    avatar::vrm_export::loadMaterialsJson(scene, "config/materials.json", "build/textures");
    avatar::vrm_export::loadVrmMetaJson(scene, "config/vrm_meta.json");
    avatar::vrm_export::writeVrmAndGlb("build/vesper.vrm", "build/vesper.glb", scene);
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
