import itertools
from dataclasses import dataclass, field, replace

from mathutils import Vector

from .pose import (
    OPEN,
    PAW,
    VICTORY,
    Foot,
    Hand,
    Pose,
    X,
    Y,
    Z,
    mix,
    pulse,
    rise,
    tail,
    wave,
)

DOWN = Hand((0.3, -0.03, 0.89), (0.25, -0.1, -1), (-1, -0.1, -0.25))
PAW_HIGH = Hand((0.17, -0.17, 1.42), (-0.1, -1, -0.3), (0, 0.3, -1), grip=PAW)
PAW_LOW = Hand((0.13, -0.21, 1.25), (-0.1, -1, -0.3), (0, 0.3, -1), grip=PAW)
PEACE = Hand((0.215, -0.15, 1.36), (-0.2, -0.1, 1), (0, -1, -0.15), grip=VICTORY, spread=13)
RAISED = Hand((0.2, -0.05, 1.6), (0.15, 0, 1), (0, -1, 0), (1, 0.4, 0), OPEN)
CLASPED = Hand((0.035, -0.25, 1.24), (-0.1, -0.35, 1), (-1, 0, 0), grip=OPEN)
ON_HIP = Hand((0.2, -0.03, 0.97), (-0.5, -0.75, -0.4), (-0.8, 0.6, 0), (1, 0.5, 0.1))


@dataclass
class Figure:
    left: Hand
    right: Hand
    # Degrees; positive goes to her left, `lean` and `nod` forward.
    pop: float = 0
    twist: float = 0
    tilt: float = 0
    look: float = 0
    lean: float = 0
    nod: float = 0
    # Metres.
    dip: float = 0
    hop: float = 0
    left_foot: Foot = field(default_factory=Foot)
    right_foot: Foot = field(default_factory=Foot)
    grin: float = 0
    laugh: float = 0
    wink: float = 0


STAND = Figure(DOWN, DOWN, dip=0.004)


def between(keys, beat):
    (start, a), (end, b) = next(pair for pair in itertools.pairwise(keys) if beat <= pair[1][0])
    return mix(a, b, rise(0, 0.8, (beat - start) / (end - start)))


def act(keys, beat):
    # The head and the hands arrive a little after the body.
    late = between(keys, (beat - 0.12) % keys[-1][0])
    return replace(between(keys, beat), left=late.left, right=late.right, tilt=late.tilt, look=late.look, nod=late.nod)


def pose(f, beat, wag, blinks):
    ears = 5 * wave(beat / 2)
    return Pose(
        turns={
            "hips": Z(0.4 * f.twist) @ Y(-f.pop) @ X(0.3 * f.lean), "spine": Z(0.3 * f.twist) @ Y(0.8 * f.pop) @ X(0.4 * f.lean),
            "chest": Z(0.3 * f.twist) @ Y(0.5 * f.pop) @ X(0.3 * f.lean), "neck": Z(0.4 * f.look) @ Y(0.4 * f.tilt) @ X(0.3 * f.nod),
            "head": Z(0.6 * f.look) @ Y(0.6 * f.tilt) @ X(0.7 * f.nod), "Ear_L_01": Y(ears), "Ear_R_01": Y(-ears), **tail(beat / 2, wag, 10),
        },
        hips=Vector((0.0045 * f.pop, 0, -f.dip)), hop=f.hop, feet={"left": f.left_foot, "right": f.right_foot}, hands={"left": f.left, "right": f.right},
        face={"happy": f.laugh, "happy_mouth": f.grin, "brow_happy": f.grin, "aa": 0.35 * f.grin, "blink_smile_R": f.wink,
              "blink": max(pulse(at, 0.25, beat) for at in blinks) * (1 - f.laugh) * (1 - f.wink)})
