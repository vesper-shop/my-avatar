#pragma once
#include "atlas.hpp"
#include "png_io.hpp"

namespace vesper {

using avatar::V;
using avatar::tex_bake::AtlasCanvas;
using avatar::tex_bake::GarmentBakeStyle;
using avatar::tex_bake::OrthoProjectionRig;

inline const std::string textureFolder = "build/textures/";

inline V hex(int rgb) { return V{double(rgb >> 16), double(rgb >> 8 & 255), double(rgb & 255)} / 255.0; }

inline int modelled(V, V, size_t) { return -1; }

inline int frontAndBack(V, V normal, size_t) { return normal.z > 0 ? 0 : 1; }

inline bool everywhere(V, V) { return true; }

inline GarmentBakeStyle fabric(int base, V shadeTint, double weave, double side = 0) {
    GarmentBakeStyle s;
    s.fallbackRgb = hex(base);
    s.shadeTintRgb = shadeTint;
    s.weaveStrength = weave;
    s.sideViewWeight = side;
    return s;
}

inline AtlasCanvas rasterize(const std::vector<AtlasPart>& parts, int size) {
    packAtlas(parts, size);
    AtlasCanvas canvas;
    canvas.init(2 * size, 2 * size);
    for (size_t i = 0; i < parts.size(); ++i) {
        parts[i].art->rejectSample = parts[i].reject;
        rasterizeMeshProjected(canvas, parts[i].part->mesh, int(i), *parts[i].art, parts[i].style);
    }
    return canvas;
}

// An atlas is painted twice as fine as it is stored, so thin lines keep smooth edges.
inline void saveAtlas(AtlasCanvas& canvas, const std::string& name) {
    dilateAtlasSeams(canvas, 32);
    AtlasCanvas stored;
    stored.init(canvas.width / 2, canvas.height / 2);
    for (const auto map : {&AtlasCanvas::baseColor, &AtlasCanvas::shadeColor, &AtlasCanvas::normalMap, &AtlasCanvas::ormMap, &AtlasCanvas::outlineMask}) {
        const auto& fine = canvas.*map;
        const size_t row = size_t(canvas.width) * 4;
        for (size_t i = 0; i < (stored.*map).size(); ++i) {
            const size_t texel = i / 4, at = texel / stored.width * 2 * row + texel % stored.width * 8 + i % 4;
            (stored.*map)[i] = uint8_t((fine[at] + fine[at + 4] + fine[at + row] + fine[at + row + 4] + 2) / 4);
        }
    }
    exportCanvasPngs(stored, textureFolder + name);
}

// Paints the part of a mesh that lies inside a region, cut finer than the faces so the edge stays smooth.
inline void paintRegion(AtlasCanvas& canvas, const avatar::Mesh& mesh, const GarmentBakeStyle& style, const std::function<bool(V)>& inside) {
    const int cuts = 20;
    avatar::Mesh cells;
    for (const auto& q : mesh.faces) {
        const auto at = [&](const std::vector<V>& value, double a, double b) {
            return avatar::mix(avatar::mix(value[q[0]], value[q[1]], a), avatar::mix(value[q[3]], value[q[2]], a), b);
        };
        for (int k = 0; k < cuts * cuts; ++k) {
            const double a = double(k % cuts) / cuts, b = double(k / cuts) / cuts, step = 1.0 / cuts;
            if (!inside(at(mesh.p, a + step / 2, b + step / 2))) continue;
            avatar::Quad cell;
            for (int c = 0; c < 4; ++c) {
                const double u = a + step * (c == 1 || c == 2), v = b + step * (c > 1);
                cell[c] = cells.add(at(mesh.p, u, v), at(mesh.uv, u, v));
            }
            cells.faces.push_back(cell);
        }
    }
    rasterizeMeshProjected(canvas, cells, 0, OrthoProjectionRig{}, style);
}

template <class Image>
void save(const std::string& name, const Image& image) {
    avatar::savePngRGBA(textureFolder + name + ".png", image.width, image.height, image.rgba.data());
}

}
