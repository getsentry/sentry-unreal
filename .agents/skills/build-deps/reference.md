# Component options

| Flag | Explicit checkout | Expected output |
| --- | --- | --- |
| `-Native` | `-NativePath` | Crashpad and Native for Windows or Linux, Native only for macOS |
| `-Cocoa` | `-CocoaPath` | iOS and macOS frameworks and libraries, built on macOS |
| `-Java` | `-JavaPath` | Android AARs and JAR from Gradle plus the matching sentry-native NDK release |
| `-CrashReporter` | `-CrashReporterPath` | .NET reporter for the host platform |

For the reporter, check the repository and revision in [sentry-crash-reporter.properties](../../../plugin-dev/sentry-crash-reporter.properties). The default checkout comes from `SENTRY_CRASH_REPORTER_PATH`.

Replace the placeholder with the local checkout. Flags can be combined in a single invocation.

```powershell
pwsh ./scripts/build-deps.ps1 -Native -NativePath "<sentry-native-checkout>"
pwsh ./scripts/build-deps.ps1 -Cocoa -Java
```
