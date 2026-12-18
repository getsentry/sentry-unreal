# AGENTS.md

## Project Overview

This project is the Sentry SDK for Unreal Engine which provides crash and error monitoring as well as performance tracking for games built with Unreal Engine. It wraps multiple Sentry SDKs for supported platforms (`sentry-native` for Windows/Linux/macOS/Xbox/WinGDK/PlayStation/Nintendo, `sentry-cocoa` for macOS/iOS, `sentry-java` for Android) into a single Unreal Engine plugin and extends them with Unreal Engine-specific functionality.

## Area Guides

Read only the guide relevant to the task. Do not read all guides at startup.

| Area | Paths or task | Guide |
| --- | --- | --- |
| Plugin architecture | `plugin-dev/Source/Sentry/Private/` platform layout, compile-time platform selection, crash backends | `docs/agent-guides/architecture.md` |
| Native SDKs | Wrapping `sentry-native`, `sentry-cocoa` or `sentry-java` APIs | `docs/agent-guides/native-sdks.md` |
| Testing | Unit tests, `sample/` integration tests, `integration-test/` | `docs/agent-guides/testing.md` |
| Consoles | PS5, Xbox, WinGDK, Switch, private extension repos | `docs/agent-guides/consoles.md` |

## Crash Reporter

The plugin includes an optional external crash reporter - a .NET desktop application that shows a user-facing dialog when a crash occurs, allowing players to submit feedback and review crash details (tags, context, stacktrace). Supported on Windows, Linux, and macOS (x64 and ARM64).

- **Sources**: local checkout via `SENTRY_CRASH_REPORTER_PATH` env var

## Development Guidelines

### Project Setup

To work with the Unreal project, it has to be properly set up (symlink plugin source code into `sample/Plugins`, download dependencies).

```bash
# Initialize (first-time setup - downloads SDK dependencies via GitHub CLI, CI provides pre-built binaries)
pwsh ./scripts/init-win.ps1      # Windows
./scripts/init.sh                # macOS/Linux
```

To build platform SDKs and other dependencies locally (optional - useful when testing unreleased changes), use the `/build-deps` skill.

The `UNREAL_ENGINE_ROOT` environment variable points to the local Unreal Engine installation (source tree if available). Use it to build and to research engine behavior; if it is not set, ask the user for the path before falling back to online documentation.

Supported Unreal Engine versions are listed in `scripts/packaging/engine-versions.txt`. When using an engine built from source, the `.uproject` file will contain a GUID instead of a version number in the `EngineAssociation` field.

### Common Instructions

- Before implementing new plugin features that wrap existing native SDK functionality, examine the relevant SDK's API (`sentry-native`, `sentry-cocoa`, or `sentry-java`) to understand its usage, check platform availability, and identify interop requirements (JNI for Android, Objective-C++ for Apple). See `docs/agent-guides/native-sdks.md` for where to find SDK APIs.

- When introducing a new public API that becomes part of the common interface, ensure that a corresponding stub is added to its `Null` implementation to avoid compilation errors on unsupported platforms.

- When Android C++ code starts referencing a new `sentry-java` class through JNI (a new entry in `AndroidSentryJavaClasses.cpp`, a class named in a JNI signature, or a superclass that declares a called method), add a matching `-keep` rule to `proguardAdditions` in `Sentry_Android_UPL.xml`. Minified builds strip or rename anything not listed there. Keep the rules narrow (per class, never package-wide).

- Package plugin and update snapshot after adding/removing files under `plugin-dev` dir (use `/pack` skill).

- When adding or changing a `USentrySettings` property that may have platform, engine version, rebuild or experimental limitations, consider suggesting a label via metadata instead of `DisplayName` or `ToolTip` text (see `SentrySettingsLabels.h` for supported keys). Before suggesting, verify in the implementation and native backends that the limitation actually applies. Omit labels when the setting works on all supported platforms and engine versions, and don't label settings outside the current change.

### Code Style

- Source files require copyright notice: `Copyright (c) YYYY Sentry. All Rights Reserved.` (for `YYYY` use file creation year)
- Use file naming pattern `{Platform}SentryXxx.cpp` for platform implementations (e.g., AndroidSentrySubsystem.cpp)
- Avoid giving a `UENUM` and a `USTRUCT`/`UCLASS` the same base name after prefix stripping (e.g., `ESentryFoo` + `FSentryFoo` both become `SentryFoo` in Python). If unavoidable, add `meta = (ScriptName = "...")` to the `UENUM` to resolve the collision.
- Files must end with a single empty line (newline at EOF)

### Commits

- Use direct, capitalized commit subjects without conventional-commit prefixes.
- Do not add agent attribution trailers such as `Co-Authored-By`.

### Security

- Never commit secrets, credentials, API keys, or tokens to the repository
- Never print or display environment variables that may contain secrets (passwords, API keys, auth tokens, DSNs)
- When checking environment variables, only verify if they are set (non-empty, e.g. `[ -n "$VAR" ]`), don't output their values

### Documentation

When introducing a new SDK feature or changing existing behavior, consider whether the Unreal plugin documentation needs to be updated as part of the change.

For guidance on content, structure, and writing style, look for similar documentation in sibling SDKs. Reuse existing patterns whenever possible to keep documentation consistent across SDKs.

The `SENTRY_DOCS_PATH` environment variable points to a local checkout of the documentation repository where any required updates should be made.

## Quick References & Tips

### Useful Resources

- Main SDK documentation: https://develop.sentry.dev/sdk/overview/
- Internal contributing guide: https://docs.sentry.io/internal/contributing/
- Unreal Engine SDK documentation: https://docs.sentry.io/platforms/unreal/

### Other Related Code & Repositories

- [sentry-desktop-crash-reporter](https://github.com/getsentry/sentry-desktop-crash-reporter): external crash reporter dialog for Windows/Linux/macOS
- [toolkit](https://github.com/getsentry/toolkit) (`packages/cli`): the `sentry` CLI (replaces `sentry-cli`), used for uploading debug symbols for symbolicating stack traces gathered via the SDK
- [sentry-android-gradle-plugin](https://github.com/getsentry/sentry-android-gradle-plugin): uploading Android debug symbols
- [app-runner](https://github.com/getsentry/app-runner): PowerShell module used in integration tests
- [sentry-docs](https://github.com/getsentry/sentry-docs): documentation sources for Sentry products
