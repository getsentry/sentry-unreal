---
name: ue-unit-test
description: Runs Sentry Unreal automation specs in the editor. Use to run the unit suite, verify a change against a specific spec, or diagnose an automation failure.
---

# Run unit tests

Use a current [host editor build](../ue-build/SKILL.md) of SentryPlayground. A compile-only build is sufficient.

Locate the editor under `$env:UNREAL_ENGINE_ROOT/Engine/Binaries/` in `Win64/`, `Mac/` or `Linux/`. Set `$editor` to the full path of `UnrealEditor-Cmd` (`.exe` on Windows). For older engines or missing executables, see [editor variants](reference.md#editor-variants).

Run in PowerShell 7 from the repo root. Use `Sentry` for the full group or set `$filter` to the requested automation name, such as `Sentry.SentryVariant`.

```powershell
$repo = git rev-parse --show-toplevel
$filter = 'Sentry'
& $editor "$repo/sample/SentryPlayground.uproject" `
    "-ReportExportPath=$repo/sample/Saved/Automation" `
    "-ExecCmds=Automation RunTests $filter;Quit" `
    "-TestExit=Automation Test Queue Empty" `
    -Unattended -NoPause -NoSplash -NullRHI -NoSound
```

Wait for the editor to finish. Verify that `sample/Saved/Automation/index.json` was written by this run and includes the requested tests. A zero exit code alone is insufficient.

Report `succeeded` and `failed` counts. For each failure, include the full test name and error messages from its report entries. For missing results, crashes or CI-only failures, see [diagnostics](reference.md#diagnostics).
