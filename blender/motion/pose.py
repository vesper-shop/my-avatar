from dataclasses import dataclass, field, fields, is_dataclass
from math import pi, radians, sin

from mathutils import Matrix, Quaternion, Vector

# Turns are given around the axes of the T-pose: X to her left, Y backwards, Z up. Her left side is written, the right one mirrored.


def X(degrees):
    return Quaternion((1, 0, 0), radians(degrees))


def Y(degrees):
    return Quaternion((0, 1, 0), radians(degrees))


def Z(degrees):
    return Quaternion((0, 0, 1), radians(degrees))


def mirrored(turn):
    return Quaternion((turn.w, turn.x, -turn.y, -turn.z))


def frame(along, bend):
    a = along.normalized()
    b = (bend - a * bend.dot(a)).normalized()
    return Matrix((a, b, a.cross(b))).transposed().to_quaternion()


def rise(start, end, x):
    t = min(1, max(0, (x - start) / (end - start)))
    return t * t * (3 - 2 * t)


def pulse(centre, width, x):
    return rise(0, 1, 1 - abs(x - centre) / width)


def wave(cycles, delay=0):
    return sin(2 * pi * (cycles - delay))


# Curl in degrees of the thumb, index, middle, ring and little finger.
RELAXED, OPEN, PAW, VICTORY = (0, 14, 17, 20, 23), (0, 3, 3, 4, 6), (60, 62, 64, 66, 68), (66, 2, 2, 64, 66)


@dataclass
class Foot:
    forward: float = 0
    out: float = 0
    lift: float = 0
    # Degrees; positive lifts the heel, negative the toes.
    pitch: float = 0


# A foot placed in the world: the ankle's height is counted from where it stands, `knee` points the knee.
@dataclass
class Step:
    at: Vector
    turn: Quaternion
    toes: Quaternion
    knee: Vector


@dataclass
class Hand:
    # Where the wrist would be on the T-pose body, X outwards; the hand then follows the chest.
    at: tuple
    fingers: tuple
    palm: tuple
    elbow: tuple = (0.5, 0.8, -0.6)
    grip: tuple = RELAXED
    spread: float = 0


@dataclass
class Pose:
    turns: dict
    hips: Vector = field(default_factory=Vector)
    # Height of the whole body off the ground.
    hop: float = 0
    feet: dict = field(default_factory=lambda: {"left": Foot(), "right": Foot()})
    hands: dict = field(default_factory=dict)
    face: dict = field(default_factory=dict)


def mix(a, b, t):
    if is_dataclass(a):
        return type(a)(*(mix(getattr(a, f.name), getattr(b, f.name), t) for f in fields(a)))
    if isinstance(a, tuple):
        return tuple(mix(x, y, t) for x, y in zip(a, b))
    return a + (b - a) * t


def grip(side, curls, spread=0):
    turns = {"ThumbProximal": X(curls[0]) @ Z(-12 + 0.6 * curls[0]), "ThumbDistal": X(0.6 * curls[0])}
    for finger, curl, apart in zip(("Index", "Middle", "Ring", "Little"), curls[1:], (-spread, 0.7 * spread, 0, 0)):
        turns[finger + "Proximal"] = Z(apart) @ Y(curl)
        turns[finger + "Intermediate"] = Y(1.4 * curl)
        turns[finger + "Distal"] = Y(0.8 * curl)
    return {side + bone: turn if side == "left" else mirrored(turn) for bone, turn in turns.items()}


def arm(side, swing=0, lower=64, elbow=16, curl=14):
    turns = {"Shoulder": Y(3), "UpperArm": X(swing) @ Y(lower), "LowerArm": Z(-elbow), "Hand": Y(4)}
    curls = (0, curl, curl + 3, curl + 6, curl + 9)
    return {side + bone: turn if side == "left" else mirrored(turn) for bone, turn in turns.items()} | grip(side, curls)


def tail(cycles, reach, raised=0):
    turns = {f"Tail_0{k}": Z(reach * wave(cycles, 0.09 * k)) for k in range(1, 7)}
    turns["Tail_01"] = X(raised) @ turns["Tail_01"]
    return turns
