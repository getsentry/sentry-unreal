# AGENTS.md

## Project Overview

The Sentry SDK for Unreal Engine provides crash reporting, error tracking and performance monitoring for games built with Unreal Engine. It wraps platform-specific Sentry SDKs in a single plugin and extends them with Unreal-specific functionality.

## Guides and Skills

Read only the guides relevant to the task. Do not load all guides at startup.

| Guide | When to read |
| --- | --- |
| [Plugin implementation](docs/agent-guides/plugin-implementation.md) | Implementing or debugging plugin functionality, tracing platform-specific behavior or inspecting upstream SDKs |
| [Testing](docs/agent-guides/testing.md) | Writing or modifying unit and integration tests |
| [Consoles](docs/agent-guides/consoles.md) | Working with console platforms or their private extension repositories |

For builds, packaging and test runs, read the relevant `SKILL.md` in [.agents/skills/](.agents/skills/).

## Development Guidelines

### Common Instructions

- Before exposing an upstream SDK feature through the Unreal plugin, check its API, availability and interop requirements on each target platform.

- When introducing a new public API that becomes part of the common interface, ensure that a corresponding stub is added to its `Null` implementation to avoid compilation errors on unsupported platforms.

- When Android C++ code starts referencing a new `sentry-java` class through JNI (a new entry in `AndroidSentryJavaClasses.cpp`, a class named in a JNI signature, or a superclass that declares a called method), add a matching `-keep` rule to `proguardAdditions` in `Sentry_Android_UPL.xml`. Minified builds strip or rename anything not listed there. Keep the rules narrow (per class, never package-wide).

- After adding, renaming or removing files under `plugin-dev/`, follow the [`pack` skill](.agents/skills/pack/SKILL.md) to rebuild the plugin packages and check the snapshot. Accept only expected changes.

- When adding or changing a `USentrySettings` property that may have platform, engine version, rebuild or experimental limitations, consider suggesting a label via metadata instead of `DisplayName` or `ToolTip` text (see `SentrySettingsLabels.h` for supported keys). Before suggesting, verify in the implementation and native backends that the limitation actually applies. Omit labels when the setting works on all supported platforms and engine versions, and don't label settings outside the current change.

- Use `UNREAL_ENGINE_ROOT` for builds, editor tests and engine source research. If it is unset or the path is invalid, ask the user for the engine path.

- When adding a feature or changing user-facing behavior, check whether the Unreal SDK documentation needs updating. Use `SENTRY_DOCS_PATH` to locate the docs checkout and follow the style and structure of similar pages for other SDKs.

### Code Style

- Source files require copyright notice: `Copyright (c) YYYY Sentry. All Rights Reserved.` (for `YYYY` use file creation year)
- Use file naming pattern `{Platform}SentryXxx.cpp` for platform implementations (e.g., AndroidSentrySubsystem.cpp)
- Avoid giving a `UENUM` and a `USTRUCT`/`UCLASS` the same base name after prefix stripping (e.g., `ESentryFoo` + `FSentryFoo` both become `SentryFoo` in Python). If unavoidable, add `meta = (ScriptName = "...")` to the `UENUM` to resolve the collision.

### Commits

- Use direct, capitalized commit subjects without conventional-commit prefixes.
- Do not add agent attribution trailers such as `Co-Authored-By`.

### Security

- Never commit secrets, credentials, API keys, or tokens to the repository
- Never print or display environment variables that may contain secrets (passwords, API keys, auth tokens, DSNs)
- When checking environment variables, only verify if they are set (non-empty, e.g. `[ -n "$VAR" ]`), don't output their values
