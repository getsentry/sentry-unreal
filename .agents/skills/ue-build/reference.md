# Platform-specific build details

## Linux ARM64

Set `$targetPlatform` to `LinuxAArch64` for UE 4.27 or `LinuxArm64` for UE5.

## Android

Set `$targetPlatform` to `Android`. Add `-distribution` to BuildCookRun for Shipping builds or when reproducing an Android CI build, including `Development`.

## iOS

Set `$targetPlatform` to `IOS`. On macOS, BuildCookRun can archive an `.app`. If an IPA is required, verify the signature and `embedded.mobileprovision`, then create a ZIP with `Payload/SentryPlayground.app` at its root and give it the `.ipa` extension.

## Consoles

Choose `$targetPlatform` from the [extension targets](../../../docs/agent-guides/consoles.md#extension-paths) and complete the [extension setup](../../../docs/agent-guides/consoles.md#setup) before building.

## Desktop crash backends

If the request specifies a [crash backend](../../../docs/agent-guides/plugin-implementation.md#crash-handler-backends), verify `UseNativeBackend` in [DefaultEngine.ini](../../../sample/Config/DefaultEngine.ini) before building.
