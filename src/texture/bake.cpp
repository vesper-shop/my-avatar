#include "bake.hpp"
#include "canvas.hpp"
#include <filesystem>

namespace vesper {

void bakeTextures(std::vector<avatar::vrm_export::MeshPart>& parts) {
    std::filesystem::create_directories(textureFolder);
    const PartLookup part = [&](const std::string& mesh) {
        return &*std::find_if(parts.begin(), parts.end(), [&](const auto& p) { return p.mesh.name == mesh; });
    };
    bakeSkin(part);
    bakeCloth(part);
    bakeHair();
    bakeEyes();
}

}
