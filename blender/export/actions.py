import json
import struct

import bpy


def expressions(vrm):
    data = vrm.read_bytes()
    gltf = json.loads(data[20:20 + struct.unpack("<I", data[12:16])[0]])
    groups = gltf["extensions"]["VRMC_vrm"]["expressions"]
    binds = {}
    for name, expression in (groups["preset"] | groups["custom"]).items():
        for bind in expression.get("morphTargetBinds", []):
            node = gltf["nodes"][bind["node"]]
            morph = gltf["meshes"][node["mesh"]]["extras"]["targetNames"][bind["index"]]
            binds.setdefault(node["name"], []).append((name, morph, bind["weight"]))
    return binds


def curves(action, owner, tracks):
    slot = action.slots.new(id_type=owner.id_type, name=owner.name)
    bag = action.layers[0].strips[0].channelbag(slot, ensure=True)
    for (path, index), values in tracks.items():
        curve = bag.fcurves.new(path, index=index)
        curve.keyframe_points.add(len(values))
        curve.keyframe_points.foreach_set("co", [x for i, value in enumerate(values) for x in (i + 1, value)])
        curve.update()
    return slot


def bone_tracks(armature, take):
    tracks = {}
    for bone in armature.data.bones:
        rest, last = bone.matrix_local.to_quaternion(), None
        for shot in take:
            turn = rest.inverted() @ shot.turns[bone.name] @ rest
            if last and turn.dot(last) < 0:
                turn.negate()
            last = turn
            for i in range(4):
                tracks.setdefault((f'pose.bones["{bone.name}"].rotation_quaternion', i), []).append(turn[i])
            if bone.name == "hips":
                for i, value in enumerate(rest.inverted() @ (shot.hips - bone.head_local)):
                    tracks.setdefault(('pose.bones["hips"].location', i), []).append(value)
    return tracks


def face_tracks(binds, take):
    tracks = {}
    for shot in take:
        weights = {}
        for name, morph, weight in binds:
            weights[morph] = weights.get(morph, 0) + weight * shot.face.get(name, 0)
        for morph, weight in weights.items():
            tracks.setdefault((f'key_blocks["{morph}"].value', 0), []).append(min(1, weight))
    return {key: values for key, values in tracks.items() if any(values)}


# Puts the takes one after another on the timeline, each on its own track.
def add_actions(armature, takes, vrm):
    scene, start = bpy.context.scene, 1
    binds = expressions(vrm)
    for name, take in takes.items():
        action = bpy.data.actions.new(name)
        action.layers.new("Motion").strips.new(type="KEYFRAME")
        slots = {armature: curves(action, armature, bone_tracks(armature, take))}
        for mesh, morphs in binds.items():
            keys = bpy.data.objects[mesh].data.shape_keys
            slots[keys] = curves(action, keys, face_tracks(morphs, take))
        for owner, slot in slots.items():
            track = (owner.animation_data or owner.animation_data_create()).nla_tracks.new()
            track.name = name
            strip = track.strips.new(name, start, action)
            strip.action_slot = slot
            strip.extrapolation = "NOTHING"
        scene.timeline_markers.new(name, frame=start)
        start += len(take) - 1
    scene.frame_start, scene.frame_end = 1, start - 1
