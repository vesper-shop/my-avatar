import json
import struct

PRESETS = {"happy", "aa", "blink"}


def yup(v):
    return [v[0], v[2], -v[1]]


def write_vrma(path, rig, name, take, fps):
    human = [b for b in rig.bones if b not in rig.sprung and b in take[0].turns and not b.endswith("Eye") and b != "Vesper"]
    faces = sorted({key for shot in take for key in shot.face})
    nodes = [{"name": b, "translation": yup(rig.rest[b] - (rig.rest[rig.parent[b]] if rig.parent[b] in human else rig.rest[b] * 0)),
              "children": [human.index(c) for c in human if rig.parent[c] == b]} for b in human]
    nodes = [{k: v for k, v in n.items() if v != []} for n in nodes] + [{"name": f} for f in faces]
    data, views, accessors = b"", [], []

    def accessor(rows, kind):
        nonlocal data
        flat = [x for row in rows for x in row]
        views.append({"buffer": 0, "byteOffset": len(data), "byteLength": 4 * len(flat)})
        accessors.append({"bufferView": len(views) - 1, "componentType": 5126, "count": len(rows), "type": kind,
                          "min": [min(c) for c in zip(*rows)], "max": [max(c) for c in zip(*rows)]})
        data += struct.pack(f"<{len(flat)}f", *flat)
        return len(accessors) - 1

    times = accessor([(i / fps,) for i in range(len(take))], "SCALAR")
    channels, samplers = [], []

    def channel(node, path, rows, kind):
        samplers.append({"input": times, "output": accessor(rows, kind), "interpolation": "LINEAR"})
        channels.append({"sampler": len(samplers) - 1, "target": {"node": node, "path": path}})

    channel(0, "translation", [yup(shot.hips) for shot in take], "VEC3")
    for i, bone in enumerate(human):
        channel(i, "rotation", [(*yup(shot.turns[bone][1:]), shot.turns[bone].w) for shot in take], "VEC4")
    for i, face in enumerate(faces):
        channel(len(human) + i, "translation", [(shot.face.get(face, 0), 0, 0) for shot in take], "VEC3")
    humanoid = {"humanBones": {b: {"node": i} for i, b in enumerate(human)}}
    expressions = {"preset": {}, "custom": {}}
    for i, face in enumerate(faces):
        expressions["preset" if face in PRESETS else "custom"][face] = {"node": len(human) + i}
    gltf = {"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": [0, *range(len(human), len(nodes))]}], "nodes": nodes,
            "animations": [{"name": name, "channels": channels, "samplers": samplers}], "accessors": accessors, "bufferViews": views,
            "buffers": [{"byteLength": len(data)}], "extensionsUsed": ["VRMC_vrm_animation"],
            "extensions": {"VRMC_vrm_animation": {"specVersion": "1.0", "humanoid": humanoid, "expressions": expressions}}}
    head = json.dumps(gltf).encode()
    head += b" " * (-len(head) % 4)
    path.write_bytes(struct.pack("<4sIIII", b"glTF", 2, 28 + len(head) + len(data), len(head), 0x4E4F534A) + head
                     + struct.pack("<II", len(data), 0x004E4942) + data)
