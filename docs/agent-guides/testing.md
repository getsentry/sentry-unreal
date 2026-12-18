# Testing

## Unit Tests

Specs live in `plugin-dev/Source/Sentry/Private/Tests/` and run through Unreal automation under the `Sentry` test group. The sample project must be built first (a compile-only editor build is enough).

Run them with the headless editor. Pick the binary by host OS and engine version (`EngineAssociation` in `sample/SentryPlayground.uproject`):

| Host OS | UE5 binary                                   | UE 4.27 binary                            |
|---------|----------------------------------------------|-------------------------------------------|
| Windows | `Engine/Binaries/Win64/UnrealEditor-Cmd.exe` | `Engine/Binaries/Win64/UE4Editor-Cmd.exe` |
| macOS   | `Engine/Binaries/Mac/UnrealEditor-Cmd`       | `Engine/Binaries/Mac/UE4Editor-Cmd`       |
| Linux   | `Engine/Binaries/Linux/UnrealEditor-Cmd`     | `Engine/Binaries/Linux/UE4Editor-Cmd`     |

```bash
REPO=$(git rev-parse --show-toplevel)
"$UNREAL_ENGINE_ROOT/<binary>" \
    "$REPO/sample/SentryPlayground.uproject" \
    -ReportExportPath="$REPO/sample/Saved/Automation" \
    -ExecCmds="Automation RunTests Sentry;quit" \
    -TestExit="Automation Test Queue Empty" \
    -Unattended -NoPause -NoSplash -NullRHI
```

- The run can take several minutes.
- The exit code is not a reliable pass/fail signal. Read `sample/Saved/Automation/index.json` (`succeeded` / `failed` counts and per-test entries).
- If the report is missing or the run crashed, check `sample/Saved/Logs/`.
- Desktop CI runs the unit tests against the packaged build (`SentryPlayground -ExecCmds="Automation RunTests Sentry;Quit"`), not the editor; see `.github/workflows/test-<platform>.yml`. A failure that only shows up in CI may depend on that difference.

## Integration Tests

Integration tests have two parts: a test action in the sample game, and a Pester harness that launches the game and verifies the result in Sentry.

### Game side (`sample/`)

A packaged `SentryPlayground` build in `Development` configuration (`Shipping` builds lack the log output the harness parses) runs one test action selected by a command-line switch, then exits:

```bash
SentryPlayground.exe -nullrhi -unattended -log -crash-capture
```

- Dispatch: `CheckForPendingIntegrationTest` in `sample/Source/SentryPlayground/SentryPlaygroundGameInstance.cpp` maps switches to test factories.
- Implementations: `sample/Source/SentryPlayground/IntegrationTests/`, one class per test implementation (several crash switches share `FSentryCrashTest`), each extending `FSentryBaseIntegrationTest`.
- Result contract: non-crash tests call `CompleteWithResult()`, which prints one line to stdout, `TEST_RESULT: {"test":"<name>","success":<true|false>,"message":"<text>"}`. Crash tests generate a GUID, set it as the `test.crash_id` tag, print `EVENT_CAPTURED: <guid>` and then crash on purpose. The GUID is not the Sentry event ID; the harness finds the crash event by searching for that tag. On Android, iOS and macOS with the Cocoa backend, crash events are uploaded on the next launch, so the harness relaunches the app with `-init-only` to flush them. Other desktop backends upload out of process and need no relaunch.
- Plugin settings can be overridden per run: `-ini:Engine:[/Script/Sentry.SentrySettings]:<SettingName>=<Value>`.
- Without a test switch, the game starts the normal demo UI.

### Harness side (`integration-test/`)

Requires PowerShell 7+, CMake 3.20+ and Pester 5+.

1. Configure once: `cmake -B build -S .` in `integration-test/`. This downloads `app-runner` and generates `TestConfig.local.ps1`.
2. Set environment variables:
    - `SENTRY_UNREAL_TEST_DSN` - test project DSN
    - `SENTRY_AUTH_TOKEN` - Sentry API token, used to fetch captured events
    - `SENTRY_UNREAL_TEST_APP_PATH` - packaged build (`.exe`, Linux `.sh`, macOS executable inside the `.app`, `.apk` or `.ipa`)
    - Android and iOS via SauceLabs also need `SAUCE_USERNAME`, `SAUCE_ACCESS_KEY`, `SAUCE_REGION`, `SAUCE_DEVICE_NAME` and `SAUCE_SESSION_NAME`; SauceLabs runs are skipped unless all five are set. Android uses `adb` if a device is connected.
3. Run from `integration-test/`: `Invoke-Pester Integration.<Desktop|Android|iOS>.Tests.ps1`.

Outputs (app stdout/stderr logs, logcat, result JSON, and events fetched from Sentry) go to `integration-test/output/`. CI runs these tests in `.github/workflows/test-<platform>.yml`.

### Adding a new integration test

1. Create `Sentry<Name>Test.{h,cpp}` under `IntegrationTests/` as a subclass of `FSentryBaseIntegrationTest` and implement `Run()`
2. Add an entry to the dispatch table in `USentryPlaygroundGameInstance::CheckForPendingIntegrationTest` mapping the command-line switch to a factory lambda
3. Add the verifying Pester test cases to the relevant `integration-test/Integration.<Platform>.Tests.ps1`
4. Document the switch in `sample/README.md` under the Integration Tests section, and the coverage in `integration-test/README.md` under Test Coverage
