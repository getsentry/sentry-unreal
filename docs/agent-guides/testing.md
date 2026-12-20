# Writing tests

## Unit tests

Use Unreal automation specs for behavior that can be checked in-process. Extend the spec for the class under test when one exists.

- **Runtime plugin** — Add `*.spec.cpp` under [Sentry/Private/Tests/](../../plugin-dev/Source/Sentry/Private/Tests/). Follow [SentryVariant.spec.cpp](../../plugin-dev/Source/Sentry/Private/Tests/SentryVariant.spec.cpp) and use `SentryApplicationContextMask` from [SentryTests.h](../../plugin-dev/Source/Sentry/Private/Tests/SentryTests.h).
- **Editor functionality** — Add specs under [SentryEditor/Private/Tests/](../../plugin-dev/Source/SentryEditor/Private/Tests/). Follow [SentryEditorLibrary.spec.cpp](../../plugin-dev/Source/SentryEditor/Private/Tests/SentryEditorLibrary.spec.cpp) for the editor context mask. Only the editor loads this module.

Guard specs with `WITH_AUTOMATION_TESTS`. Register a `Sentry.<Name>` group with `BEGIN_DEFINE_SPEC` and `EAutomationTestFlags::ProductFilter` combined with the module's context mask. Group related cases with `Describe` and put each assertion scenario in an `It` block.

## Integration tests

Use a packaged game scenario when the assertion depends on process termination, a device, or data arriving in Sentry. The sample exercises the SDK and the Pester suite checks the outcome.

### How the game and harness communicate

[CheckForPendingIntegrationTest](../../sample/Source/SentryPlayground/SentryPlaygroundGameInstance.cpp) selects a factory by command-line switch. For manual runs, see [switches and settings overrides](../../sample/README.md#integration-tests).

- [CompleteWithResult](../../sample/Source/SentryPlayground/IntegrationTests/SentryBaseIntegrationTest.cpp) logs `TEST_RESULT` JSON with `test`, `success` and `message`, flushes the log and exits with code 0 even on a failed result.
- [Crash tests](../../sample/Source/SentryPlayground/IntegrationTests/SentryCrashTest.cpp) print `EVENT_CAPTURED: <guid>` and set the `test.crash_id` tag before crashing. Look up the tag value in Sentry. The GUID is a correlation key, distinct from the event ID.
- For ordinary crashes, Android, iOS and macOS with Cocoa relaunch with `-init-only` to upload the crash. [Desktop replay tests](../../integration-test/Integration.Desktop.Tests.ps1) also relaunch on Crashpad and keep `AttachSessionReplay` enabled on relaunch. Check the specific scenario before changing launch arguments.

### Adding an integration test

1. Implement `Run()` on an `FSentryBaseIntegrationTest` subclass in [IntegrationTests/](../../sample/Source/SentryPlayground/IntegrationTests/), or reuse an existing implementation for a new variant.
2. Register the switch and factory in `CheckForPendingIntegrationTest`. Match the completion or crash behavior above.
3. Update each applicable Pester suite, including setup launches, event lookup and assertions. Check shared [hooks](../../sample/Source/SentryPlayground/Hooks/) for changes to the captured data.
4. Document the [switch](../../sample/README.md#integration-tests) and [test coverage](../../integration-test/README.md#test-coverage).
