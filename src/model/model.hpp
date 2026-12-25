#pragma once
#include "export_vrm.hpp"
#include "parts/body.hpp"
#include "parts/ears.hpp"
#include "parts/hair.hpp"
#include "parts/jewelry.hpp"
#include "parts/legwear.hpp"
#include "parts/skirt.hpp"
#include "parts/tail.hpp"
#include "texture_bake.hpp"

namespace vesper {

struct Model {
    Head head;
    Hoodie hoodie;
    HairPack hair;
    Mesh body, skirt, leggings, socks, boots, tail, necklace, star;
    CatEar earL, earR;
};

inline Model buildModel() {
    const auto params = headParams();
    Model m;
    m.head = buildHead(params);
    m.hoodie = buildHoodie();
    m.hair = buildHair(params, m.head, [&](double x, double y) { return clothFront(m.hoodie, x, y); });
    m.body = buildBody(m.head.pack);
    m.skirt = buildSkirt();
    m.leggings = buildLeggings();
    m.socks = buildSocks();
    m.boots = buildBoots();
    m.tail = buildTail();
    m.necklace = buildNecklace(m.hoodie);
    m.star = buildStar();
    m.earL = buildCatEar(1);
    m.earR = buildCatEar(-1);
    return m;
}

inline std::vector<avatar::vrm_export::MeshPart> meshParts(const Model& m) {
    std::vector<avatar::vrm_export::MeshPart> parts;
    const auto add = [&](Mesh mesh, const std::string& material) {
        mesh.orient(false);
        parts.push_back({mesh, material, avatar::tex_bake::detail::computeVertexNormals(mesh)});
    };
    add(m.head.pack.face, "Mat_Face");
    // Smoothed normals would push the outline through the eye openings, so the lids keep their own.
    const auto smooth = avatar::head_template::computeStylizedFaceNormals(parts.back().mesh, headParams());
    for (size_t i = 0; i < smooth.size(); ++i) {
        const V p = m.head.pack.face.p[i];
        const double lid = std::hypot((std::abs(p.x) - 49) / 32, (p.y - 1488) / 26);
        parts.back().customNormals[i] = avatar::unit(avatar::mix(parts.back().customNormals[i], smooth[i], smoothstep(1, 1.4, lid)));
    }
    add(m.head.eyes.eyeL, "Mat_Eye");
    add(m.head.eyes.eyeR, "Mat_Eye");
    add(m.head.eyes.browsLashes, "Mat_Lash");
    add(m.head.pack.mouthInner, "Mat_Face");
    add(m.hair.base, "Mat_Hair");
    add(m.hair.dynamic, "Mat_Hair");
    parts.back().customNormals = m.hair.normals;
    for (const auto* ear : {&m.earL, &m.earR}) {
        add(ear->ear, "Mat_Fur");
        add(ear->tufts, "Mat_Cream");
    }
    add(m.star, "Mat_Gold");
    add(m.body, "Mat_Skin");
    add(m.hoodie.cloth, "Mat_Cream");
    add(m.hoodie.hood, "Mat_Cream");
    add(m.hoodie.lining, "Mat_Cream");
    add(m.hoodie.trim, "Mat_Cream");
    add(m.skirt, "Mat_Dark");
    add(m.leggings, "Mat_Dark");
    add(m.socks, "Mat_Cream");
    add(m.boots, "Mat_Dark");
    add(m.tail, "Mat_Fur");
    add(m.necklace, "Mat_Gold");
    return parts;
}

}
