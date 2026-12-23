---
name: trident-dev
description: Develop and verify Project Trident, including the Godot Living Caribbean patrol, Island Passage tutorial, Southern Watch and their shared ocean rendering. Use for changes, bug fixes, testing or continuation of this repository.
---

Read AGENTS.md, TASKS.md and HANDOFF.md. Check git status and preserve unrelated edits. The baseline uses standard Godot 4.8 on Windows and GDScript. Run commands from the repository root. Do not couple simulation time to rendering. Preserve the 0.5 scenarios and avoid importing protected game assets. Treat gameplay probabilities, distances, clock compression and encounter scripts as fiction. Document new historical claims with sources.

For each playable build, exercise normal and adverse paths through Godot input, inspect screenshots, and run Verify.ps1. Treat timeouts, script errors and missing completion markers as failures. Use an isolated test save and never overwrite the player's patrol. Record exact controls, known gaps and verification results in the repo. Stage only project files. Commit locally once the change is coherent. Follow AGENTS.md for the authorized private GitHub push after verification.
