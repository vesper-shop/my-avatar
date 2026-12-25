from dataclasses import dataclass, field
from functools import cached_property
from math import floor
from pathlib import Path

import bpy
from io_anim_bvh.import_bvh import read_bvh
from mathutils import Euler, Quaternion, Vector

from .pose import RELAXED, Pose, Step, X, frame, grip, pulse, rise, tail

FOLDER = Path(__file__).resolve().parents[2] / "input/motion"
FPS = 30
# Frames over which the end of a clip melts into the ones before its start.
FADE = 10

# Her legs against the performer's, whose hips and ankles stand this high in a T-pose.
SCALE, HIPS, ANKLE = 0.895, 0.939, 0.117
# Her hips and boots are wider, so each foot stands this much further out.
APART = 0.04

UP, LEFT, FRONT = Vector((0, 0, 1)), Vector((1, 0, 0)), Vector((0, -1, 0))
SOLE, TOES = Vector((0, -0.77, -0.64)), Vector((0, -0.92, -0.38))

# The bone that follows each joint, and where the joint's first two axes point in a T-pose.
JOINTS = {
    "Hips": ("hips", UP, -LEFT), "Spine": ("spine", UP, FRONT), "Chest": ("upperChest", UP, FRONT), "Neck": ("neck", UP, FRONT), "Head": ("head", UP, FRONT),
    "Shoulder_L": ("leftShoulder", LEFT, UP), "UpperArm_L": ("leftUpperArm", LEFT, UP), "LowerArm_L": ("leftLowerArm", LEFT, UP), "Hand_L": ("leftHand", LEFT, UP),
    "Shoulder_R": ("rightShoulder", LEFT, -UP), "UpperArm_R": ("rightUpperArm", LEFT, -UP), "LowerArm_R": ("rightLowerArm", LEFT, -UP), "Hand_R": ("rightHand", LEFT, -UP),
    "UpperLeg_L": ("leftUpperLeg", -UP, LEFT), "LowerLeg_L": ("leftLowerLeg", -UP, LEFT), "Foot_L": ("leftFoot", SOLE, LEFT), "Toes_L": ("leftToes", TOES, LEFT),
    "UpperLeg_R": ("rightUpperLeg", UP, LEFT), "LowerLeg_R": ("rightLowerLeg", UP, LEFT), "Foot_R": ("rightFoot", -SOLE, LEFT), "Toes_R": ("rightToes", -TOES, LEFT),
}


@dataclass
class Shot:
    turns: dict
    hips: Vector
    feet: dict


def blend(a, b, t):
    feet = {side: Step(foot.at.lerp(b.feet[side].at, t), foot.turn.slerp(b.feet[side].turn, t), foot.toes.slerp(b.feet[side].toes, t), foot.knee.lerp(b.feet[side].knee, t))
            for side, foot in a.feet.items()}
    return Shot({bone: turn.slerp(b.turns[bone], t) for bone, turn in a.turns.items()}, a.hips.lerp(b.hips, t), feet)


def shots(path):
    nodes = read_bvh(bpy.context, str(path), global_scale=0.01)[0]
    rest = {name: frame(*axes) for name, (_, *axes) in JOINTS.items()}
    root = nodes.pop("joint_Root")
    for i in range(1, len(root.anim_data)):
        turn, place, world, turns = {"joint_Root": X(90)}, {"joint_Root": Vector()}, {"joint_Root": Quaternion()}, {}
        for name, node in nodes.items():
            parent, (*offset, rx, ry, rz) = node.parent.name, node.anim_data[i]
            turn[name] = turn[parent] @ Euler((rx, ry, rz), node.rot_order_str[::-1]).to_quaternion()
            place[name] = place[parent] + turn[parent] @ Vector(offset)
            world[name] = turn[name] @ rest[name].inverted()
            turns[JOINTS[name][0]] = world[parent].inverted() @ world[name]
        # The performer's chest is one joint, hers are two.
        turns["chest"] = turns["upperChest"] = Quaternion().slerp(turns["upperChest"], 0.5)
        feet = {}
        for side, tag, apart in (("left", "_L", APART), ("right", "_R", -APART)):
            hip, knee, ankle = (place[joint + tag] for joint in ("UpperLeg", "LowerLeg", "Foot"))
            bend = knee - (hip + ankle) / 2 + 0.1 * (world["UpperLeg" + tag] @ FRONT)
            out = world["Foot" + tag] @ LEFT * apart
            feet[side] = Step((ankle - Vector((0, 0, ANKLE))) * SCALE + Vector((out.x, out.y, 0)), world["Foot" + tag], world["Toes" + tag], bend)
        yield Shot({bone: t for bone, t in turns.items() if "Leg" not in bone and "Foot" not in bone and "Toes" not in bone}, (place["Hips"] - Vector((0, 0, HIPS))) * SCALE, feet)


@dataclass
class Capture:
    file: str
    start: int
    end: int
    # A walk stays on the spot.
    travels: bool = False
    grip: tuple = RELAXED
    # Seconds between which she laughs.
    laughs: tuple = ()
    smile: float = 0
    seconds: float = field(init=False)

    def __post_init__(self):
        self.seconds = (self.end - self.start) / FPS

    @cached_property
    def shots(self):
        return list(shots(FOLDER / f"{self.file}.bvh"))

    def at(self, f):
        shot = blend(self.shots[floor(f)], self.shots[floor(f) + 1], f % 1)
        first, last = (self.shots[i].hips.xy.to_3d() for i in (self.start, self.end))
        shift = first + (last - first) * ((f - self.start) / (self.end - self.start) if self.travels else 0)
        shot.hips = shot.hips - shift
        for foot in shot.feet.values():
            foot.at = foot.at - shift
        return shot

    def __call__(self, t):
        count = self.end - self.start
        f, second = self.start + t * count, t * self.seconds
        shot, fade = self.at(f), rise(self.end - FADE, self.end, f)
        if fade:
            shot = blend(shot, self.at(f - count), fade)
        laugh = max((rise(a, a + 0.3, second) * rise(b, b - 0.3, second) for a, b in self.laughs), default=0)
        blink = max(pulse(at, 0.11, second % 3.4) for at in (1.1, 2.9))
        return Pose(
            turns=shot.turns | tail(round(self.seconds / 1.4) * t, 9, 8) | grip("left", self.grip) | grip("right", self.grip), hips=shot.hips, feet=shot.feet,
            face={"happy": laugh, "happy_mouth": self.smile * (1 - laugh), "brow_happy": self.smile, "blink": blink * (1 - laugh)})
