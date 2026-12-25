from dataclasses import replace
from math import pi, sin

from mathutils import Vector

from ..figure import (
    CLASPED,
    ON_HIP,
    PAW_HIGH,
    PAW_LOW,
    PEACE,
    RAISED,
    STAND,
    Figure,
    act,
    pose,
)
from ..pose import Foot, Pose, X, Y, Z, arm, pulse, tail, wave

HEEL = Foot(pitch=28)


def idle(t):
    breath, sway = wave(t), wave(t, 0.2)
    blink = max(pulse(at, 0.028, t) for at in (0.3, 0.76, 0.83))
    flick = pulse(0.54, 0.02, t) + 0.7 * pulse(0.6, 0.02, t)
    return Pose(
        turns={
            "hips": Y(1.2 * sway), "spine": Y(-1.4 * sway) @ X(-0.8 * breath), "chest": X(-1.3 * breath), "upperChest": X(-0.8 * breath),
            "neck": X(1.2 * breath), "head": Z(4 * wave(t, 0.35)) @ Y(3 + 3 * sway) @ X(1.5 * breath),
            **arm("left", swing=1.5 * sway, lower=64 - 1.2 * breath), **arm("right", swing=-1.5 * sway, lower=64 - 1.2 * breath),
            **tail(t, 7), "Ear_L_01": Y(16 * flick), "Ear_R_01": Y(-9 * pulse(0.62, 0.025, t)),
        },
        hips=Vector((0.008 * sway, 0, -0.004)), face={"blink": blink})


def paws(t):
    left = Figure(PAW_LOW, PAW_HIGH, pop=7, tilt=-10, dip=0.02, right_foot=HEEL, grin=1)
    right = Figure(PAW_HIGH, PAW_LOW, pop=-7, tilt=10, dip=0.02, left_foot=HEEL, grin=1)
    beat = 10 * t
    f = act([(0, STAND), (1, left), (2, right), (3, left), (4, right), (5, replace(left, laugh=1, grin=0)), (6, replace(right, laugh=1, grin=0)),
             (7, left), (8, right), (10, STAND)], beat)
    return pose(f, beat, 12, (2.5, 8.8))


def peace(t):
    beat = 8 * t
    ready = Figure(ON_HIP, PEACE, pop=-4, tilt=2, dip=0.03, grin=0.5)
    wink = Figure(ON_HIP, PEACE, pop=-9, twist=6, tilt=-12, look=-4, dip=0.012, left_foot=HEEL, grin=1, wink=1)
    f = act([(0, STAND), (1.4, ready), (2.2, wink), (3.4, wink), (4, replace(wink, dip=0.024, tilt=-8)), (4.6, wink), (6, replace(wink, wink=0)), (8, STAND)], beat)
    return pose(f, beat, 9, (0.7, 6.6))


def jump(t):
    beat = 6 * t
    crouch = Figure(CLASPED, CLASPED, lean=16, nod=-10, dip=0.09, grin=1)
    leap = Figure(RAISED, RAISED, lean=-4, nod=-6, laugh=1)
    f = act([(0, STAND), (1, crouch), (1.6, leap), (2.4, leap), (3, replace(crouch, dip=0.07, laugh=1, grin=0)), (3.6, leap), (4.2, leap),
             (4.8, replace(crouch, dip=0.05, laugh=1, grin=0)), (6, STAND)], beat)
    for start, end, height in ((1.35, 2.65, 0.16), (3.35, 4.45, 0.1)):
        if start < beat < end:
            f.hop = height * sin(pi * (beat - start) / (end - start))
            f.left_foot, f.right_foot = Foot(pitch=260 * f.hop, lift=0.5 * f.hop, forward=-0.6 * f.hop), Foot(pitch=200 * f.hop)
    return pose(f, beat, 10, (0.5, 5.6))
