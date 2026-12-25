from ..capture import Capture
from ..pose import OPEN

walk = Capture("walk_feminine", 129, 249, travels=True, smile=0.3)
stroll = Capture("walk_happy", 46, 138, travels=True, smile=1)
run = Capture("run_happy", 13, 128, travels=True, smile=0.6)
wave = Capture("byebye_happy", 34, 216, grip=OPEN, smile=1, laughs=((1, 3),))
farewell = Capture("bye_feminine", 28, 233, grip=OPEN, smile=0.6, laughs=((2.5, 4.5),))
bow = Capture("bow_feminine", 8, 158, smile=0.4)
jazz = Capture("dance-short_normal", 271, 474, smile=0.6)
dance = Capture("dance-long_normal", 316, 4270, smile=0.6, laughs=tuple((s, s + 2.5) for s in range(8, 130, 15)))
