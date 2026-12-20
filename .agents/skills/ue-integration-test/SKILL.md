---
name: ue-integration-test
description: Runs Pester integration tests against packaged SentryPlayground builds on desktop, Android or iOS. Use to verify captured events or investigate a failing integration scenario.
---

# Run integration tests

Select `Desktop`, `Android` or `iOS`. Use a packaged `Development` build because the harness needs game logs.

## Prepare the run

1. Honor a requested artifact first. Otherwise check [local archives](reference.md#local-archives), then the existing `SENTRY_UNREAL_TEST_APP_PATH`. If neither is usable, [package the sample](../ue-build/SKILL.md), use a [CI artifact](../../../integration-test/README.md#2-get-sentryplayground-application) or ask for the path.
2. Set `SENTRY_UNREAL_TEST_APP_PATH` to the absolute path of the selected artifact. For mobile or Linux UE 4.27, check [platform prerequisites](reference.md#platform-prerequisites).
3. Verify `SENTRY_UNREAL_TEST_DSN` and `SENTRY_AUTH_TOKEN` are set without printing values. Report missing names and ask for configuration before running.
4. In `integration-test/`, check that `TestConfig.local.ps1` exists and its `$global:AppRunnerPath` contains `import-modules.ps1`. If either is missing, run `cmake -B build -S .` there with CMake 3.20+.

## Run the suite

From `integration-test/`, set `$suite` to the selected platform and run Pester 5+ in PowerShell 7.

```powershell
$suite = 'Desktop'
Invoke-Pester "./Integration.$suite.Tests.ps1" -PassThru
```

For a focused run, append `-FullNameFilter '*crash*'` with the appropriate test name. Mobile `BeforeAll` hooks can still launch other scenarios.

Verify that the requested targets and tests ran. Report passed, failed and skipped counts. [Investigate failures](reference.md#diagnostics) and flag any expected tests that did not run.
