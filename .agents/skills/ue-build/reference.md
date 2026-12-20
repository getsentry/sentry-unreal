# Game builds

## Game targets

After setting up the host tools, set `$platform` to the requested Unreal target. Keep `$config` at `Development` for integration tests. Use `Shipping` only when requested.

| Target | Platform |
| --- | --- |
| Windows, macOS, Linux | `Win64`, `Mac`, `Linux` |
| Linux ARM64 | `LinuxAArch64` on UE 4.27, `LinuxArm64` on UE5 |
| Android, iOS | `Android`, `IOS` |
| Consoles | Select the [extension target](../../../docs/agent-guides/consoles.md#extension-paths) and complete [setup](../../../docs/agent-guides/consoles.md#setup) before building. |

## Package a game

Use the [game target](#game-targets) in the same PowerShell session as the host setup. Add `-distribution` to BuildCookRun for Android Shipping or to reproduce the [Android CI build](../../../.github/workflows/build-android.yml).

```powershell
$uat = if ($IsWindows) { "$batch/RunUAT.bat" } else { "$batch/RunUAT.sh" }
& $uat BuildCookRun "-project=$project" "-archivedirectory=$repo/sample/dist" `
    "-platform=$platform" "-clientconfig=$config" -build -cook -stage -package -archive -nop4
```

Check the newly archived files in `sample/dist/` and report the artifact for the requested architecture and backend. A Mac host can archive an iOS `.app`. To make an installable IPA, verify signing and `embedded.mobileprovision`, then zip `Payload/SentryPlayground.app` as in the [Package and verify IPA step](../../../.github/workflows/build-ios.yml).
