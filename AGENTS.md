# Repository instructions

- The character is an adult; follow `docs/DESIGN.md` for her look. She is modelled clothed: no bare-body renders, no underwear layers, modest proportions.
- Use only artwork the user picked for this project. Do not use the `qiye-*` art from my-design / my-sticker.
- Claude does all modelling and review; independent reviews use a fresh Claude subagent. The only external model allowed is Nano Banana 3 in Gemini, for the 2D reference art in `docs/PROMPTS.md`.
- Changes to the model need the `qinglong-cpp3dmodeling-skills` skill; the README says how to fetch it into `.claude/`. Follow its CPU profile with `--anatomy-mode culled`, use its engine and tools in place, and never copy or modify them.
- CPU runs skip the clearance check. Report it as skipped, never as passed, and inspect clipping in the renders.
- Commit only when asked.
