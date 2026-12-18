# Native SDKs

## API Lookup Order

When implementing features that wrap native SDK functionality, check APIs in the following order (proceed to next source only if previous is unavailable or lacks context):

1. **ThirdParty headers** - pre-built SDK headers and libraries:
    - `plugin-dev/Source/ThirdParty/Win64/` - sentry-native (C headers + .lib), subdirs: `Crashpad/`, `Native/`; header at `<Backend>/include/sentry.h`
    - `plugin-dev/Source/ThirdParty/WinArm64/` - same as Win64 for ARM64
    - `plugin-dev/Source/ThirdParty/Linux/` - sentry-native (C headers + .a), subdirs: `Crashpad/`, `Native/`
    - `plugin-dev/Source/ThirdParty/LinuxArm64/` - same as Linux for ARM64
    - `plugin-dev/Source/ThirdParty/Mac/` - subdirs: `Cocoa/` (Objective-C headers + .dylib), `Native/` (C headers + .a)
    - `plugin-dev/Source/ThirdParty/IOS/` - sentry-cocoa (`SentryObjC.xcframework` for UE 5.5+, `SentryObjC.embeddedframework.zip` for older engines)
    - `plugin-dev/Source/ThirdParty/Android/` - sentry-java (.aar/.jar). These are compiled artifacts; read the Java/Kotlin API in `modules/sentry-java` instead.

2. **Repo submodules** - full SDK sources in `modules/`:
    - `modules/sentry-native` - sentry-native submodule
    - `modules/sentry-cocoa` - sentry-cocoa submodule
    - `modules/sentry-java` - sentry-java submodule

    If a submodule is empty, run `git submodule update --init modules/<sdk>`. The pinned submodule revision is the SDK version the repo expects (unless dependencies were rebuilt locally from another checkout with `build-deps`); prefer it over newer upstream code.

3. **Local source** - Check env vars specifying local repository path; if not set, prompt user; if not provided, proceed to next source:
    - `SENTRY_NATIVE_PATH` - sentry-native repository
    - `SENTRY_COCOA_PATH` - sentry-cocoa repository
    - `SENTRY_JAVA_PATH` - sentry-java repository

4. **GitHub** - Fetch from GitHub as last resort:
    - [sentry-native](https://github.com/getsentry/sentry-native)
    - [sentry-cocoa](https://github.com/getsentry/sentry-cocoa)
    - [sentry-java](https://github.com/getsentry/sentry-java)

## Where Wrappers Live

- sentry-native: `plugin-dev/Source/Sentry/Private/GenericPlatform/` (shared), with overrides in `Microsoft/`, `Windows/`, `Linux/` and `Mac/`
- sentry-cocoa: `plugin-dev/Source/Sentry/Private/Apple/` (Objective-C++), with overrides in `Mac/` and `IOS/`
- sentry-java: `plugin-dev/Source/Sentry/Private/Android/` via JNI (`Jni/`, `Infrastructure/AndroidSentryJavaClasses.cpp`)

When a wrapper adds to the common interface or references a new `sentry-java` class through JNI, the Null stub and Android `-keep` rule requirements in `AGENTS.md` apply.
