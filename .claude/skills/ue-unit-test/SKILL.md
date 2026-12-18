---
name: ue-unit-test
description: Run Sentry unit tests via Unreal automation
---

Run Sentry unit tests via Unreal Engine automation framework. The command, binary selection, report location and log fallback are described in the Unit Tests section of `docs/agent-guides/testing.md`; this skill adds the steps around it.

Prerequisite: the project must be built first (a compile-only editor build is sufficient). If unsure whether it's been built, ask the user. If not built, suggest running `/ue-build` first.

1. Check that `UNREAL_ENGINE_ROOT` is set (`[ -n "$UNREAL_ENGINE_ROOT" ]`, never print the value) and the path exists. Otherwise ask the user for the engine path.

2. Run the automation command from the guide, choosing the editor binary for the host OS and the engine version (`EngineAssociation` in `sample/SentryPlayground.uproject`).

The run can take longer than the default command timeout - run it in the background and monitor its output, or raise the timeout accordingly.

3. Report the results from `sample/Saved/Automation/index.json` (the exit code is not a reliable signal):

   - Summarize the number of passed and failed tests (`succeeded` / `failed` counts).
   - For each failed test, report its full name and the error messages from its report entries.

   If the report is missing or the run crashed, check `sample/Saved/Logs/` for the root cause.
