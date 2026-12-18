# Plugin Architecture

## Platform Hierarchy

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

Each platform's ThirdParty directory contains subdirectories per backend (e.g. `Crashpad/` + `Native/`, `Cocoa/` + `Native/`, or `Breakpad/` + `Native/`).

Public API headers are in `plugin-dev/Source/Sentry/Public/`; abstract interfaces that platform implementations fulfil are in `Private/Interface/`.
