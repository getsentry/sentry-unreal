# Consoles

Console support (PlayStation, Xbox/WinGDK, Switch) is provided via private plugin extensions stored in separate repositories:

- [sentry-playstation](https://github.com/getsentry/sentry-playstation) → PS5
- [sentry-xbox](https://github.com/getsentry/sentry-xbox) → XSX, XB1, WinGDK
- [sentry-switch](https://github.com/getsentry/sentry-switch) → Switch, Switch2

## Extension paths

Local checkouts may be set via environment variables. Check them first, and only ask for a path if they aren't set or are invalid.

- `SENTRY_PLAYSTATION_PATH`
- `SENTRY_XBOX_PATH`
- `SENTRY_SWITCH_PATH`

## Setup

```pwsh
./scripts/init-consoles.ps1 -All                                                  # All platforms (uses env vars)
./scripts/init-consoles.ps1 -PS5 -XSX                                             # Specific platforms: -Switch -Switch2 -PS5 -XSX -XB1 -WinGDK
./scripts/init-console-ext.ps1 -Platform Switch -ExtensionPath <path-to-extension> # One platform, no env vars needed
```

This builds extensions and integrates them into `sample/Platforms/{Platform}/`:
- **Binaries copied** to `Plugins/Sentry/Source/ThirdParty/`
- **Sources symlinked** for live editing (changes go directly to extension repo)
- **Config symlinked** (`{Platform}Engine.ini`)

Console SDK, environment and Unreal Engine setup requirements are in each extension repo's `unreal/CONTRIBUTING.md`.

## Extension structure

```
sentry-{platform}/unreal/
├── Sentry/Source/Sentry/Private/   # Platform implementation ({Platform}SentrySubsystem.cpp)
└── sample-config/                  # Platform-specific sample project settings
```

## Adding console-specific features

- Edit the symlinked sources; changes land in the extension repo. Follow the same patterns as the main plugin (`{Platform}SentryXxx.cpp`).
- Do not run clang-format in extension repos: their root `.clang-format` uses WebKit style, which mangles the UE-style sources under `unreal/`. Format by hand in UE style.
