#pragma once
#include "export_vrm.hpp"

namespace vesper {

using PartLookup = std::function<avatar::vrm_export::MeshPart*(const std::string& mesh)>;

void bakeSkin(const PartLookup& part);
void bakeCloth(const PartLookup& part);
void bakeHair();
void bakeEyes();

// Unwraps the parts and writes every texture.
void bakeTextures(std::vector<avatar::vrm_export::MeshPart>& parts);

}
