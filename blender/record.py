import sys
from pathlib import Path

import bpy
from mathutils import Vector

VIDEOS = Path(__file__).resolve().parent.parent / "release/video"
BACKDROP, SHADE = (0.55, 0.37, 0.33, 1), (0.2, 0.1, 0.09, 1)
# Frames averaged on each side, so the camera follows her without shaking.
STEADY = 22

scene = bpy.context.scene
camera = scene.camera


def node(tree, kind):
    return next(n for n in tree.nodes if n.type == kind)


# The camera sees a plain colour while the light on her stays the same.
def set_backdrop():
    tree = scene.world.node_tree
    seen, ray, mix = (tree.nodes.new(f"ShaderNode{kind}") for kind in ("Background", "LightPath", "MixShader"))
    seen.inputs[0].default_value = BACKDROP
    tree.links.new(ray.outputs["Is Camera Ray"], mix.inputs[0])
    tree.links.new(node(tree, "BACKGROUND").outputs[0], mix.inputs[1])
    tree.links.new(seen.outputs[0], mix.inputs[2])
    tree.links.new(mix.outputs[0], node(tree, "OUTPUT_WORLD").inputs[0])


# A soft round shade under her feet.
def add_shade():
    bpy.ops.mesh.primitive_plane_add(size=1.5)
    shade, material = bpy.context.object, bpy.data.materials.new("Shade")
    material.use_nodes = True
    material.surface_render_method = "BLENDED"
    tree = material.node_tree
    tree.nodes.clear()
    place, scale, ball, colour, clear, mix, out = (tree.nodes.new(f"ShaderNode{kind}") for kind in (
        "TexCoord", "Mapping", "TexGradient", "Emission", "BsdfTransparent", "MixShader", "OutputMaterial"))
    scale.inputs["Scale"].default_value = (1.34, 2, 1)
    ball.gradient_type = "QUADRATIC_SPHERE"
    colour.inputs[0].default_value = SHADE
    tree.links.new(place.outputs["Object"], scale.inputs[0])
    tree.links.new(scale.outputs[0], ball.inputs[0])
    tree.links.new(ball.outputs[0], mix.inputs[0])
    tree.links.new(clear.outputs[0], mix.inputs[1])
    tree.links.new(colour.outputs[0], mix.inputs[2])
    tree.links.new(mix.outputs[0], out.inputs[0])
    shade.data.materials.append(material)
    return shade


def follow(shade, start, end):
    armature = next(o for o in scene.objects if o.type == "ARMATURE")
    hips = []
    for frame in range(start, end + 1):
        scene.frame_set(frame)
        hips.append(armature.pose.bones["hips"].head.copy())
    camera.rotation_euler = (1.5, 0, 0)
    for i in range(len(hips)):
        near = hips[max(0, i - STEADY):i + STEADY + 1]
        middle = sum(near, Vector()) / len(near)
        camera.location, shade.location = (middle.x, middle.y - 6.6, 1.35), (hips[i].x, hips[i].y, 0.002)
        camera.keyframe_insert("location", frame=start + i)
        shade.keyframe_insert("location", frame=start + i)


set_backdrop()
shade = add_shade()
camera.data.sensor_fit, camera.data.sensor_height = "VERTICAL", 24
render = scene.render
render.resolution_x, render.resolution_y = 1080, 1440
scene.eevee.taa_render_samples = 16
render.image_settings.media_type = "VIDEO"
render.ffmpeg.format, render.ffmpeg.codec, render.ffmpeg.constant_rate_factor = "MPEG4", "H264", "HIGH"

names = sys.argv[sys.argv.index("--") + 1:]
starts = [m.frame for m in scene.timeline_markers] + [scene.frame_end + 1]
for marker, end in zip(list(scene.timeline_markers), starts[1:]):
    if names and marker.name not in names:
        continue
    follow(shade, marker.frame, end - 1)
    scene.frame_start, scene.frame_end = marker.frame, end - 1
    render.filepath = str(VIDEOS / f"{marker.name}.mp4")
    bpy.ops.render.render(animation=True)
