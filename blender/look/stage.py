import bpy
from mathutils import Vector

AMBIENT, KEY = 0.31, 2.5


def add(name, data, location, rotation):
    ob = bpy.data.objects.new(name, data)
    ob.location, ob.rotation_euler = location, rotation
    bpy.context.scene.collection.objects.link(ob)
    return ob


def aim(eye, target):
    return (Vector(target) - Vector(eye)).to_track_quat("-Z", "Y").to_euler()


# Reference art, light and camera around the model.
def set_stage(views):
    scene = bpy.context.scene

    # Body views are 2048 px at 0.893 mm per pixel, with the soles on row 1999.
    for name, file, location, turn in (("Ref_Front", "body_front", (0, 0.9, 0), 0), ("Ref_Left", "body_left", (-0.9, 0.008, 0), 1.5708)):
        ref = add(name, None, Vector(location) + Vector((0, 0, (1999 - 1024) * 0.893e-3)), (1.5708, 0, turn))
        ref.empty_display_type, ref.empty_display_size = "IMAGE", 2048 * 0.893e-3
        ref.data = bpy.data.images.load(str(views / f"{file}.png"))
        ref.hide_viewport = True

    scene.world = bpy.data.worlds.new("World")
    next(n for n in scene.world.node_tree.nodes if n.type == "BACKGROUND").inputs[0].default_value = (AMBIENT, AMBIENT, AMBIENT, 1)
    key = bpy.data.lights.new("Key", "SUN")
    # The outline hulls would cast shadows on the surfaces inside them.
    key.energy, key.use_shadow = KEY, False
    add("Key", key, (-1, -2, 3), aim((-0.8, -2, 1.7), (0, 0, 0)))

    lens = bpy.data.cameras.new("Camera")
    lens.lens = 70
    scene.camera = add("Camera", lens, (0, -6.2, 1), aim((0, -6.2, 1), (0, 0, 0.86)))
    scene.render.engine = "BLENDER_EEVEE"
    scene.view_settings.view_transform = "Standard"
    scene.render.resolution_x = scene.render.resolution_y = 1200
