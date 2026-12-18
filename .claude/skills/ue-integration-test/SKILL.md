---
name: ue-integration-test
description: Run integration tests using the Pester framework
---

Run integration tests for the Sentry Unreal SDK using the Pester framework and app-runner module. Prerequisites (PowerShell 7+, CMake 3.20+, Pester 5+), harness setup, environment variables and output files are described in the Integration Tests section of `docs/agent-guides/testing.md`; this skill adds the steps around them.

The test app must be a packaged `Development` build (`Shipping` builds lack log output required by tests). If not built, suggest running `/ue-build` (full package) first.

## Steps

### 1. Setup app-runner module

If `integration-test/build/` doesn't exist yet, configure it (no env vars needed):

```bash
cd integration-test && cmake -B build -S .
```

### 2. Locate the test application

Look for the packaged build in `sample/dist/` first (the default archive directory of `/ue-build`). UE 4.27 archives desktop builds into `<Platform>NoEditor/` instead of `<Platform>/`:

| Platform               | Expected path (UE5)                                                    | UE 4.27 folder     |
|------------------------|------------------------------------------------------------------------|--------------------|
| Windows                | `sample/dist/Windows/SentryPlayground.exe`                             | `WindowsNoEditor/` |
| macOS                  | `sample/dist/Mac/SentryPlayground.app/Contents/MacOS/SentryPlayground` | `MacNoEditor/`     |
| Linux                  | `sample/dist/Linux/SentryPlayground.sh`                                | `LinuxNoEditor/`   |
| Android (emulator)     | `sample/dist/Android/SentryPlayground-x64.apk`                         | same               |
| Android (device/cloud) | `sample/dist/Android/SentryPlayground-arm64.apk`                       | same               |
| iOS                    | `sample/dist/IOS/SentryPlayground.ipa`                                 | same               |

On a Mac host, BuildCookRun archives iOS as a `.app`, not an `.ipa`. Create the `.ipa` by zipping `Payload/SentryPlayground.app` (see the "Package and verify IPA" step in `.github/workflows/build-ios.yml`); the `.app` must contain `embedded.mobileprovision` to install on a device.

Resolve `SENTRY_UNREAL_TEST_APP_PATH` in this order:

1. If the expected file exists in `sample/dist/`, set the env var to its absolute path.
2. Otherwise, if `SENTRY_UNREAL_TEST_APP_PATH` is already set, use its current value.
3. Otherwise, ask the user for the path and set the env var to their input.

### 3. Verify environment variables

Check that required env vars are set with `[ -n "$VAR" ]`. Verify non-empty only, never print values.

- **Always:** `SENTRY_UNREAL_TEST_DSN`, `SENTRY_AUTH_TOKEN`, `SENTRY_UNREAL_TEST_APP_PATH`
- **Android and iOS via SauceLabs:** `SAUCE_USERNAME`, `SAUCE_ACCESS_KEY`, `SAUCE_REGION`, `SAUCE_DEVICE_NAME`, `SAUCE_SESSION_NAME` (SauceLabs runs are skipped unless all five are set). The device must exist in the region, and its datacenter suffix must match it (`us-west-1` requires `_sjc1`, `eu-central-1` requires `_fra1`).
- **Android via ADB (default):** a device or emulator visible via `adb devices`

If any required variable is missing, list which ones are missing and ask the user to set them before proceeding.

### 4. Select test file based on platform

- Windows, Linux, macOS: `Integration.Desktop.Tests.ps1`
- Android: `Integration.Android.Tests.ps1`
- iOS: `Integration.iOS.Tests.ps1` (SauceLabs only)

If the platform is unclear, ask the user.

### 5. Run tests

Execute from the `integration-test/` directory:

```bash
cd integration-test
pwsh -Command 'Invoke-Pester ./Integration.<Desktop|Android|iOS>.Tests.ps1'
```

When iterating on a single test, filter by its name instead of rerunning the whole suite:

```bash
pwsh -Command 'Invoke-Pester ./Integration.Desktop.Tests.ps1 -FullNameFilter "*crash*"'
```

The full suite can take longer than the default command timeout - run it in the background and monitor its output, or raise the timeout accordingly.

### 6. Check results

If tests fail, check `integration-test/output/`: app stdout/stderr logs and `*-result.json` (desktop), `*-logcat.txt` (Android), and `event-*.json` (events fetched from the Sentry API).

The `SENTRY_APP_RUNNER` environment variable, if set, points to the app-runner module source code for deeper investigation.
