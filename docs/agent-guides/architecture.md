# Plugin Architecture

## Platform Hierarchy

This is the class inheritance hierarchy, not the folder layout. In this repo, the non-console platform folders are direct siblings under `plugin-dev/Source/Sentry/Private/`. Console implementations (Xbox, WinGDK, PlayStation, Switch) live in the private extension repos, not in this repo (see `consoles.md`). `Mac/MacSentrySubsystem.h` contains both macOS variants, selected by `USE_SENTRY_NATIVE`.

```
sentry-native (C/C++ SDK)
├── GenericPlatform/          # Base implementation for all sentry-native platforms
│   ├── Microsoft/            # Shared Windows + Xbox + WinGDK code
│   │   ├── Windows/          # Windows-specific overrides
│   │   ├── XSX, XB1          # Xbox overrides (private extension)
│   │   └── WinGDK            # WinGDK overrides (private extension)
│   ├── Mac/                  # macOS-specific overrides (native backend)
│   ├── Linux/                # Linux-specific overrides
│   ├── PS5                   # PlayStation overrides (private extension)
│   └── Switch, Switch2       # Nintendo Switch overrides (private extension)

sentry-cocoa (Objective-C SDK)
├── Apple/                    # Base implementation for all Apple platforms
│   ├── Mac/                  # macOS-specific overrides (cocoa backend)
│   └── IOS/                  # iOS-specific overrides

sentry-java (Java/Kotlin SDK)
└── Android/                  # Android implementation (JNI interop)

Null/                         # Stubs for unsupported platforms
```

## Crash Handler Backends

For `sentry-native` platforms SDK supports multiple crash handler backends. The backend is selected in `Sentry.Build.cs` at build time via the `UseNativeBackend` setting configured in `SentrySettings`.

| Platform             | Default backend | Alternative backend |
|----------------------|-----------------|---------------------|
| Windows (x64, ARM64) | Crashpad        | Native              |
| Linux (x64, ARM64)   | Crashpad        | Native              |
| macOS                | Cocoa           | Native              |
| Xbox/WinGDK          | Breakpad        | Native              |

For platforms with more than one backend, the platform's ThirdParty directory contains one subdirectory per backend (e.g. `Crashpad/` + `Native/`, `Cocoa/` + `Native/`, or `Breakpad/` + `Native/`). Console build rules and binaries come from the private extensions (see `consoles.md`).

## Platform Dispatch

Public API headers are in `plugin-dev/Source/Sentry/Public/`. Public classes forward to the abstract interfaces in `Private/Interface/` (e.g. `SentrySubsystemInterface.h`), which each platform implements.

The implementation is selected at compile time in `Private/HAL/PlatformSentrySubsystem.h`. It includes `COMPILED_PLATFORM_HEADER(SentrySubsystem.h)`, which the engine resolves to `<Platform>/<Platform>SentrySubsystem.h` for regular platforms and to `<Platform>SentrySubsystem.h` (no folder prefix) for platform extensions (`PLATFORM_IS_EXTENSION`), which is how console extension headers are found.

On platforms without an implementation, `Sentry.Build.cs` defines `SENTRY_PLATFORM_NULL` and the `Null/` stubs are used instead. This fallback only applies when the module rules class is `Sentry` itself (`GetType() == typeof(Sentry)`); console extensions subclass the rules and so skip it.
