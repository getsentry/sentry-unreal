# Plugin Architecture

## Platform Hierarchy

This is the class inheritance hierarchy, not the folder layout. Each platform folder is a direct sibling under `plugin-dev/Source/Sentry/Private/`. `Mac/MacSentrySubsystem.h` contains both macOS variants, selected by `USE_SENTRY_NATIVE`.

```
sentry-native (C/C++ SDK)
├── GenericPlatform/          # Base implementation for all sentry-native platforms
│   ├── Microsoft/            # Shared Windows + Xbox + WinGDK code
│   │   ├── Windows/          # Windows-specific overrides
│   │   └── Xbox/             # Xbox-specific overrides (private extension)
│   │   └── WinGDK/           # WinGDK-specific overrides (private extension)
│   ├── Mac/                  # macOS-specific overrides (native backend)
│   ├── Linux/                # Linux-specific overrides
│   ├── PlayStation/          # PlayStation-specific (private extension)
│   └── Switch/               # Nintendo Switch-specific (private extension)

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

The implementation is selected at compile time in `Private/HAL/PlatformSentrySubsystem.h`. It includes `COMPILED_PLATFORM_HEADER(SentrySubsystem.h)`, which resolves to `<Platform>/<Platform>SentrySubsystem.h`. On unsupported platforms, `Sentry.Build.cs` defines `SENTRY_PLATFORM_NULL` and the `Null/` stubs are used instead.
