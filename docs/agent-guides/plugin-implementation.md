# Plugin implementation

## Platform hierarchy

The [runtime module](../../plugin-dev/Source/Sentry/) keeps platform directories side by side under `Private/`. This table follows subsystem inheritance. Check the most specific override before changing a shared base.

| SDK | Base or implementation | Overrides and interop |
| --- | --- | --- |
| sentry-native (C/C++) | `GenericPlatform/` | `Linux/`, `Mac/` (native), `Microsoft/` and the PlayStation and Switch extensions |
| sentry-native (Microsoft) | `Microsoft/` | `Windows/` and the Xbox and WinGDK extensions |
| sentry-cocoa (Objective-C++) | `Apple/` | `IOS/` and `Mac/` (Cocoa) |
| sentry-java (JNI) | `Android/` | JNI wrappers in `Jni/` and class lookup in `Infrastructure/AndroidSentryJavaClasses.cpp` |

For implementations outside this checkout, use the [console extension paths](consoles.md#extension-paths).

## Platform dispatch

Trace a public call from [Public/](../../plugin-dev/Source/Sentry/Public/) through its [interface](../../plugin-dev/Source/Sentry/Private/Interface/) to the platform implementation. For example, [USentrySubsystem](../../plugin-dev/Source/Sentry/Private/SentrySubsystem.cpp) constructs `FPlatformSentrySubsystem`.

1. Check the module allowlist in [Sentry.uplugin](../../plugin-dev/Sentry.uplugin) and the defines in [Sentry.Build.cs](../../plugin-dev/Source/Sentry/Sentry.Build.cs) for the target.
2. [PlatformSentrySubsystem.h](../../plugin-dev/Source/Sentry/Private/HAL/PlatformSentrySubsystem.h) selects `Null/` when `SENTRY_PLATFORM_NULL` is defined. The fallback in the module rules only runs for `GetType() == typeof(Sentry)`. Extension subclasses supply their own rules.
3. Otherwise `COMPILED_PLATFORM_HEADER(SentrySubsystem.h)` selects the target header at compile time. When tracing an extension include, check how `PLATFORM_IS_EXTENSION` affects the header path in the selected engine. [MacSentrySubsystem.h](../../plugin-dev/Source/Sentry/Private/Mac/MacSentrySubsystem.h) selects its base class with `USE_SENTRY_NATIVE`.

## Native SDKs

### API lookup order

Use the [platform hierarchy](#platform-hierarchy) to identify the upstream SDK for the target. For shared SDK concepts, see [SDK Foundations](https://develop.sentry.dev/sdk/foundations/).

Use the first source that answers the question for the version being built.

1. Inspect the [ThirdParty headers](#thirdparty-headers) used by the build. For locally rebuilt binaries, consult the checkout that produced them.
2. Check `modules/<sdk>` for implementation details. If empty, run `git submodule update --init modules/<sdk>` from the repo root. The gitlink pins the expected revision. Downloaded CI artifacts may come from an earlier successful run.
3. Check the [local SDK checkouts](#local-sdk-checkouts). Ask for a missing path if needed and verify the revision before relying on a local API.
4. As a last resort, get the upstream URL from [.gitmodules](../../.gitmodules) and inspect the revision shown by `git ls-tree HEAD modules/<sdk>`.

### ThirdParty headers

Paths are relative to `plugin-dev/Source/ThirdParty/`. [Sentry.Build.cs](../../plugin-dev/Source/Sentry/Sentry.Build.cs) selects the include and library paths for the [configured backend](#crash-handler-backends).

| Directory | API source |
| --- | --- |
| `Win64/`, `WinArm64/`, `Linux/`, `LinuxArm64/` | `<Backend>/include/sentry.h` with libraries in `<Backend>/lib/` |
| `Mac/` | `Cocoa/include/` or `Native/include/sentry.h` |
| `IOS/` | `SentryObjC.xcframework` for UE 5.5+, `SentryObjC.embeddedframework.zip` on older engines |
| `Android/` | Only compiled AAR and JAR files. Read the Java/Kotlin source in `modules/sentry-java` |

### Local SDK checkouts

| SDK | Checkout variable |
| --- | --- |
| `sentry-native` | `SENTRY_NATIVE_PATH` |
| `sentry-cocoa` | `SENTRY_COCOA_PATH` |
| `sentry-java` | `SENTRY_JAVA_PATH` |

## Crash handler backends

`UseNativeBackend` in `USentrySettings` changes the build. Rebuild the target after changing it.

| Platform | Default | With `UseNativeBackend` |
| --- | --- | --- |
| Windows and Linux | Crashpad | Native |
| macOS | sentry-cocoa | sentry-native with the Native handler |
| Xbox and WinGDK | Breakpad | Native |

On Windows and Linux both handlers use sentry-native. On macOS the setting switches the entire SDK.

## Crash reporters

The handler captures the crash. Two separate groups in [SentrySettings.h](../../plugin-dev/Source/Sentry/Public/SentrySettings.h) control what happens next.

- **Sentry Crash Reporter** is an optional desktop dialog for reviewing the report and submitting feedback. `EnableExternalCrashReporter` requires a rebuild so the build rules can stage the executable. Windows and Linux ship x64 and ARM64 builds. macOS requires the native backend and the [download script](../../scripts/download-crash-reporter.ps1) fetches ARM64. For a local UI change, [rebuild the reporter](../../.agents/skills/build-deps/SKILL.md).
- **Unreal Crash Reporter** uses `CrashReporterUrl` for its upload endpoint. For missing tags or context, trace `EnableCrashReporterContextPropagation` through [GenericPlatform/CrashReporter](../../plugin-dev/Source/Sentry/Private/GenericPlatform/CrashReporter/).

## Debug symbol uploads

- For uploads from [post-build steps](../../plugin-dev/Scripts/post_build_steps.py), trace [upload_debug_symbols.py](../../plugin-dev/Scripts/upload_debug_symbols.py). Check the [CLI pin](../../plugin-dev/sentry-cli.properties) and [bundled executable sources](../../BUNDLED-EXECUTABLES.md#executables) to find the matching toolkit release.
- For Android, check `bUploadSymbols` and the legacy/current version branches in [Sentry_Android_UPL.xml](../../plugin-dev/Source/Sentry/Sentry_Android_UPL.xml). Use the matching [Android Gradle plugin](https://github.com/getsentry/sentry-android-gradle-plugin) revision when tracing Gradle behavior.
