skill := .claude/skills/qinglong-cpp3dmodeling-skills
engine := $(skill)/assets/engine
tools := $(skill)/scripts
python := .venv/bin/python -B
blender ?= $(HOME)/Library/Application Support/Steam/steamapps/common/Blender/Blender.app/Contents/MacOS/Blender

sources := $(wildcard src/*.cpp src/*/*.cpp)
objects := $(sources:src/%.cpp=build/obj/%.o) $(addprefix build/obj/engine/,export_glb.o export_vrm.o mikktspace.o)
# The rig sheet always holds one panel without the clothes; she is only shown dressed, so it is painted over.
rig_sheet := build/qa/stage5/stage5_rig_stress.png
stripped_panel := (600, 780, 1200, 1560)

CXXFLAGS := -std=c++17 -O2 -pthread -MMD -DAVATAR_CPU_ONLY -isystem $(engine) $(shell pkg-config --cflags libpng)

.PHONY: model blend check release video clean

model: build/vesper.vrm

build/vesper.vrm: build/vesper $(wildcard config/*.json views/*.png)
	$<

build/vesper: $(objects)
	$(CXX) -pthread $^ $(shell pkg-config --libs libpng) -o $@

build/obj/%.o: src/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/obj/engine/%.o: $(engine)/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/obj/engine/%.o: $(engine)/third_party/%.c
	@mkdir -p $(@D)
	$(CC) -O2 -c $< -o $@

blend: model
	"$(blender)" --background --factory-startup --python-exit-code 1 --python blender/build.py

check: blend
	node $(tools)/verify_avatar.mjs build/vesper.vrm --mode ortho,stage4 --out build/qa/stage4
	node $(tools)/verify_avatar.mjs build/vesper.vrm --mode rig --out build/qa/stage5
	$(python) -c "from PIL import Image; sheet = '$(rig_sheet)'; image = Image.open(sheet); image.paste('white', $(stripped_panel)); image.save(sheet)"
	node $(tools)/verify_avatar.mjs build/vesper.vrm --mode expressions --out build/qa/stage6
	node $(tools)/verify_avatar.mjs build/vesper.vrm --mode motion --out build/qa/stage7
	$(python) -W ignore $(tools)/audit_avatar.py build/vesper.vrm --stage 7 --anatomy-mode culled
	for clip in build/motion/*.vrma; do node $(tools)/verify_avatar.mjs build/vesper.vrm --mode motion --vrma $$clip --out build/qa/motion/$$(basename $$clip .vrma) || exit 1; done

release: blend
	mkdir -p release/motion
	cp build/vesper.vrm build/vesper.blend build/motion/vesper.glb release/
	cp build/motion/*.vrma release/motion/

# All clips, or the ones named: make video clips="wave run"
video:
	"$(blender)" --background release/vesper.blend --python-exit-code 1 --python blender/record.py -- $(clips)

clean:
	rm -rf build

-include $(objects:.o=.d)
