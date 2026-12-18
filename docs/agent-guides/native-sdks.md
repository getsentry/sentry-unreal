# Native SDKs

## API Lookup Order

When implementing features that wrap native SDK functionality, check APIs in the following order (proceed to next source only if previous is unavailable or lacks context):

1. **ThirdParty headers** - pre-built SDK headers and libraries:
    - `plugin-dev/Source/ThirdParty/Win64/` - sentry-native (C headers + .lib), subdirs: `Crashpad/`, `Native/`
    - `plugin-dev/Source/ThirdParty/WinArm64/` - same as Win64 for ARM64
    - `plugin-dev/Source/ThirdParty/Linux/` - sentry-native (C headers + .a), subdirs: `Crashpad/`, `Native/`
    - `plugin-dev/Source/ThirdParty/LinuxArm64/` - same as Linux for ARM64
    - `plugin-dev/Source/ThirdParty/Mac/` - subdirs: `Cocoa/` (Objective-C headers + .dylib), `Native/` (C headers + .a)
    - `plugin-dev/Source/ThirdParty/IOS/` - sentry-cocoa (Objective-C framework)
    - `plugin-dev/Source/ThirdParty/Android/` - sentry-java (.aar/.jar)

2. **Repo submodules** - full SDK sources in `modules/`:
    - `modules/sentry-native` - sentry-native submodule
    - `modules/sentry-cocoa` - sentry-cocoa submodule
    - `modules/sentry-java` - sentry-java submodule

3. **Local source** - Check env vars specifying local repository path; if not set, prompt user; if not provided, proceed to next source:
    - `SENTRY_NATIVE_PATH` - sentry-native repository
    - `SENTRY_COCOA_PATH` - sentry-cocoa repository
    - `SENTRY_JAVA_PATH` - sentry-java repository

4. **GitHub** - Fetch from GitHub as last resort:
    - [sentry-native](https://github.com/getsentry/sentry-native)
    - [sentry-cocoa](https://github.com/getsentry/sentry-cocoa)
    - [sentry-java](https://github.com/getsentry/sentry-java)
