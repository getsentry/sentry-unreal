---
name: ue-build
description: Compiles SentryPlayground or cooks and packages a runnable game. Use for compile checks, editor builds for unit tests, and sample builds for integration tests.
---

# Build SentryPlayground

For a fresh checkout, follow [first setup](../../../CONTRIBUTING.md#first-setup). Confirm the [engine path](../../../AGENTS.md#common-instructions) before running the host tools.

Choose the build from the request. Default to a host editor compile check. Use a game target for a specific game platform or configuration, and [BuildCookRun](reference.md#package-a-game) when a runnable archive is needed.

Run this setup in PowerShell 7 from the repo root. Keep the host tools even when targeting another platform.

```powershell
$repo = git rev-parse --show-toplevel
$project = "$repo/sample/SentryPlayground.uproject"
$batch = "$env:UNREAL_ENGINE_ROOT/Engine/Build/BatchFiles"
$platform = if ($IsWindows) { 'Win64' } elseif ($IsMacOS) { 'Mac' } else { 'Linux' }
$build = if ($IsWindows) { "$batch/Build.bat" } else { "$batch/$platform/Build.sh" }
$config = 'Development'
```

For an editor build or unit tests, run the following command.

```powershell
& $build SentryPlaygroundEditor $platform Development "-project=$project" -waitmutex
```

For a game compile check, set the [target and configuration](reference.md#game-targets) first.

```powershell
& $build SentryPlayground $platform $config "-project=$project" -waitmutex
```

Allow time for the build to finish. Report the target, configuration and result. On failure, inspect the log path printed by the failing tool and report the first actionable error.
