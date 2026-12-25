#pragma once
#include "export_vrm.hpp"
#include "texture_bake.hpp"
#include "uv_harmonic.hpp"

namespace vesper {
using avatar::V;

// Faces with a chart id below zero keep the UVs they were modelled with.
// Art pixels that belong to another part are rejected and take the style's own color.
struct AtlasPart {
    avatar::vrm_export::MeshPart* part;
    avatar::tex_bake::GarmentBakeStyle style;
    double density;
    std::function<int(avatar::V center, avatar::V normal, size_t face)> chart;
    avatar::tex_bake::OrthoProjectionRig* art;
    std::function<bool(avatar::V p, avatar::V rgb)> reject;
};

// Vertices on a seam are duplicated, so everything stored per vertex follows its source vertex.
inline void reindex(avatar::vrm_export::MeshPart& part, const avatar::Mesh& mesh, const avatar::Loop& source) {
    const auto pick = [&](auto& values) {
        if (values.empty()) return;
        std::decay_t<decltype(values)> out;
        for (int i : source) out.push_back(values[i]);
        values = out;
    };
    part.mesh = mesh;
    pick(part.customNormals);
    pick(part.skin.verts);
    for (auto& morph : part.morphTargets) pick(morph.deltaPosMm);
}

// A chart fills its box whatever the shape of the cloth, which stretches the texture; the chart is turned along the box and
// the box cut down to the proportions of the surface.
inline void fitBox(avatar::uv_engine::Chart& chart, const avatar::Mesh& mesh) {
    double across = 0, along = 0;
    for (size_t i = 0; i < chart.tris.size(); ++i) {
        const auto& t = chart.tris[i];
        const auto& uv = chart.uv[i];
        const V a = uv[1] - uv[0], b = uv[2] - uv[0], p = mesh.p[t[1]] - mesh.p[t[0]], q = mesh.p[t[2]] - mesh.p[t[0]];
        const double det = a.x * b.y - a.y * b.x;
        if (std::abs(det) < 1e-12) continue;
        across += avatar::mag2(p * b.y - q * a.y) / std::abs(det);
        along += avatar::mag2(q * a.x - p * b.x) / std::abs(det);
    }
    double width = std::sqrt(across), height = std::sqrt(along);
    auto& box = chart.box;
    if ((width > height) != (box.w > box.h)) {
        for (auto& t : chart.uv)
            for (V& v : t) v = {v.y, 1 - v.x, 0};
        std::swap(width, height);
    }
    const double scale = std::min(box.w / width, box.h / height);
    box.w = int(width * scale);
    box.h = int(height * scale);
}

inline void packAtlas(const std::vector<AtlasPart>& parts, int size) {
    namespace ue = avatar::uv_engine;
    std::vector<ue::Chart> charts;
    std::vector<avatar::Loop> chartFaces;
    for (size_t i = 0; i < parts.size(); ++i) {
        const avatar::Mesh& m = parts[i].part->mesh;
        std::map<int, avatar::Loop> groups;
        for (size_t f = 0; f < m.faces.size(); ++f) {
            const auto& q = m.faces[f];
            const V normal = avatar::unit(avatar::cross(m.p[q[2]] - m.p[q[0]], m.p[q[3]] - m.p[q[1]]));
            groups[parts[i].chart((m.p[q[0]] + m.p[q[1]] + m.p[q[2]] + m.p[q[3]]) / 4.0, normal, f)].push_back(int(f));
        }
        for (const auto& [id, faces] : groups) {
            ue::Chart ch;
            ch.part = int(i);
            ch.group = id;
            for (int f : faces) {
                const auto& q = m.faces[f];
                ch.tris.push_back({q[0], q[1], q[2]});
                ch.tris.push_back({q[0], q[2], q[3]});
            }
            if (id >= 0) {
                ue::unwrapHarmonic(ch, m);
            } else {
                V lo = m.uv[ch.tris[0][0]], hi = lo;
                for (const auto& t : ch.tris) {
                    ch.uv.push_back({m.uv[t[0]], m.uv[t[1]], m.uv[t[2]]});
                    ch.area += std::sqrt(avatar::mag2(avatar::cross(m.p[t[1]] - m.p[t[0]], m.p[t[2]] - m.p[t[0]]))) / 2;
                    for (const V& v : ch.uv.back()) {
                        lo = {std::min(lo.x, v.x), std::min(lo.y, v.y), 0};
                        hi = {std::max(hi.x, v.x), std::max(hi.y, v.y), 0};
                    }
                }
                for (auto& t : ch.uv)
                    for (V& v : t) v = {(v.x - lo.x) / (hi.x - lo.x), (v.y - lo.y) / (hi.y - lo.y), 0};
            }
            charts.push_back(ch);
            chartFaces.push_back(faces);
        }
    }
    std::vector<ue::WeightedChart> nodes;
    for (auto& ch : charts) nodes.push_back({&ch, ch.area * parts[ch.part].density});
    ue::packBinary(nodes, 0, int(nodes.size()), {0, 0, size, size}, 6);
    for (auto& ch : charts) fitBox(ch, parts[ch.part].part->mesh);
    ue::applyBoxes(charts, size, size, 6);

    for (size_t i = 0; i < parts.size(); ++i) {
        const avatar::Mesh& from = parts[i].part->mesh;
        avatar::Mesh to{from.name};
        to.faces.resize(from.faces.size());
        avatar::Loop source;
        std::map<std::tuple<int, long, long>, int> ids;
        for (size_t c = 0; c < charts.size(); ++c) {
            const auto& ch = charts[c];
            if (ch.part != int(i)) continue;
            for (size_t f = 0; f < chartFaces[c].size(); ++f) {
                avatar::Quad q = from.faces[chartFaces[c][f]];
                std::array<V, 4> uv;
                for (size_t t = 2 * f; t < 2 * f + 2; ++t)
                    for (int a = 0; a < 3; ++a)
                        uv[std::find(q.begin(), q.end(), ch.tris[t][a]) - q.begin()] = ch.uv[t][a];
                for (int k = 0; k < 4; ++k) {
                    const auto [it, fresh] = ids.try_emplace({q[k], std::lround(uv[k].x * 1e6), std::lround(uv[k].y * 1e6)}, to.num());
                    if (fresh) {
                        source.push_back(q[k]);
                        to.add(from.p[q[k]], uv[k]);
                    }
                    q[k] = it->second;
                }
                to.faces[chartFaces[c][f]] = q;
            }
        }
        reindex(*parts[i].part, to, source);
    }
}

}
