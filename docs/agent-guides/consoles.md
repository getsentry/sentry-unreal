# Consoles

## Extension paths

Use the private extension checkout for the target. Check the corresponding variable and ask for a path only if it is missing or invalid. Read the extension's `unreal/CONTRIBUTING.md` for SDK and engine prerequisites.

| Targets | Extension | Checkout variable |
| --- | --- | --- |
| PS5 | [sentry-playstation](https://github.com/getsentry/sentry-playstation) | `SENTRY_PLAYSTATION_PATH` |
| XSX, XB1, WinGDK | [sentry-xbox](https://github.com/getsentry/sentry-xbox) | `SENTRY_XBOX_PATH` |
| Switch, Switch2 | [sentry-switch](https://github.com/getsentry/sentry-switch) | `SENTRY_SWITCH_PATH` |

Look up the target's `SourceDir` in `$platformConfig` in [init-console-ext.ps1](../../scripts/init-console-ext.ps1) to find `unreal/<SourceDir>/Source/Sentry/Private/`. For changes to shared behavior, check [platform dispatch](plugin-implementation.md#platform-dispatch).

## Setup

From the repo root, choose one invocation.

```powershell
# Use configured checkouts for selected targets
./scripts/init-consoles.ps1 -PS5 -XSX

# Set up every target (requires all checkouts)
./scripts/init-consoles.ps1 -All

# Supply a single checkout explicitly
./scripts/init-console-ext.ps1 -Platform Switch -ExtensionPath "path/to/extension"
```

The script builds the extension and integrates it under `sample/Platforms/<Platform>/`.

- It replaces the copied binaries and headers in `Plugins/Sentry/Source/ThirdParty/<Platform>/`. Rerun setup after changing a native dependency.
- It links plugin sources, the descriptor, build rules and optional `<Platform>Engine.ini` for live editing. Edits through these links belong to the extension checkout.

Format Unreal sources by hand in UE style. Do not run clang-format in extension repos because their root configuration uses WebKit style.
