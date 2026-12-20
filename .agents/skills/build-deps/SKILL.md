---
name: build-deps
description: Rebuilds SDK dependencies or the Sentry Crash Reporter from local checkouts. Use to test unreleased changes or refresh the plugin's ThirdParty binaries.
---

# Build local dependencies

## 1. Select dependencies

The script replaces the plugin's prebuilt binaries. Select only the requested components. Combine flags as needed or use `-All` for every dependency supported on the host.

| Dependency | Flag | Path argument | Environment variable | Build output |
| --- | --- | --- | --- | --- |
| sentry-native | `-Native` | `-NativePath` | `SENTRY_NATIVE_PATH` | Crashpad and Native on Windows and Linux, Native only on macOS |
| sentry-cocoa | `-Cocoa` | `-CocoaPath` | `SENTRY_COCOA_PATH` | iOS and macOS artifacts, built on macOS only |
| sentry-java | `-Java` | `-JavaPath` | `SENTRY_JAVA_PATH` | Android AARs and JAR from Gradle plus the matching sentry-native NDK release |
| Sentry Crash Reporter | `-CrashReporter` | `-CrashReporterPath` | `SENTRY_CRASH_REPORTER_PATH` | .NET desktop app for the host platform |

## 2. Verify source paths

For each dependency, use the explicit path argument if supplied. Otherwise, use the corresponding environment variable. Verify that the checkout exists without printing environment values. If a path is missing or invalid, ask for the checkout path and pass it explicitly.

## 3. Run the build

Run [build-deps.ps1](../../../scripts/build-deps.ps1) from the repo root. Choose one invocation and replace any placeholder with the absolute checkout path.

```powershell
# All supported dependencies
pwsh ./scripts/build-deps.ps1 -All

# Selected dependencies on macOS
pwsh ./scripts/build-deps.ps1 -Cocoa -Java

# Explicit checkout
pwsh ./scripts/build-deps.ps1 -Native -NativePath "<path-to-sentry-native>"
```

Builds can exceed the default command timeout. Increase it or monitor the build until it finishes.

## 4. Verify outputs and clean stale artifacts

Check the log for skipped dependencies and confirm that each requested component was refreshed under `plugin-dev/Source/ThirdParty/`. If no path is supplied, the script can warn and skip a component without failing.

After a successful rebuild, remove only the generated `plugin-dev/Binaries/` and `plugin-dev/Intermediate/` directories. UnrealBuildTool can miss changes to ThirdParty binaries and link stale code.

## 5. Rebuild the sample

Suggest the [ue-build skill](../ue-build/SKILL.md) to recompile SentryPlayground against the new binaries before testing.
