---
name: ue-build
description: Compiles or packages the SentryPlayground sample game. Use for Unreal compile checks, editor builds for unit tests, or runnable builds for integration tests.
---

# Build SentryPlayground

## 1. Check prerequisites

Verify that `UNREAL_ENGINE_ROOT` points to the local engine installation. If it is unset or invalid, ask for the engine path. For a fresh checkout, follow [first setup](../../../CONTRIBUTING.md#first-setup) to link the plugin into the sample and download dependencies.

## 2. Resolve host tools

Run from the repository root in PowerShell 7. Keep the setup and the selected build command in the same session.

```powershell
$repo = git rev-parse --show-toplevel
$project = "$repo/sample/SentryPlayground.uproject"
$batch = "$env:UNREAL_ENGINE_ROOT/Engine/Build/BatchFiles"
$hostPlatform = if ($IsWindows) { 'Win64' } elseif ($IsMacOS) { 'Mac' } else { 'Linux' }
$build = if ($IsWindows) { "$batch/Build.bat" } else { "$batch/$hostPlatform/Build.sh" }
$uat = if ($IsWindows) { "$batch/RunUAT.bat" } else { "$batch/RunUAT.sh" }
$targetPlatform = $hostPlatform
$config = 'Development'
```

For game builds, override `$targetPlatform` and `$config` only as requested. Keep the host tools unchanged. If the target is ambiguous, ask which one to build.

Check [platform-specific details](reference.md) for Linux ARM64, Android, iOS, consoles or a requested crash backend.

## 3. Build

Run only the command for the selected mode. Increase the command timeout or monitor the build until it finishes.

### Compile the editor (default)

Use this for a general compile check or to prepare for editor unit tests.

```powershell
& $build SentryPlaygroundEditor $hostPlatform Development "-project=$project" -waitmutex
```

### Compile the game

Use this to check a specific game target, such as Android or Windows Shipping, without packaging it.

```powershell
& $build SentryPlayground $targetPlatform $config "-project=$project" -waitmutex
```

### Package the game

Use this for a runnable game. Integration tests require a `Development` package.

```powershell
& $uat BuildCookRun "-project=$project" "-archivedirectory=$repo/sample/dist" `
    "-platform=$targetPlatform" "-clientconfig=$config" -build -cook -stage -package -archive -nop4
```

## 4. Verify the result

Check the exit code and report the target, configuration and result. On failure, inspect the log path printed by the failing tool and report the first actionable error.

For packaged builds, verify that this run produced the requested artifact under `sample/dist/` and report its path.
