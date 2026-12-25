import json
import sys
from pathlib import Path

sys.path.append(str(Path(__file__).parent))
sys.dont_write_bytecode = True

import bpy
from export.actions import add_actions
from export.vrma import write_vrma
from look.materials import dress
from look.review import render_review
from look.stage import set_stage
from motion.clips import CLIPS
from motion.rig import Rig, record

FPS = 30
ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build"

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.render.fps = FPS
bpy.ops.import_scene.gltf(filepath=str(BUILD / "vesper.glb"), disable_bone_shape=True)
armature = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")

rig = Rig(armature, json.loads((ROOT / "config/springbones.json").read_text()))
takes = {name: list(record(rig, clip, seconds, FPS)) for name, (clip, seconds) in CLIPS.items()}
(BUILD / "motion").mkdir(exist_ok=True)
for name, take in takes.items():
    write_vrma(BUILD / f"motion/{name}.vrma", rig, name, take, FPS)
add_actions(armature, takes, BUILD / "vesper.vrm")
bpy.ops.export_scene.gltf(filepath=str(BUILD / "motion/vesper.glb"), export_animation_mode="NLA_TRACKS", export_anim_slide_to_zero=True)

armature.hide_set(True)
dress(bpy.context.scene.objects, json.loads((ROOT / "config/materials.json").read_text())["materials"], BUILD / "textures")
set_stage(ROOT / "views")
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(BUILD / "vesper.blend"))
render_review(BUILD / "review")
