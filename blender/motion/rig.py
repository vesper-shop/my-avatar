from dataclasses import dataclass
from math import acos, atan2, cos, degrees, sin

from mathutils import Quaternion, Vector

from .pose import Step, X, Y, Z, frame, grip, mirrored, rise

STEP = 1 / 60
# What a hand may not sink into, and the room that a cuff, a palm and a fingertip need.
BODY, CUFF, PALM, TIP = ("Col_Head", "Col_BustL", "Col_BustR"), 0.05, 0.045, 0.042
# The hair down her back is out of reach as well: it cannot make way for a whole arm.
MANE = {"node": "chest", "shape": "capsule", "offset": (0, -0.35, -0.45), "tail": (0, 0.3, -0.45), "radius": 0.5}


def zup(v):
    return Vector((v[0], -v[2], v[1]))


class Rig:
    # Every bone turns from an upright rest, as in a VRM file; `turn` is the world turn and `place` the joint position.
    def __init__(self, armature, springs):
        self.bones = [b.name for b in armature.data.bones]
        self.parent = {b.name: b.parent.name if b.parent else None for b in armature.data.bones}
        self.rest = {b.name: b.head_local.copy() for b in armature.data.bones}
        self.colliders = {c["name"]: c for c in springs["colliders"]}
        self.groups = {g["name"]: g["colliders"] for g in springs["colliderGroups"]}
        self.springs = springs["springs"]
        self.sprung = {j["node"] for s in self.springs for j in s["joints"]}
        self.tips, self.heading = {}, 0

    def attach(self, bone):
        parent = self.parent[bone]
        if not parent:
            return Quaternion(), self.rest[bone].copy()
        return self.turn[parent], self.place[parent] + self.turn[parent] @ (self.rest[bone] - self.rest[parent])

    def solve(self, pose):
        self.turn, self.place, limbs, turns = {}, {}, {}, dict(pose.turns)
        # The chains are carried along with the body, all but a part of its spin.
        side = turns["hips"] @ Vector((1, 0, 0))
        heading = degrees(atan2(side.y, side.x))
        self.trail, self.heading = Z(-0.3 * ((heading - self.heading + 180) % 360 - 180)), heading
        for side, hand in pose.hands.items():
            lift = Y(-16 * rise(1.25, 1.6, hand.at[2]))
            turns |= grip(side, hand.grip, hand.spread) | {side + "Shoulder": lift if side == "left" else mirrored(lift)}
        for bone in self.bones:
            if bone in self.sprung:
                continue
            base, self.place[bone] = self.attach(bone)
            if bone == "hips":
                self.place[bone] += pose.hips + Vector((0, 0, pose.hop))
            side = bone.removesuffix("UpperLeg").removesuffix("UpperArm")
            if bone.endswith("UpperLeg"):
                foot = pose.feet[side]
                limbs |= self.leg(side, foot if isinstance(foot, Step) else self.planted(side, foot, pose))
            if bone.endswith("UpperArm"):
                limbs |= self.arm(side, pose.hands[side], turns) if side in pose.hands else self.held(side, base, turns)
            self.turn[bone] = limbs[bone] if bone in limbs else base @ turns.get(bone, Quaternion())
        for spring in self.springs:
            self.swing(spring, turns)
        return {bone: self.attach(bone)[0].inverted() @ self.turn[bone] for bone in self.bones}

    # Bends two bones so that `end` reaches the target, with the middle joint towards `pole`; `flex` is where the lower bone folds at rest.
    def limb(self, root, joint, end, target, pole, flex):
        upper, lower, line = self.rest[joint] - self.rest[root], self.rest[end] - self.rest[joint], target - self.place[root]
        a, b, along = upper.length, lower.length, line.normalized()
        d = min(line.length, 0.9995 * (a + b))
        bend = acos((a * a + d * d - b * b) / (2 * a * d))
        out = (pole - along * pole.dot(along)).normalized()
        middle = (along * cos(bend) + out * sin(bend)) * a
        turn = frame(middle, along * sin(bend) - out * cos(bend)) @ frame(upper, flex).inverted()
        return turn, turn @ lower.rotation_difference(turn.inverted() @ (along * d - middle))

    def planted(self, side, foot, pose):
        ankle, toes = side + "Foot", side + "Toes"
        # The boot rolls over its toes or its heel.
        pivot = self.rest[toes] if foot.pitch > 0 else self.rest[ankle] + Vector((0, 0.04, -self.rest[ankle].z))
        stand = pivot + X(foot.pitch) @ (self.rest[ankle] - pivot) + Vector((foot.out if side == "left" else -foot.out, -foot.forward, foot.lift + pose.hop))
        # In the air the toes point along with the foot.
        grounded = rise(0.03, 0, foot.lift + pose.hop)
        curl = X(foot.pitch if foot.pitch < 0 else foot.pitch * (1 - grounded))
        return Step(stand - Vector((0, 0, self.rest[ankle].z)), X(foot.pitch), curl, Vector((0, -1, 0)))

    def leg(self, side, step):
        upper, lower, ankle, toes = (side + part for part in ("UpperLeg", "LowerLeg", "Foot", "Toes"))
        root, ball = self.rest[ankle], self.rest[toes]
        target = step.at + Vector((0, 0, root.z))
        # Neither the heel nor the tip of the boot goes through the floor.
        heel = step.turn @ Vector((0, 0.05, -root.z))
        tip = step.turn @ (ball - root) + step.toes @ Vector((0, -0.05, -ball.z))
        target.z += max(0, -target.z - min(heel.z, tip.z))
        thigh, shin = self.limb(upper, lower, ankle, target, step.knee, Vector((0, 1, 0)))
        return {upper: thigh, lower: shin, ankle: step.turn, toes: step.toes}

    # How far a hand has to move to keep its cuff, palm and fingers out of the body.
    def clearance(self, side, wrist, hand, turns):
        palm, points = side + "MiddleProximal", [(wrist, CUFF)]
        points.append((wrist + hand @ (self.rest[palm] - self.rest[side + "Hand"]), PALM))
        for tip in (bone for bone in self.bones if bone.startswith(side) and bone.endswith("Distal")):
            middle = self.parent[tip]
            place, turn, last = wrist, hand, side + "Hand"
            for bone in (self.parent[middle], middle, tip):
                place, turn, last = place + turn @ (self.rest[bone] - self.rest[last]), turn @ turns.get(bone, Quaternion()), bone
            points.append((place + turn @ (self.rest[tip] - self.rest[middle]), TIP))
        shift = Vector()
        for point, room in points:
            for collider in (*(self.colliders[name] for name in BODY), MANE):
                shift = self.pushed(point + shift, collider, room) - point
        return shift

    def arm(self, side, hand, turns):
        upper, lower, wrist = (side + part for part in ("UpperArm", "LowerArm", "Hand"))
        outward = 1 if side == "left" else -1
        chest, own = self.turn["upperChest"], lambda v: Vector((outward * v[0], v[1], v[2]))
        target = self.place["upperChest"] + chest @ (own(hand.at) - self.rest["upperChest"])
        turn = chest @ frame(own(hand.fingers), own(hand.palm)) @ frame(own((1, 0, 0)), Vector((0, 0, -1))).inverted()
        target += self.clearance(side, target, turn, turns)
        above, fore = self.limb(upper, lower, wrist, target, chest @ own(hand.elbow), Vector((0, -1, 0)))
        # The forearm takes over part of the wrist's roll.
        roll = (fore.inverted() @ turn).to_swing_twist("X")[1]
        return {upper: above, lower: fore @ Quaternion((1, 0, 0), 0.6 * roll), wrist: turn}

    def held(self, side, base, turns):
        upper, lower, wrist = (side + part for part in ("UpperArm", "LowerArm", "Hand"))
        above = base @ turns[upper]
        fore = above @ turns[lower]
        hand = fore @ turns[wrist]
        elbow = self.place[upper] + above @ (self.rest[lower] - self.rest[upper])
        end = elbow + fore @ (self.rest[wrist] - self.rest[lower])
        pole, flex = elbow - (self.place[upper] + end) / 2, Vector((0, -1, 0))
        before, after = (self.limb(upper, lower, wrist, target, pole, flex) for target in (end, end + self.clearance(side, end, hand, turns)))
        return {upper: after[0] @ before[0].inverted() @ above, lower: after[1] @ before[1].inverted() @ fore, wrist: hand}

    def swing(self, spring, turns):
        center = spring["center"]
        turn, place = self.turn[center], self.place[center]
        for joint, child in zip(spring["joints"], spring["joints"][1:]):
            bone, reach = joint["node"], self.rest[child["node"]] - self.rest[joint["node"]]
            base, self.place[bone] = self.attach(bone)
            goal = base @ turns.get(bone, Quaternion()) @ reach
            now, before = (place + self.trail @ turn @ tip for tip in self.tips.get(bone, [turn.inverted() @ (self.place[bone] + goal - place)] * 2))
            tip = now + (now - before) * (1 - joint["dragForce"]) + goal.normalized() * joint["stiffness"] * STEP + zup(joint["gravityDir"]) * joint["gravityPower"] * STEP
            tip = self.place[bone] + (tip - self.place[bone]).normalized() * reach.length
            for name in (name for group in spring["colliderGroups"] for name in self.groups[group]):
                tip = self.pushed(tip, self.colliders[name], joint["hitRadius"])
                tip = self.place[bone] + (tip - self.place[bone]).normalized() * reach.length
            self.tips[bone] = [turn.inverted() @ (p - place) for p in (tip, now)]
            self.turn[bone] = (base @ reach).rotation_difference(tip - self.place[bone]) @ base
        end = spring["joints"][-1]["node"]
        self.turn[end], self.place[end] = self.attach(end)

    def pushed(self, tip, collider, radius):
        node = collider["node"]
        start = self.place[node] + self.turn[node] @ zup(collider["offset"])
        axis = self.turn[node] @ (zup(collider["tail"]) - zup(collider["offset"])) if collider["shape"] == "capsule" else Vector()
        share = min(1, max(0, (tip - start).dot(axis) / axis.length_squared)) if axis.length else 0
        away = tip - start - axis * share
        gap = collider["radius"] + radius - away.length
        return tip + away.normalized() * gap if gap > 0 else tip


@dataclass
class Frame:
    turns: dict
    hips: Vector
    face: dict


def record(rig, clip, seconds, fps):
    # The first round only settles the springs, so the recorded one loops.
    rig.tips = {}
    count = round(seconds / STEP)
    for tick in range(-count, count + 1):
        pose = clip(tick % count / count)
        turns = rig.solve(pose)
        if tick >= 0 and tick % round(1 / STEP / fps) == 0:
            yield Frame(turns, rig.place["hips"], pose.face)
