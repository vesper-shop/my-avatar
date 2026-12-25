from . import captured
from .posed import idle, jump, paws, peace

# Clip and its length in seconds.
CLIPS = {"idle": (idle, 4), "paws": (paws, 5), "peace": (peace, 4), "jump": (jump, 3)} | {
    name: (clip, clip.seconds) for name, clip in vars(captured).items() if isinstance(clip, captured.Capture)}
