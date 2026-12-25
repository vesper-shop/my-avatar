import bpy

from .stage import aim

STILLS = {
    "head_34": ((-0.75, -1.35, 1.62), (0, -0.02, 1.42)), "head_front": ((0, -1.35, 1.5), (0, 0, 1.46)),
    "head_side": ((1.6, -0.05, 1.5), (0, -0.05, 1.42)), "head_back": ((0.7, 1.6, 1.6), (0, 0.05, 1.35)),
    "full_front": ((0, -4.4, 1), (0, 0, 0.86)), "full_34": ((-2.4, -3.7, 1.2), (0, 0, 0.86)),
    "full_left": ((4.4, 0, 1), (0, 0, 0.86)), "full_back": ((1.6, 4.1, 1.2), (0, 0, 0.86)),
}

# Pictures of each clip, evenly spread.
SHOTS = 12


def render(path, eye, target, size):
    scene = bpy.context.scene
    scene.camera.location, scene.camera.rotation_euler = eye, aim(eye, target)
    scene.render.resolution_x = scene.render.resolution_y = size
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)


def render_review(folder):
    scene = bpy.context.scene
    armature = next(o for o in scene.objects if o.type == "ARMATURE")
    armature.data.pose_position = "REST"
    for name, (eye, target) in STILLS.items():
        render(folder / f"{name}.png", eye, target, 1200)
    armature.data.pose_position = "POSE"
    ends = [m.frame for m in scene.timeline_markers][1:] + [scene.frame_end + 1]
    for marker, end in zip(scene.timeline_markers, ends):
        for shot, frame in enumerate(range(marker.frame, end, -(-(end - marker.frame) // SHOTS))):
            scene.frame_set(frame)
            render(folder / f"{marker.name}_{shot:02}.png", (-1.9, -6, 1.3), (0, 0, 0.86), 900)
