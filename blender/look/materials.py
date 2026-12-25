from math import pi

import bpy

from .stage import AMBIENT, KEY


def color_source(nodes, spec, texture, factor, folder):
    if "atlas" in spec:
        node = nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(str(folder / f"{spec['atlas']}_{texture}.png"), check_existing=True)
    else:
        node = nodes.new("ShaderNodeRGB")
        node.outputs[0].default_value = (*factor[:3], 1)
    return node.outputs[0]


def toon(material, spec, folder):
    nodes, links = material.node_tree.nodes, material.node_tree.links
    nodes.clear()
    light, rgb, band = nodes.new("ShaderNodeBsdfDiffuse"), nodes.new("ShaderNodeShaderToRGB"), nodes.new("ShaderNodeValToRGB")
    mix, glow, out = nodes.new("ShaderNodeMix"), nodes.new("ShaderNodeEmission"), nodes.new("ShaderNodeOutputMaterial")
    light.inputs["Color"].default_value = (1, 1, 1, 1)
    # MToon turns from shade to lit where N·L crosses the negated shift.
    turn, soft = -spec["mtoon"]["shadingShiftFactor"], 1 - spec["mtoon"]["shadingToonyFactor"]
    for stop, facing in zip(band.color_ramp.elements, (turn - soft, turn + soft)):
        stop.position = max(0, AMBIENT + KEY / pi * facing)
    mix.data_type = "RGBA"
    shade, lit, blended = mix.inputs[6], mix.inputs[7], mix.outputs[2]
    links.new(light.outputs[0], rgb.inputs[0])
    links.new(rgb.outputs[0], band.inputs[0])
    links.new(band.outputs[0], mix.inputs[0])
    links.new(color_source(nodes, spec, "Shade", spec["mtoon"]["shadeColorFactor"], folder), shade)
    links.new(color_source(nodes, spec, "BaseColor", spec.get("baseColorFactor"), folder), lit)
    links.new(blended, glow.inputs[0])
    links.new(glow.outputs[0], out.inputs[0])


def outline(ob, spec):
    material = bpy.data.materials.get(spec["name"] + "_Outline")
    if not material:
        material = bpy.data.materials.new(spec["name"] + "_Outline")
        nodes = material.node_tree.nodes
        nodes.clear()
        glow, out = nodes.new("ShaderNodeEmission"), nodes.new("ShaderNodeOutputMaterial")
        glow.inputs[0].default_value = (*spec["mtoon"]["outlineColorFactor"], 1)
        material.node_tree.links.new(glow.outputs[0], out.inputs[0])
        material.use_backface_culling = True
    ob.data.materials.append(material)
    hull = ob.modifiers.new("Outline", "SOLIDIFY")
    hull.thickness, hull.offset, hull.material_offset = spec["mtoon"]["outlineWidthFactor"], 1, 1
    hull.use_flip_normals, hull.use_rim = True, False


# Shows every part the way an MToon player would.
def dress(objects, materials, folder):
    for spec in materials:
        toon(bpy.data.materials[spec["name"]], spec, folder)
    for ob in objects:
        if ob.type == "MESH":
            spec = next(s for s in materials if s["name"] == ob.data.materials[0].name)
            if spec["mtoon"]["outlineWidthFactor"]:
                outline(ob, spec)
