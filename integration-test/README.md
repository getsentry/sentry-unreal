# Sentry Unreal Integration Tests

This directory contains integration tests for the Sentry Unreal SDK using Pester (PowerShell testing framework).

Supports testing on:
- **Windows** - Desktop (x64)
- **Linux** - Desktop (x64)
- **macOS** - Desktop (arm64)
- **Android** - Local device/emulator (via adb) or SauceLabs Real Device Cloud
- **iOS** - SauceLabs Real Device Cloud

The desktop test script (`Integration.Desktop.Tests.ps1`) auto-detects the host platform and adjusts test selection based on the active crash handler backend (Crashpad or Cocoa vs. Native). Some tests are skipped on certain backend combinations — see notes under [Test Coverage](#test-coverage).

## Prerequisites

### Common Requirements

- **PowerShell 7+** (Core edition)
- **CMake 3.20+**
- **Pester 5+** - Install with: `Install-Module -Name Pester -Force -SkipPublisherCheck`
- **Packaged SentryPlayground application** in Development configuration (from a local build or CI artifact)
- **Environment variables**:
  - `SENTRY_UNREAL_TEST_DSN` - Sentry test project DSN
  - `SENTRY_AUTH_TOKEN` - Sentry API authentication token
  - `SENTRY_UNREAL_TEST_APP_PATH` - Absolute path to the SentryPlayground executable, Linux launch script, APK or IPA
  - `SENTRY_UNREAL_TEST_ENGINE_VERSION` - Set to `4.27` on Linux when testing UE 4.27 to skip a memory corruption case that can hang

### Android-Specific Requirements

The suite runs both targets if a device is connected via adb and SauceLabs is configured. If neither is available, local runs skip the Android tests.

#### Option A: Local Testing (via adb)
- **Android device or emulator** connected and visible via `adb devices`
- **ADB (Android Debug Bridge)** installed and in PATH

#### Option B: Cloud Testing (via SauceLabs)
- **SauceLabs account** with Real Device Cloud access
- **Additional environment variables**:
  - `SAUCE_USERNAME` - SauceLabs username
  - `SAUCE_ACCESS_KEY` - SauceLabs access key
  - `SAUCE_REGION` - SauceLabs region (e.g., `us-west-1`, `eu-central-1`)
  - `SAUCE_DEVICE_NAME` - Device name available in the specified region (must match region datacenter suffix)
  - `SAUCE_SESSION_NAME` - Session name for SauceLabs dashboard

Both mobile suites skip the SauceLabs target locally if any of these five variables are missing. When `CI=true`, missing SauceLabs settings fail test discovery.

### iOS-Specific Requirements

The iOS suite runs on physical devices through SauceLabs. It requires the same SauceLabs account and environment variables as Android, plus a signed `.ipa` (see `fastlane/` and the `build-ios` CI workflow).

**Note**: The device name must match a device available in your SauceLabs region. Device names include a datacenter suffix that must align with the region:
- `us-west-1` → devices ending in `_sjc1` (San Jose DC1)
- `eu-central-1` → devices ending in `_fra1` (Frankfurt DC1)
- `us-east-4` → devices ending in `_use1` (US East DC1)

Example combinations:
- Region: `us-west-1`, Device: `Samsung_Galaxy_S23_15_real_sjc1` ✓
- Region: `eu-central-1`, Device: `Samsung_Galaxy_S23_15_real_sjc1` ✗ (mismatch)

## Setup

### 1. Configure Integration Test Environment

Run CMake to download required PowerShell modules (app-runner):

```bash
cd integration-test
cmake -B build -S .
```

This will:
- Download `app-runner` from GitHub (contains SentryApiClient and test utilities)
- Generate `TestConfig.local.ps1` with module paths

**Note**: CMake configuration can be run without setting environment variables. The environment variables are only required at test runtime and will be validated by the test script itself.

### 2. Get SentryPlayground Application

#### Option A: Download from CI Artifacts

1. Go to [GitHub Actions](https://github.com/getsentry/sentry-unreal/actions/workflows/ci.yml)
2. Find a successful workflow run
3. Download the appropriate artifact:
   - `UE X.X sample build (Windows, crashpad)` or `UE X.X sample build (Windows, native)`
   - `UE X.X sample build (Linux, crashpad)` or `UE X.X sample build (Linux, native)`
   - `UE X.X sample build (macOS, cocoa)` or `UE X.X sample build (macOS, native)`
   - `UE X.X sample build (iOS)` for iOS testing
   - `UE X.X sample build (Android)` for Android testing
4. Extract to a known location

#### Option B: Build Locally

Follow the standard Unreal Engine build process for the [sample](../sample/) project.

## Running Tests

Run the example for your platform from the repository root after replacing the placeholder values.

### Windows

```powershell
# Set environment variables
$env:SENTRY_UNREAL_TEST_DSN = "https://key@org.ingest.sentry.io/project"
$env:SENTRY_AUTH_TOKEN = "sntrys_your_token_here"
$env:SENTRY_UNREAL_TEST_APP_PATH = "C:/path/to/SentryPlayground.exe"

# Run tests
cd integration-test
Invoke-Pester Integration.Desktop.Tests.ps1
```

### Linux / macOS

```bash
# Set environment variables
export SENTRY_UNREAL_TEST_DSN="https://key@org.ingest.sentry.io/project"
export SENTRY_AUTH_TOKEN="sntrys_your_token_here"

if [ "$(uname -s)" = "Darwin" ]; then
    export SENTRY_UNREAL_TEST_APP_PATH="/path/to/SentryPlayground.app/Contents/MacOS/SentryPlayground"
else
    export SENTRY_UNREAL_TEST_APP_PATH="/path/to/SentryPlayground.sh"
fi

# Run tests
cd integration-test
pwsh -Command "Invoke-Pester Integration.Desktop.Tests.ps1"
```

### Android

```powershell
# Set environment variables
$env:SENTRY_UNREAL_TEST_DSN = "https://key@org.ingest.sentry.io/project"
$env:SENTRY_AUTH_TOKEN = "sntrys_your_token_here"
$env:SENTRY_UNREAL_TEST_APP_PATH = "/path/to/SentryPlayground.apk"

# Ensure device/emulator is connected (for ADB)
adb devices

# Set these only if you want to run on SauceLabs
$env:SAUCE_USERNAME = "your-saucelabs-username"
$env:SAUCE_ACCESS_KEY = "your-saucelabs-access-key"
$env:SAUCE_REGION = "us-west-1"
$env:SAUCE_DEVICE_NAME = "Samsung_Galaxy_S23_15_real_sjc1"
$env:SAUCE_SESSION_NAME = "My Custom Test Session"

# Run tests on all configured targets
cd integration-test
Invoke-Pester Integration.Android.Tests.ps1
```

### iOS

```powershell
# Set environment variables
$env:SENTRY_UNREAL_TEST_DSN = "https://key@org.ingest.sentry.io/project"
$env:SENTRY_AUTH_TOKEN = "sntrys_your_token_here"
$env:SENTRY_UNREAL_TEST_APP_PATH = "/path/to/SentryPlayground.ipa"

# Set credentials (SauceLabs is the only supported target)
$env:SAUCE_USERNAME = "your-saucelabs-username"
$env:SAUCE_ACCESS_KEY = "your-saucelabs-access-key"
$env:SAUCE_REGION = "us-west-1"
$env:SAUCE_DEVICE_NAME = "iPhone_17_.*_real_sjc1"
$env:SAUCE_SESSION_NAME = "My Custom Test Session"

# Run tests
cd integration-test
Invoke-Pester Integration.iOS.Tests.ps1
```

**Note**: Ensure `SAUCE_DEVICE_NAME` matches a device available in your `SAUCE_REGION`. See the [SauceLabs Platform Configurator](https://app.saucelabs.com/live/web-testing) to find available devices for your region.

## Test Coverage

The integration tests cover:

### Crash Capture Tests

Runs once per crash type. The desktop suite parameterizes over: `NullPointer`, `StackOverflow`, `MemoryCorruption`, `Assert`, `OutOfMemory`. `OutOfMemory` is skipped on Linux and macOS (memory overcommit makes the OOM condition unreliable to trigger).

- Application crashes with non-zero exit code on desktop
- The GUID printed before the crash matches the `test.crash_id` tag on the captured event
- Crash event appears in Sentry
- Exception information is present
- Stack traces are captured
- User context is included
- Integration test tags are set
- CrashType tag matches the crash type where available
- Breadcrumbs are collected

**Note**: On Android, iOS and macOS with the Cocoa backend, the suite relaunches the app with `-init-only` to upload the crash. Android reports these crashes as `native`. The Cocoa backend reports them as `cocoa`.

### Ensure Capture Tests

- Application exits cleanly after a non-fatal `ensure()` failure
- The GUID printed by the app matches the `test.ensure_id` tag and TEST_RESULT indicates success
- Ensure event appears in Sentry with exception type "Ensure failed"
- Desktop checks user context and integration test tags, and checks the stack trace except on macOS with Cocoa. All suites check the CrashType tag

### Hang Tracking Tests

Windows and Linux test engine and native hang detection. Android tests native hang detection. On macOS, only the native backend runs hang tests.

- Application exits cleanly after a tracked hang
- Hang event appears in Sentry with the `AppHang` mechanism and the expected exception type (`App Hanging` for engine detection, `AppHang` for native detection)
- Stack trace and CrashType tag are present

### Session Replay and Game State Tests

- Desktop replay tests verify that the crash links to the recorded replay and that the recording contains the expected breadcrumbs
- Desktop game state tests check for a `game_state.jsonl` attachment on the crash event

### Message Capture Tests

- Application exits cleanly (exit code 0 on Windows/Linux/macOS, Android doesn't report exit codes)
- Event ID is captured from output
- TEST_RESULT indicates success
- Message event appears in Sentry
- Message content is correct
- User context is included
- Integration test tags are set
- Breadcrumbs are collected
- Local scope attachment is present and attachment removed by BeforeSendHandler is absent

**Note**: On Android, message events have platform `java`.

### Scoped Event Capture Tests

Desktop-only.

- Application exits cleanly
- TEST_RESULT indicates success
- Event captured with a local scope appears in Sentry
- Local scope tag is present
- Event has the default `error` level when the local scope doesn't set a level

### Feedback Capture Tests

- Feedback is retrieved using the token printed by the app
- Feedback message and name match the submitted values
- Contact email is redacted where the feedback hook runs

### Structured Logging Tests

- Application exits cleanly
- Test ID is captured from output
- TEST_RESULT indicates success
- Structured log appears in Sentry with correct message and severity
- Test ID attribute matches captured ID
- Attribute added by BeforeLogHandler is present
- Attribute removed by BeforeLogHandler is absent
- Global attribute set on subsystem is present
- Global attribute removed from subsystem is absent

### Metrics Capture Tests

- Application exits cleanly
- Test ID is captured from output
- TEST_RESULT indicates success
- Counter, distribution, and gauge metrics appear in Sentry with correct names, types, and values
- Attribute added by BeforeMetricHandler is present
- Attribute removed by BeforeMetricHandler is absent
- Test ID attribute matches captured ID
- Global attributes added and removed on the subsystem are reflected in captured metrics

### Tracing Capture Tests

- Application exits cleanly
- Trace ID is captured from output
- Transaction appears in Sentry with correct name and operation
- Transaction tags are present
- Child spans exist with correct operations and descriptions
- Span hierarchy (parent-child relationships) is correct
- Explicit transaction and child span timestamps match the supplied values

## Output

The harness saves timestamped Sentry API responses to `integration-test/output/`. Look for files matching the scenario you ran.

- `*-event-*.json` and `*-attachments-*.json` - Events and attachment metadata
- `*-logs-*.json` and `*-metrics-*.json` - Structured logs and metrics
- `*-transaction-*.json` - Transactions
- `*-replay-*.json` - Replay details and recordings
- `*-feedback-*.json` - Feedback

## CI Integration

See the following workflow files for CI usage examples (each also runs the unit tests in the packaged sample build):
- `.github/workflows/test-windows.yml` - Windows desktop testing
- `.github/workflows/test-linux.yml` - Linux desktop testing
- `.github/workflows/test-macos.yml` - macOS desktop testing
- `.github/workflows/test-android.yml` - Android testing via SauceLabs Real Device Cloud
- `.github/workflows/test-ios.yml` - iOS testing via SauceLabs Real Device Cloud
