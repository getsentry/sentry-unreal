# Integration test setup and diagnostics

## Local archives

Check `sample/dist/` for a build matching the requested platform, architecture and backend. For UE 4.27 desktop builds also check `<Platform>NoEditor/`.

| Target | Typical path relative to the archive |
| --- | --- |
| Windows | `Windows/SentryPlayground.exe` |
| Linux | `Linux/SentryPlayground.sh` |
| macOS | `Mac/SentryPlayground.app/Contents/MacOS/SentryPlayground` |
| Android | `Android/SentryPlayground-arm64.apk` for ARM64 devices or `Android/SentryPlayground-x64.apk` for x64 emulators |
| iOS | `IOS/SentryPlayground.ipa` after signing and packaging |

## Platform prerequisites

- **Linux UE 4.27** — Set `SENTRY_UNREAL_TEST_ENGINE_VERSION` to `4.27` so the suite skips a case that can hang.
- **Android** — Check `adb devices` and the [SauceLabs settings](../../../integration-test/README.md#option-b-cloud-testing-via-saucelabs). The suite can run both providers. With neither available, a local run can skip all tests.
- **iOS** — Use a signed IPA and [SauceLabs device](../../../integration-test/README.md#ios-specific-requirements). Verify the device's datacenter suffix against its region.

## Diagnostics

Check [the harness output](../../../integration-test/README.md#output) for launch logs and saved event responses. Compare the [expected game markers](../../../docs/agent-guides/testing.md#how-the-game-and-harness-communicate) with the device logs before investigating event lookup.

For provider or API failures, inspect the app-runner revision pinned in [CMakeLists.txt](../../../integration-test/CMakeLists.txt). The generated configuration determines which copy Pester loads.

To reproduce a CI run, match the [workflow and platform](../../../integration-test/README.md#ci-integration) and [engine matrix](../../../.github/workflows/ci.yml). Mobile suites run packaged automation inside Pester. Windows skips integration tests on UE 4.27.
