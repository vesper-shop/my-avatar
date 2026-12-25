# my-avatar

A 3D model of Vesper (柒夜) made in code: C++ builds the mesh, textures and rig, Blender adds motion and renders.

![Vesper dancing](docs/demo.webp)

Her design is in [docs/DESIGN.md](docs/DESIGN.md) and the prompts for the reference art are in [docs/PROMPTS.md](docs/PROMPTS.md), both in Chinese.

## Output

Everything goes to `release/`, which is not committed.

| File | Use |
| --- | --- |
| `vesper.vrm` | VRM 1.0 model; hair, skirt and tail are simulated live |
| `motion/*.vrma` | Motions for the VRM model |
| `vesper.glb` | Model with all motions baked in, for Unity, Godot and the web |
| `vesper.blend` | Blender project; a timeline marker starts each clip |
| `video/*.mp4` | One video per clip |

Clips from motion capture: `walk`, `stroll`, `run`, `wave`, `farewell`, `bow`, `jazz`, `dance`. Made by hand: `idle`, `paws`, `peace`, `jump`.

To add a captured clip, put its BVH file in `input/motion/` and add a line to `blender/motion/clips/captured.py`.

## Build

Needs macOS, Xcode Command Line Tools, Node 22+, uv, `libpng`, `pkgconf` and Blender 5 (set another path with `blender=`). Fetch the modelling engine first:

```sh
git clone https://github.com/sdbds/qinglong-CPP3Dmodeling-skills .claude
git -C .claude checkout 85381e2
skill=.claude/skills/qinglong-cpp3dmodeling-skills
sh $skill/setup-uv.sh .
npm install --prefix $skill/scripts --ignore-scripts
$skill/scripts/node_modules/.bin/playwright-core install chromium --only-shell
```

```sh
make release              # model, motions and Blender project
make video                # all videos, about 30 minutes
make video clips="wave"   # only the named clips
make check                # reports in build/qa/, pictures in build/review/
```

The checks run on the CPU and skip cloth clearance, so look for clipping in the pictures.

## Layout

| Folder | Content |
| --- | --- |
| `input/`, `views/` | Original art and motion capture; aligned reference views |
| `config/` | Proportions, face anchors, materials, spring bones |
| `src/` | Shapes (`model/`), textures (`texture/`), weights and expressions (`rig/`) |
| `blender/` | Motion and hair physics (`motion/`), export (`export/`), materials and renders (`look/`) |

## Credits

- Motion capture: [Bandai-Namco-Research-Motiondataset](https://github.com/BandaiNamcoResearchInc/Bandai-Namco-Research-Motiondataset), CC BY-NC 4.0. The motions and videos made from it, including the one above, need the same credit and are not for commercial use.
- Engine and checks: [qinglong-CPP3Dmodeling-skills](https://github.com/sdbds/qinglong-CPP3Dmodeling-skills), AGPL-3.0, not included here.
