# Integration tests for Sentry Unreal SDK on Android
# Supports both ADB (local devices/emulators) and SauceLabs (cloud devices)
#
# Usage:
#   Invoke-Pester Integration.Android.Tests.ps1
#
# Requires:
# - Pre-built APK
# - Environment variables: SENTRY_UNREAL_TEST_DSN, SENTRY_AUTH_TOKEN, SENTRY_UNREAL_TEST_APP_PATH
#
# For ADB:
#   - Android emulator or device connected via ADB
#
# For SauceLabs:
#   - SAUCE_USERNAME, SAUCE_ACCESS_KEY, SAUCE_REGION, SAUCE_DEVICE_NAME, SAUCE_SESSION_NAME

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

BeforeDiscovery {
    # Define test targets
    function Get-TestTarget {
        param(
            [string]$Platform,
            [string]$ProviderName
        )

        return @{
            Platform     = $Platform
            ProviderName = $ProviderName
        }
    }

    $TestTargets = @()

    # Detect if running in CI environment
    # In CI, running tests using SauceLabs is mandatory while adb tests are skipped due to emulator limitations
    $isCI = $env:CI -eq 'true'

    # Check adb test configuration
    if (Get-Command 'adb' -ErrorAction SilentlyContinue) {
        # Check if any devices are connected
        $adbDevices = adb devices
        if ($adbDevices -match '\tdevice$') {
            $TestTargets += Get-TestTarget -Platform 'Adb' -ProviderName 'Adb'
        }
        else {
            Write-Host "No devices connected via adb. Adb tests will be skipped."
        }
    }
    else {
        Write-Host "adb not found in PATH. Adb tests will be skipped."
    }

    # Check SauceLabs test configuration
    if ($env:SAUCE_USERNAME -and $env:SAUCE_ACCESS_KEY -and $env:SAUCE_REGION -and $env:SAUCE_DEVICE_NAME -and $env:SAUCE_SESSION_NAME) {
        $TestTargets += Get-TestTarget -Platform 'SauceLabs' -ProviderName 'AndroidSauceLabs'
    }
    else {
        $message = "SauceLabs credentials not found"
        if ($isCI) {
            throw "$message. These are required in CI."
        }
        else {
            Write-Host "$message. SauceLabs tests will be skipped."
        }
    }

    # Inform user if no test targets are available
    if ($TestTargets.Count -eq 0) {
        Write-Warning "No Android test targets detected. Integration tests will be skipped."
        Write-Warning "To run Android integration tests, configure at least one test target:"
        Write-Warning "  - Adb: ADB must be in PATH and at least one Android device must be connected (physical or emulator)"
        Write-Warning "  - SauceLabs: Environment variables SAUCE_USERNAME, SAUCE_ACCESS_KEY, SAUCE_REGION, SAUCE_DEVICE_NAME, SAUCE_SESSION_NAME must be set"
    }
}

BeforeAll {
    # Check if configuration file exists
    $configFile = "$PSScriptRoot/TestConfig.local.ps1"
    if (-not (Test-Path $configFile)) {
        throw "Configuration file '$configFile' not found. Run 'cmake -B build -S .' first"
    }

    # Load configuration (provides $global:AppRunnerPath)
    . $configFile

    # Import app-runner modules (SentryApiClient, test utilities)
    . "$global:AppRunnerPath/import-modules.ps1"

    . "$PSScriptRoot/AutomationTestUtils.ps1"

    # Validate environment variables (test-specific only, not provider-specific)
    $script:DSN = $env:SENTRY_UNREAL_TEST_DSN
    $script:AuthToken = $env:SENTRY_AUTH_TOKEN
    $script:ApkPath = $env:SENTRY_UNREAL_TEST_APP_PATH

    if (-not $script:DSN) {
        throw "Environment variable SENTRY_UNREAL_TEST_DSN must be set"
    }

    if (-not $script:AuthToken) {
        throw "Environment variable SENTRY_AUTH_TOKEN must be set"
    }

    if (-not $script:ApkPath) {
        throw "Environment variable SENTRY_UNREAL_TEST_APP_PATH must be set"
    }

    # Validate app path
    if (-not (Test-Path $script:ApkPath)) {
        throw "Application not found at: $script:ApkPath"
    }

    # Connect to Sentry API
    Write-Host "Connecting to Sentry API..." -ForegroundColor Yellow
    Connect-SentryApi -DSN $script:DSN -ApiToken $script:AuthToken

    # Create output directory
    $script:OutputDir = "$PSScriptRoot/output"
    if (-not (Test-Path $script:OutputDir)) {
        New-Item -ItemType Directory -Path $script:OutputDir | Out-Null
    }

    $script:PackageName = "io.sentry.unreal.sample"
    $script:ActivityName = "$script:PackageName/com.epicgames.unreal.GameActivity"

    # Project setting overrides shared by every scenario, appended to each scenario's intent extras
    $script:BaseAppArgs = "\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:EnableAutoLogAttachment=True"
}

Describe 'Sentry Unreal Android Integration Tests (<Platform>)' -ForEach $TestTargets {

    BeforeAll {
        try {
            # Connect to Android device (provider validates its own env vars)
            Write-Host "Connecting to Android via $Platform..." -ForegroundColor Yellow
            Connect-Device -Platform $ProviderName

            # Install APK
            Write-Host "Installing APK via $Platform..." -ForegroundColor Yellow
            Install-DeviceApp -Path $script:ApkPath

            # ==========================================
            # RUN 0: Unit tests - runs automation tests inside the app
            # ==========================================
            # The cmdline extra is re-parsed by the device shell, so quotes and separators are escaped.
            # Adb provider additionally evaluates arguments with Invoke-Expression, so it needs extra quoting.

            Write-Host "Running unit tests on $Platform..." -ForegroundColor Yellow
            $unitTestCmdline = '-ExecCmds=\"Automation\ RunTests\ Sentry\;Quit\"\ -unattended'
            if ($ProviderName -eq 'Adb') {
                $unitTestCmdline = "'$unitTestCmdline'"
            }
            $unitTestIntentArgs = "-e cmdline $unitTestCmdline"
            $global:AndroidUnitTestResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $unitTestIntentArgs

            # ==========================================
            # RUN 1: Crash test - creates minidump
            # ==========================================
            # The crash is captured but NOT uploaded yet (Android behavior).

            Write-Host "Running crash-capture test (will crash) on $Platform..." -ForegroundColor Yellow
            $crashIntentArgs = "-e cmdline -crash-capture$script:BaseAppArgs"
            $global:AndroidCrashResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $crashIntentArgs

            Write-Host "Crash test exit code: $($global:AndroidCrashResult.ExitCode)" -ForegroundColor Cyan

            # ==========================================
            # RUN 2: Init-only - flushes crash event from Run 1
            # ==========================================
            # The crash is captured but NOT uploaded immediately on Android,
            # so we need to run the app again to send it to Sentry.
            # -init-only allows starting the app to flush captured events and quit right after.

            Write-Host "Running init-only to flush crash event on $Platform..." -ForegroundColor Yellow
            $initOnlyIntentArgs = "-e cmdline -init-only$script:BaseAppArgs"
            $global:AndroidInitOnlyResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $initOnlyIntentArgs

            Write-Host "Init-only exit code: $($global:AndroidInitOnlyResult.ExitCode)" -ForegroundColor Cyan

            # ==========================================
            # RUN 3: Assert test - crashes on failed check
            # ==========================================

            Write-Host "Running crash-assert test (will crash) on $Platform..." -ForegroundColor Yellow
            $assertIntentArgs = "-e cmdline -crash-assert$script:BaseAppArgs"
            $global:AndroidAssertResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $assertIntentArgs

            Write-Host "Assert test exit code: $($global:AndroidAssertResult.ExitCode)" -ForegroundColor Cyan

            # ==========================================
            # RUN 4: Init-only - flushes assert crash event from Run 3
            # ==========================================

            Write-Host "Running init-only to flush assert crash event on $Platform..." -ForegroundColor Yellow
            $global:AndroidAssertInitOnlyResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $initOnlyIntentArgs

            Write-Host "Init-only exit code: $($global:AndroidAssertInitOnlyResult.ExitCode)" -ForegroundColor Cyan

            # ==========================================
            # RUN 5: Ensure test - captures failed ensure
            # ==========================================

            Write-Host "Running ensure-capture test on $Platform..." -ForegroundColor Yellow
            $ensureIntentArgs = "-e cmdline -ensure-capture$script:BaseAppArgs"
            $global:AndroidEnsureResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $ensureIntentArgs

            Write-Host "Ensure test exit code: $($global:AndroidEnsureResult.ExitCode)" -ForegroundColor Cyan

            # ==========================================
            # RUN 6: Message test - captures message
            # ==========================================

            Write-Host "Running message-capture test on $Platform..." -ForegroundColor Yellow
            $messageIntentArgs = "-e cmdline -message-capture\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:BeforeSendHandler=/Script/SentryPlayground.CppBeforeSendHandler\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:BeforeBreadcrumbHandler=/Script/SentryPlayground.CppBeforeBreadcrumbHandler$script:BaseAppArgs"
            $global:AndroidMessageResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $messageIntentArgs

            Write-Host "Message test exit code: $($global:AndroidMessageResult.ExitCode)" -ForegroundColor Cyan

            # ==========================================
            # RUN 7: Feedback test - captures user feedback
            # ==========================================

            Write-Host "Running feedback-capture test on $Platform..." -ForegroundColor Yellow
            $feedbackIntentArgs = "-e cmdline -feedback-capture\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:BeforeSendFeedbackHandler=/Script/SentryPlayground.CppBeforeSendFeedbackHandler$script:BaseAppArgs"
            $global:AndroidFeedbackResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $feedbackIntentArgs

            Write-Host "Feedback test exit code: $($global:AndroidFeedbackResult.ExitCode)" -ForegroundColor Cyan

            # ==========================================
            # RUN 8: Log test - captures structured log
            # ==========================================

            Write-Host "Running log-capture test on $Platform..." -ForegroundColor Yellow
            $logIntentArgs = "-e cmdline -log-capture\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:BeforeLogHandler=/Script/SentryPlayground.CppBeforeLogHandler$script:BaseAppArgs"
            $global:AndroidLogResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $logIntentArgs

            Write-Host "Log test exit code: $($global:AndroidLogResult.ExitCode)" -ForegroundColor Cyan

            # ==========================================
            # RUN 9: Metric test - captures custom metric
            # ==========================================

            Write-Host "Running metric-capture test on $Platform..." -ForegroundColor Yellow
            $metricIntentArgs = "-e cmdline -metric-capture\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:BeforeMetricHandler=/Script/SentryPlayground.CppBeforeMetricHandler$script:BaseAppArgs"
            $global:AndroidMetricResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $metricIntentArgs

            Write-Host "Metric test exit code: $($global:AndroidMetricResult.ExitCode)" -ForegroundColor Cyan

            # ==========================================
            # RUN 10: Tracing test - captures transaction
            # ==========================================

            Write-Host "Running tracing-capture test on $Platform..." -ForegroundColor Yellow
            $tracingIntentArgs = "-e cmdline -tracing-capture\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:EnableTracing=True\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:SamplingType=TracesSampler\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:TracesSampler=/Script/SentryPlayground.CppTraceSampler\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:BeforeSendHandler=/Script/SentryPlayground.CppBeforeSendHandler$script:BaseAppArgs"
            $global:AndroidTracingResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $tracingIntentArgs

            Write-Host "Tracing test exit code: $($global:AndroidTracingResult.ExitCode)" -ForegroundColor Cyan

            # ==========================================
            # RUN 11: Tracing timestamps test - captures transaction with explicit timestamps
            # ==========================================

            Write-Host "Running tracing-timestamp test on $Platform..." -ForegroundColor Yellow
            $tracingTimestampsIntentArgs = "-e cmdline -tracing-timestamp\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:EnableTracing=True\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:SamplingType=TracesSampler\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:TracesSampler=/Script/SentryPlayground.CppTraceSampler$script:BaseAppArgs"
            $global:AndroidTracingTimestampsResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $tracingTimestampsIntentArgs

            Write-Host "Tracing timestamps test exit code: $($global:AndroidTracingTimestampsResult.ExitCode)" -ForegroundColor Cyan

            # ==========================================
            # RUN 12: Hang test - captures app-hang event
            # ==========================================

            Write-Host "Running hang-capture test on $Platform..." -ForegroundColor Yellow
            $hangIntentArgs = "-e cmdline -hang-capture\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:EnableHangTracking=True\ -ini:Engine:\[/Script/Sentry.SentrySettings\]:UseNativeHangTracking=True$script:BaseAppArgs"
            $global:AndroidHangResult = Invoke-DeviceApp -ExecutablePath $script:ActivityName -Arguments $hangIntentArgs

            Write-Host "Hang test exit code: $($global:AndroidHangResult.ExitCode)" -ForegroundColor Cyan
        }
        finally {
            Write-Host "Disconnecting from $Platform..." -ForegroundColor Yellow
            Disconnect-Device
        }
    }

    AfterAll {
        Write-Host "Integration tests complete on $Platform" -ForegroundColor Green
    }

    Context "Unit Tests" {
        BeforeAll {
            $script:UnitTestResults = Get-AutomationTestResults -AppOutput $global:AndroidUnitTestResult.Output
        }

        It "Should discover unit tests" {
            $script:UnitTestResults.FoundCount | Should -BeGreaterThan 0
        }

        It "Should run all unit tests to completion" {
            $script:UnitTestResults.ExitCode | Should -Not -BeNullOrEmpty -Because "the app should finish the test run without crashing"
            $script:UnitTestResults.Tests.Count | Should -Be $script:UnitTestResults.FoundCount
        }

        It "Should pass all unit tests" {
            @($script:UnitTestResults.FailedTests | ForEach-Object Path) | Should -BeNullOrEmpty
            $script:UnitTestResults.ExitCode | Should -Be 0
        }
    }

    Context "Crash Capture Tests" {
        BeforeAll {
            # Crash event is sent during the INIT-ONLY run (Run 2)
            # But the crash_id comes from the CRASH run (Run 1)
            $script:CrashResult = $global:AndroidCrashResult
            $script:CrashEvent = $null
            $script:CrashAttachments = @()
    
            # Parse crash event ID from crash run output
            $eventIds = Get-EventIds -AppOutput $script:CrashResult.Output -ExpectedCount 1
    
            if ($eventIds -and $eventIds.Count -gt 0) {
                Write-Host "Crash ID captured: $($eventIds[0])" -ForegroundColor Cyan
                $crashId = $eventIds[0]
    
                # Fetch crash event using the tag (event was sent during init-only run)
                try {
                    $script:CrashEvent = Get-SentryTestEvent -TagName 'test.crash_id' -TagValue "$crashId"
                    Write-Host "Crash event fetched from Sentry successfully" -ForegroundColor Green
                }
                catch {
                    Write-Host "Failed to fetch crash event from Sentry: $_" -ForegroundColor Red
                }

                if ($script:CrashEvent) {
                    try {
                        $script:CrashAttachments = Get-SentryTestEventAttachments -EventId $script:CrashEvent.id
                    }
                    catch {
                        Write-Host "Failed to fetch crash event attachments from Sentry: $_" -ForegroundColor Red
                    }
                }
            }
            else {
                Write-Host "Warning: No crash event ID found in output" -ForegroundColor Yellow
            }
        }
    
        It "Should output event ID before crash" {
            $eventIds = Get-EventIds -AppOutput $script:CrashResult.Output -ExpectedCount 1
            $eventIds | Should -Not -BeNullOrEmpty
            $eventIds.Count | Should -Be 1
        }
    
        It "Should capture crash event in Sentry (uploaded during init-only run)" {
            $script:CrashEvent | Should -Not -BeNullOrEmpty
        }
    
        It "Should have correct event type and platform" {
            $script:CrashEvent.type | Should -Be 'error'
            $script:CrashEvent.platform | Should -Be 'native'
        }
    
        It "Should have exception information" {
            $script:CrashEvent.exception | Should -Not -BeNullOrEmpty
            $script:CrashEvent.exception.values | Should -Not -BeNullOrEmpty
        }
    
        It "Should have stack trace" {
            $exception = $script:CrashEvent.exception.values[0]
            $exception.stacktrace | Should -Not -BeNullOrEmpty
            $exception.stacktrace.frames | Should -Not -BeNullOrEmpty
        }
    
        It "Should have user context" {
            $script:CrashEvent.user | Should -Not -BeNullOrEmpty
            $script:CrashEvent.user.username | Should -Be 'TestUser'
            $script:CrashEvent.user.email | Should -Be 'user-mail@test.abc'
            $script:CrashEvent.user.id | Should -Be '12345'
        }
    
        It "Should have test.crash_id tag for correlation" {
            $tags = $script:CrashEvent.tags
            $crashIdTag = $tags | Where-Object { $_.key -eq 'test.crash_id' }
            $crashIdTag | Should -Not -BeNullOrEmpty
            $crashIdTag.value | Should -Not -BeNullOrEmpty
        }
    
        It "Should have integration test tag" {
            $tags = $script:CrashEvent.tags
            ($tags | Where-Object { $_.key -eq 'test.suite' }).value | Should -Be 'integration'
        }

        It "Should have CrashType tag" {
            $tags = $script:CrashEvent.tags
            ($tags | Where-Object { $_.key -eq 'CrashType' }).value | Should -Be 'Crash'
        }
    
        It "Should have breadcrumbs from before crash" {
            $script:CrashEvent.breadcrumbs | Should -Not -BeNullOrEmpty
            $script:CrashEvent.breadcrumbs.values | Should -Not -BeNullOrEmpty
        }

        It "Should have game log attached to the crash event" {
            $script:CrashAttachments | Where-Object { $_.name -like '*.log' } | Should -Not -BeNullOrEmpty
        }
    }

    Context "Assert Capture Tests" {
        BeforeAll {
            $script:AssertResult = $global:AndroidAssertResult
            $script:AssertEvent = $null

            $eventIds = Get-EventIds -AppOutput $script:AssertResult.Output -ExpectedCount 1

            if ($eventIds -and $eventIds.Count -gt 0) {
                Write-Host "Assert crash ID captured: $($eventIds[0])" -ForegroundColor Cyan

                # Assert crash event is sent during the init-only run (Run 4)
                try {
                    $script:AssertEvent = Get-SentryTestEvent -TagName 'test.crash_id' -TagValue "$($eventIds[0])"
                    Write-Host "Assert crash event fetched from Sentry successfully" -ForegroundColor Green
                }
                catch {
                    Write-Host "Failed to fetch assert crash event from Sentry: $_" -ForegroundColor Red
                }
            }
            else {
                Write-Host "Warning: No assert crash event ID found in output" -ForegroundColor Yellow
            }
        }

        It "Should output event ID before crash" {
            $eventIds = Get-EventIds -AppOutput $script:AssertResult.Output -ExpectedCount 1
            $eventIds | Should -Not -BeNullOrEmpty
            $eventIds.Count | Should -Be 1
        }

        It "Should capture assert crash event in Sentry (uploaded during init-only run)" {
            $script:AssertEvent | Should -Not -BeNullOrEmpty
        }

        It "Should have exception information" {
            $script:AssertEvent.exception | Should -Not -BeNullOrEmpty
            $script:AssertEvent.exception.values | Should -Not -BeNullOrEmpty
        }

        It "Should have stack trace" {
            $exception = $script:AssertEvent.exception.values[0]
            $exception.stacktrace | Should -Not -BeNullOrEmpty
            $exception.stacktrace.frames | Should -Not -BeNullOrEmpty
        }

        It "Should have CrashType tag" {
            $tags = $script:AssertEvent.tags
            ($tags | Where-Object { $_.key -eq 'CrashType' }).value | Should -Be 'Assert'
        }

        It "Should have assertion message" {
            $script:AssertEvent.message.formatted | Should -Match 'Assertion failed: assertPtr != nullptr'
            $script:AssertEvent.message.formatted | Should -Match 'Integration test assert message with value 42'
            # The message comes from the native scope context rather than the tombstone
            $script:AssertEvent.message.formatted | Should -Not -Match 'Fatal signal'
            $script:AssertEvent.contexts.unreal_assert | Should -BeNullOrEmpty
        }
    }

    Context "Ensure Capture Tests" {
        BeforeAll {
            $script:EnsureResult = $global:AndroidEnsureResult
            $script:EnsureEvent = $null

            $eventIds = Get-EventIds -AppOutput $script:EnsureResult.Output -ExpectedCount 1

            if ($eventIds -and $eventIds.Count -gt 0) {
                Write-Host "Ensure event ID captured: $($eventIds[0])" -ForegroundColor Cyan

                try {
                    $script:EnsureEvent = Get-SentryTestEvent -TagName 'test.ensure_id' -TagValue "$($eventIds[0])"
                    Write-Host "Ensure event fetched from Sentry successfully" -ForegroundColor Green
                }
                catch {
                    Write-Host "Failed to fetch ensure event from Sentry: $_" -ForegroundColor Red
                }
            }
            else {
                Write-Host "Warning: No ensure event ID found in output" -ForegroundColor Yellow
            }
        }

        It "Should output event ID" {
            $eventIds = Get-EventIds -AppOutput $script:EnsureResult.Output -ExpectedCount 1
            $eventIds | Should -Not -BeNullOrEmpty
            $eventIds.Count | Should -Be 1
        }

        It "Should output TEST_RESULT with success" {
            $testResultLine = $script:EnsureResult.Output | Where-Object { $_ -match 'TEST_RESULT:' }
            $testResultLine | Should -Not -BeNullOrEmpty
            $testResultLine | Should -Match '"success"\s*:\s*true'
        }

        It "Should capture ensure event in Sentry" {
            $script:EnsureEvent | Should -Not -BeNullOrEmpty
        }

        It "Should have Ensure failed exception type" {
            $exception = $script:EnsureEvent.exception.values[0]
            $exception.type | Should -Be 'Ensure failed'
        }

        It "Should have CrashType tag" {
            $tags = $script:EnsureEvent.tags
            ($tags | Where-Object { $_.key -eq 'CrashType' }).value | Should -Be 'Ensure'
        }
    }

    Context "Message Capture Tests" {
        BeforeAll {
            $script:MessageResult = $global:AndroidMessageResult
            $script:MessageEvent = $null
            $script:MessageAttachments = @()

            # Parse event ID from output
            $eventIds = Get-EventIds -AppOutput $MessageResult.Output -ExpectedCount 1

            if ($eventIds -and $eventIds.Count -gt 0) {
                Write-Host "Message event ID captured: $($eventIds[0])" -ForegroundColor Cyan

                # Fetch event from Sentry (with polling)
                try {
                    $script:MessageEvent = Get-SentryTestEvent -EventId $eventIds[0]
                    Write-Host "Message event fetched from Sentry successfully" -ForegroundColor Green
                }
                catch {
                    Write-Host "Failed to fetch message event from Sentry: $_" -ForegroundColor Red
                }

                if ($script:MessageEvent) {
                    try {
                        $script:MessageAttachments = Get-SentryTestEventAttachments -EventId $script:MessageEvent.id
                    }
                    catch {
                        Write-Host "Failed to fetch message event attachments from Sentry: $_" -ForegroundColor Red
                    }
                }
            }
            else {
                Write-Host "Warning: No message event ID found in output" -ForegroundColor Yellow
            }
        }

        It "Should output event ID" {
            $eventIds = Get-EventIds -AppOutput $MessageResult.Output -ExpectedCount 1
            $eventIds | Should -Not -BeNullOrEmpty
            $eventIds.Count | Should -Be 1
        }

        It "Should output TEST_RESULT with success" {
            $testResultLine = $MessageResult.Output | Where-Object { $_ -match 'TEST_RESULT:' }
            $testResultLine | Should -Not -BeNullOrEmpty
            $testResultLine | Should -Match '"success"\s*:\s*true'
        }

        It "Should capture message event in Sentry" {
            $script:MessageEvent | Should -Not -BeNullOrEmpty
        }

        It "Should have correct platform" {
            # Android events are captured from Java layer, so platform is 'java' not 'native'
            $script:MessageEvent.platform | Should -Be 'java'
        }

        It "Should have message content" {
            $script:MessageEvent.message | Should -Not -BeNullOrEmpty
            $script:MessageEvent.message.formatted | Should -Match 'Integration test message'
        }

        It "Should have overridden release" {
            $script:MessageEvent.release.version | Should -Be 'test-release@1.0.0'
        }

        It "Should have overridden environment" {
            ($script:MessageEvent.tags | Where-Object { $_.key -eq 'environment' }).value | Should -Be 'test-environment'
        }

        It "Should have user context" {
            $script:MessageEvent.user | Should -Not -BeNullOrEmpty
            $script:MessageEvent.user.username | Should -Be 'TestUser'
        }

        It "Should have integration test tag" {
            $tags = $script:MessageEvent.tags
            ($tags | Where-Object { $_.key -eq 'test.suite' }).value | Should -Be 'integration'
        }

        It "Should have global breadcrumbs" {
            $breadcrumbs = $script:MessageEvent.breadcrumbs.values
            $breadcrumbs | Should -Not -BeNullOrEmpty
            $breadcrumbs | Where-Object { $_.message -eq 'Integration test started' -and $_.category -eq 'Test' } | Should -Not -BeNullOrEmpty
            $breadcrumbs | Where-Object { $_.message -eq 'Context configuration finished' -and $_.category -eq 'Test' } | Should -Not -BeNullOrEmpty
        }

        # BeforeSendHandler assertions
        It "Should have tag added by BeforeSendHandler" {
            $tags = $script:MessageEvent.tags
            ($tags | Where-Object { $_.key -eq 'before_send.handled' }).value | Should -Be 'true'
        }

        It "Should not have tag removed by BeforeSendHandler" {
            $tags = $script:MessageEvent.tags
            $tags | Where-Object { $_.key -eq 'tag_to_be_removed' } | Should -BeNullOrEmpty
        }

        It "Should have extra added by BeforeSendHandler" {
            $script:MessageEvent.context.handler_added | Should -Be 'added_value'
        }

        It "Should not have extra removed by BeforeSendHandler" {
            $script:MessageEvent.context.extra_to_be_removed | Should -BeNullOrEmpty
        }

        It "Should not have context removed by BeforeSendHandler" {
            $script:MessageEvent.contexts.context_removed_by_handler | Should -BeNullOrEmpty
        }

        It "Should have local scope attachment" {
            $script:MessageAttachments | Where-Object { $_.name -eq 'attachment_to_be_kept.txt' } | Should -Not -BeNullOrEmpty
        }

        It "Should not have attachment removed by BeforeSendHandler" {
            $script:MessageAttachments | Where-Object { $_.name -eq 'attachment_to_be_removed.txt' } | Should -BeNullOrEmpty
        }

        # Device context assertions
        It "Should have device_type in device context" {
            $script:MessageEvent.contexts.device | Should -Not -BeNullOrEmpty
            $script:MessageEvent.contexts.device.device_type | Should -Be 'Handheld'
        }

        # Global scope context assertions
        It "Should have custom context from global scope" {
            $script:MessageEvent.contexts.test_context | Should -Not -BeNullOrEmpty
            $script:MessageEvent.contexts.test_context.context_key | Should -Be 'context_value'
        }

        # Local scope enrichment assertions
        It "Should have local scope tag" {
            $tags = $script:MessageEvent.tags
            ($tags | Where-Object { $_.key -eq 'scope.locality' }).value | Should -Be 'local'
        }

        It "Should have local scope extra" {
            $script:MessageEvent.context.local_extra | Should -Be 'local_extra_value'
        }

        It "Should have local scope context" {
            $script:MessageEvent.contexts.local_context | Should -Not -BeNullOrEmpty
            $script:MessageEvent.contexts.local_context.local_key | Should -Be 'local_value'
        }

        It "Should have local scope breadcrumb" {
            $breadcrumbs = $script:MessageEvent.breadcrumbs.values
            $breadcrumbs | Where-Object { $_.message -eq 'Local scope breadcrumb' -and $_.category -eq 'test' } | Should -Not -BeNullOrEmpty
        }

        # BeforeBreadcrumbHandler assertions
        It "Should not have breadcrumb discarded by BeforeBreadcrumbHandler" {
            $breadcrumbs = $script:MessageEvent.breadcrumbs.values
            $breadcrumbs | Where-Object { $_.message -eq 'Breadcrumb to be discarded' } | Should -BeNullOrEmpty
        }

        It "Should have breadcrumb modified by BeforeBreadcrumbHandler" {
            $breadcrumbs = $script:MessageEvent.breadcrumbs.values
            $modified = $breadcrumbs | Where-Object { $_.message -eq 'Breadcrumb to be modified' }
            $modified | Should -Not -BeNullOrEmpty
            $modified.data.handler_key | Should -Be 'handler_value'
        }
    }

    Context "Feedback Capture Tests" {
        BeforeAll {
            $script:FeedbackResult = $global:AndroidFeedbackResult
            $script:Feedback = $null
            $script:FeedbackToken = $null

            # The anchor event ID (feedback is associated with it)
            $script:FeedbackEventIds = Get-EventIds -AppOutput $FeedbackResult.Output -ExpectedCount 1

            # The unique token embedded in the feedback message (format: FEEDBACK_TOKEN: <token>)
            $tokenLine = $FeedbackResult.Output | Where-Object { $_ -match 'FEEDBACK_TOKEN:\s*(\S+)' } | Select-Object -First 1
            if ($tokenLine -match 'FEEDBACK_TOKEN:\s*(\S+)') {
                $script:FeedbackToken = $Matches[1]
                Write-Host "Feedback token captured: $($script:FeedbackToken)" -ForegroundColor Cyan
            }

            if ($script:FeedbackToken) {
                try {
                    $script:Feedback = Get-SentryTestFeedback -MessageContains $script:FeedbackToken
                    Write-Host "Feedback fetched from Sentry successfully" -ForegroundColor Green
                }
                catch {
                    Write-Host "Failed to fetch feedback from Sentry: $_" -ForegroundColor Red
                }
            }
            else {
                Write-Host "Warning: No feedback token found in output" -ForegroundColor Yellow
            }
        }

        It "Should output TEST_RESULT with success" {
            $testResultLine = $FeedbackResult.Output | Where-Object { $_ -match 'TEST_RESULT:' }
            $testResultLine | Should -Not -BeNullOrEmpty
            $testResultLine | Should -Match '"success"\s*:\s*true'
        }

        It "Should output feedback token" {
            $script:FeedbackToken | Should -Not -BeNullOrEmpty
        }

        It "Should capture feedback in Sentry" {
            $script:Feedback | Should -Not -BeNullOrEmpty
        }

        It "Should have feedback message" {
            $script:Feedback.metadata.message | Should -Match $script:FeedbackToken
        }

        It "Should have feedback name" {
            $script:Feedback.metadata.name | Should -Be 'Feedback Test User'
        }

        It "Should have contact email redacted by BeforeSendFeedbackHandler" {
            $script:Feedback.metadata.contact_email | Should -Be 'redacted@sentry.local'
        }

        It "Should be associated with the captured event" {
            $script:FeedbackEventIds | Should -Not -BeNullOrEmpty
            ($script:Feedback.associatedEventId -replace '-', '') | Should -Be ($script:FeedbackEventIds[0] -replace '-', '')
        }
    }

    Context "Structured Logging Tests" {
        BeforeAll {
            $script:LogResult = $global:AndroidLogResult
            $script:CapturedLogs = @()
            $script:TestId = $null

            # Parse test ID from output (format: LOG_TRIGGERED: <test-id>)
            $logTriggeredLines = @($script:LogResult.Output | Where-Object { $_ -match 'LOG_TRIGGERED: ' })
            if ($logTriggeredLines.Count -gt 0) {
                $script:TestId = ($logTriggeredLines[0] -split 'LOG_TRIGGERED: ')[-1].Trim()
                Write-Host "Captured Test ID: $($script:TestId)" -ForegroundColor Cyan

                # Fetch logs from Sentry with automatic polling
                try {
                    $script:CapturedLogs = Get-SentryTestLog -AttributeName 'test_id' -AttributeValue $script:TestId -Fields @('handler_added', 'to_be_removed', 'global_attr', 'global_removed')
                }
                catch {
                    Write-Host "Warning: $_" -ForegroundColor Red
                }
            }
            else {
                Write-Host "Warning: No LOG_TRIGGERED line found in output" -ForegroundColor Yellow
            }
        }

        It "Should output LOG_TRIGGERED with test ID" {
            $script:TestId | Should -Not -BeNullOrEmpty
        }

        It "Should output TEST_RESULT with success" {
            $testResultLine = $script:LogResult.Output | Where-Object { $_ -match 'TEST_RESULT:' }
            $testResultLine | Should -Not -BeNullOrEmpty
            $testResultLine | Should -Match '"success"\s*:\s*true'
        }

        It "Should capture structured log in Sentry" {
            $script:CapturedLogs | Should -Not -BeNullOrEmpty
            $script:CapturedLogs.Count | Should -BeGreaterThan 0
        }

        It "Should have correct log message with format specifiers delivered verbatim" {
            $log = $script:CapturedLogs[0]
            $log.message | Should -Be '[LogSentryTest] Integration test structured log metadata="%s" (%d fields)'
        }

        It "Should have correct severity level" {
            $log = $script:CapturedLogs[0]
            $log.severity | Should -Be 'warn'
        }

        It "Should have test_id attribute matching captured ID" {
            $log = $script:CapturedLogs[0]
            $log.'test_id' | Should -Be $script:TestId
        }

        It "Should have attribute added by BeforeLogHandler" {
            $log = $script:CapturedLogs[0]
            $log.'handler_added' | Should -Be 'added_value'
        }

        It "Should not have attribute removed by BeforeLogHandler" {
            $log = $script:CapturedLogs[0]
            $log.'to_be_removed' | Should -BeNullOrEmpty
        }

        It "Should have global attribute set on subsystem" {
            $log = $script:CapturedLogs[0]
            $log.global_attr | Should -Be 'global_value'
        }

        It "Should not have global attribute that was removed from subsystem" {
            $log = $script:CapturedLogs[0]
            $log.global_removed | Should -BeNullOrEmpty
        }
    }

    Context "Metrics Capture Tests" {
        BeforeAll {
            $script:MetricResult = $global:AndroidMetricResult
            $script:CapturedCounterMetrics = @()
            $script:CapturedDistributionMetrics = @()
            $script:CapturedGaugeMetrics = @()
            $script:TestId = $null

            # Parse test ID from output (format: METRIC_TRIGGERED: <test-id>)
            $metricTriggeredLines = @($script:MetricResult.Output | Where-Object { $_ -match 'METRIC_TRIGGERED: ' })
            if ($metricTriggeredLines.Count -gt 0) {
                $script:TestId = ($metricTriggeredLines[0] -split 'METRIC_TRIGGERED: ')[-1].Trim()
                Write-Host "Captured Test ID: $($script:TestId)" -ForegroundColor Cyan

                # Fetch all three metric types from Sentry with automatic polling
                $metricFields = @('handler_added', 'to_be_removed', 'global_attr', 'global_removed')

                try {
                    $script:CapturedCounterMetrics = Get-SentryTestMetric -MetricName 'test.integration.counter' -AttributeName 'test_id' -AttributeValue $script:TestId -Fields $metricFields
                }
                catch {
                    Write-Host "Warning (counter): $_" -ForegroundColor Red
                }

                try {
                    $script:CapturedDistributionMetrics = Get-SentryTestMetric -MetricName 'test.integration.distribution' -AttributeName 'test_id' -AttributeValue $script:TestId -Fields $metricFields
                }
                catch {
                    Write-Host "Warning (distribution): $_" -ForegroundColor Red
                }

                try {
                    $script:CapturedGaugeMetrics = Get-SentryTestMetric -MetricName 'test.integration.gauge' -AttributeName 'test_id' -AttributeValue $script:TestId -Fields $metricFields
                }
                catch {
                    Write-Host "Warning (gauge): $_" -ForegroundColor Red
                }
            }
            else {
                Write-Host "Warning: No METRIC_TRIGGERED line found in output" -ForegroundColor Yellow
            }
        }

        It "Should output METRIC_TRIGGERED with test ID" {
            $script:TestId | Should -Not -BeNullOrEmpty
        }

        It "Should output TEST_RESULT with success" {
            $testResultLine = $script:MetricResult.Output | Where-Object { $_ -match 'TEST_RESULT:' }
            $testResultLine | Should -Not -BeNullOrEmpty
            $testResultLine | Should -Match '"success"\s*:\s*true'
        }

        # Counter metric assertions
        It "Should capture counter metric in Sentry" {
            $script:CapturedCounterMetrics | Should -Not -BeNullOrEmpty
        }

        It "Should have correct counter metric name and type" {
            $metric = $script:CapturedCounterMetrics[0]
            $metric.'metric.name' | Should -Be 'test.integration.counter'
            $metric.'metric.type' | Should -Be 'counter'
        }

        It "Should have correct counter metric value" {
            $metric = $script:CapturedCounterMetrics[0]
            $metric.value | Should -Be 1.0
        }

        # Distribution metric assertions
        It "Should capture distribution metric in Sentry" {
            $script:CapturedDistributionMetrics | Should -Not -BeNullOrEmpty
        }

        It "Should have correct distribution metric name and type" {
            $metric = $script:CapturedDistributionMetrics[0]
            $metric.'metric.name' | Should -Be 'test.integration.distribution'
            $metric.'metric.type' | Should -Be 'distribution'
        }

        It "Should have correct distribution metric value" {
            $metric = $script:CapturedDistributionMetrics[0]
            $metric.value | Should -Be 42.5
        }

        # Gauge metric assertions
        It "Should capture gauge metric in Sentry" {
            $script:CapturedGaugeMetrics | Should -Not -BeNullOrEmpty
        }

        It "Should have correct gauge metric name and type" {
            $metric = $script:CapturedGaugeMetrics[0]
            $metric.'metric.name' | Should -Be 'test.integration.gauge'
            $metric.'metric.type' | Should -Be 'gauge'
        }

        It "Should have correct gauge metric value" {
            $metric = $script:CapturedGaugeMetrics[0]
            $metric.value | Should -Be 15.0
        }

        # BeforeMetricHandler attribute assertions (verified on counter, applies to all)
        It "Should have attribute added by BeforeMetricHandler" {
            $metric = $script:CapturedCounterMetrics[0]
            $metric.'handler_added' | Should -Be 'added_value'
        }

        It "Should not have attribute removed by BeforeMetricHandler" {
            $metric = $script:CapturedCounterMetrics[0]
            $metric.'to_be_removed' | Should -BeNullOrEmpty
        }

        It "Should have test_id attribute matching captured ID" {
            $metric = $script:CapturedCounterMetrics[0]
            $metric.test_id | Should -Be $script:TestId
        }

        It "Should have global attribute set on subsystem" {
            $metric = $script:CapturedCounterMetrics[0]
            $metric.global_attr | Should -Be 'global_value'
        }

        It "Should not have global attribute that was removed from subsystem" {
            $metric = $script:CapturedCounterMetrics[0]
            $metric.global_removed | Should -BeNullOrEmpty
        }
    }

    Context "Tracing Capture Tests" {
        BeforeAll {
            $script:TracingResult = $global:AndroidTracingResult
            $script:TransactionEvent = $null
            $script:TraceId = $null

            # Parse trace ID from output (format: TRACE_CAPTURED: <trace-id>)
            $traceLines = @($script:TracingResult.Output | Where-Object { $_ -match 'TRACE_CAPTURED: ' })
            if ($traceLines.Count -gt 0) {
                $script:TraceId = ($traceLines[0] -split 'TRACE_CAPTURED: ')[-1].Trim()
                Write-Host "Captured Trace ID: $($script:TraceId)" -ForegroundColor Cyan

                # Fetch transaction from Sentry using Get-SentryTestTransaction
                try {
                    $script:TransactionEvent = Get-SentryTestTransaction -TraceId $script:TraceId
                    Write-Host "Transaction fetched from Sentry successfully" -ForegroundColor Green
                }
                catch {
                    Write-Host "Failed to fetch transaction from Sentry: $_" -ForegroundColor Red
                }
            }
            else {
                Write-Host "Warning: No TRACE_CAPTURED line found in output" -ForegroundColor Yellow
            }
        }

        It "Should output TRACE_CAPTURED with trace ID" {
            $script:TraceId | Should -Not -BeNullOrEmpty
        }

        It "Should output TEST_RESULT with success" {
            $testResultLine = $script:TracingResult.Output | Where-Object { $_ -match 'TEST_RESULT:' }
            $testResultLine | Should -Not -BeNullOrEmpty
            $testResultLine | Should -Match '"success"\s*:\s*true'
        }

        It "Should capture transaction in Sentry" {
            $script:TransactionEvent | Should -Not -BeNullOrEmpty
        }

        It "Should have correct transaction name" {
            $script:TransactionEvent.title | Should -Be 'integration.tracing.test'
        }

        It "Should have correct transaction operation" {
            $script:TransactionEvent.contexts.trace.op | Should -Be 'e2e.test'
        }

        It "Should have test tags on transaction" {
            $tags = $script:TransactionEvent.tags
            ($tags | Where-Object { $_.key -eq 'test.type' }).value | Should -Be 'tracing'
            ($tags | Where-Object { $_.key -eq 'test.suite' }).value | Should -Be 'integration'
        }

        It "Should not pass transaction through BeforeSendHandler" {
            $tags = $script:TransactionEvent.tags
            $tags | Where-Object { $_.key -eq 'before_send.handled' } | Should -BeNullOrEmpty
        }

        It "Should not have tag removed from transaction" {
            $tags = $script:TransactionEvent.tags
            $tags | Where-Object { $_.key -eq 'tracing.to_be_removed' } | Should -BeNullOrEmpty
        }

        It "Should have transaction data" {
            $script:TransactionEvent.contexts.trace.data.test_data | Should -Not -BeNullOrEmpty
            $script:TransactionEvent.contexts.trace.data.test_data.data_key | Should -Be 'data_value'
        }

        It "Should not have data removed from transaction" {
            $script:TransactionEvent.contexts.trace.data.data_to_be_removed | Should -BeNullOrEmpty
        }

        It "Should have error status on transaction" {
            $script:TransactionEvent.contexts.trace.status | Should -Be 'internal_error'
        }

        It "Should have child spans" {
            $script:TransactionEvent.spans | Should -Not -BeNullOrEmpty
            $script:TransactionEvent.spans.Count | Should -BeGreaterOrEqual 2
        }

        It "Should have child span with correct operation and description" {
            $childSpan = $script:TransactionEvent.spans | Where-Object { $_.op -eq 'e2e.child' }
            $childSpan | Should -Not -BeNullOrEmpty
            $childSpan.description | Should -Be 'Child span description'
        }

        It "Should have data on child span" {
            $childSpan = $script:TransactionEvent.spans | Where-Object { $_.op -eq 'e2e.child' }
            $childSpan.data.span_data | Should -Not -BeNullOrEmpty
            $childSpan.data.span_data.span_key | Should -Be 'span_value'
        }

        It "Should have error status on child span" {
            $childSpan = $script:TransactionEvent.spans | Where-Object { $_.op -eq 'e2e.child' }
            $childSpan.status | Should -Be 'internal_error'
        }

        It "Should have ok status on grandchild span" {
            $grandchildSpan = $script:TransactionEvent.spans | Where-Object { $_.op -eq 'e2e.grandchild' }
            $grandchildSpan.status | Should -Be 'ok'
        }

        It "Should have grandchild span with correct operation and description" {
            $grandchildSpan = $script:TransactionEvent.spans | Where-Object { $_.op -eq 'e2e.grandchild' }
            $grandchildSpan | Should -Not -BeNullOrEmpty
            $grandchildSpan.description | Should -Be 'Grandchild span description'
        }

        It "Should have correct span hierarchy" {
            $childSpan = $script:TransactionEvent.spans | Where-Object { $_.op -eq 'e2e.child' }
            $grandchildSpan = $script:TransactionEvent.spans | Where-Object { $_.op -eq 'e2e.grandchild' }
            $grandchildSpan.parent_span_id | Should -Be $childSpan.span_id
        }
    }

    Context "Tracing Timestamps Tests" {
        BeforeAll {
            $script:TracingTimestampsResult = $global:AndroidTracingTimestampsResult
            $script:TransactionEvent = $null
            $script:TraceId = $null
            $script:BaseTimestamp = $null

            # Parse base timestamp the explicit timings are offset from (format: TRACE_BASE_TIMESTAMP: <microseconds>)
            $timestampLines = @($script:TracingTimestampsResult.Output | Where-Object { $_ -match 'TRACE_BASE_TIMESTAMP: ' })
            if ($timestampLines.Count -gt 0) {
                $script:BaseTimestamp = [double]($timestampLines[0] -split 'TRACE_BASE_TIMESTAMP: ')[-1].Trim() / 1e6
            }

            # Parse trace ID from output (format: TRACE_CAPTURED: <trace-id>)
            $traceLines = @($script:TracingTimestampsResult.Output | Where-Object { $_ -match 'TRACE_CAPTURED: ' })
            if ($traceLines.Count -gt 0) {
                $script:TraceId = ($traceLines[0] -split 'TRACE_CAPTURED: ')[-1].Trim()
                Write-Host "Captured Trace ID: $($script:TraceId)" -ForegroundColor Cyan

                try {
                    $script:TransactionEvent = Get-SentryTestTransaction -TraceId $script:TraceId
                    Write-Host "Transaction fetched from Sentry successfully" -ForegroundColor Green
                }
                catch {
                    Write-Host "Failed to fetch transaction from Sentry: $_" -ForegroundColor Red
                }
            }
            else {
                Write-Host "Warning: No TRACE_CAPTURED line found in output" -ForegroundColor Yellow
            }
        }

        It "Should output TRACE_CAPTURED with trace ID" {
            $script:TraceId | Should -Not -BeNullOrEmpty
        }

        It "Should output TRACE_BASE_TIMESTAMP" {
            $script:BaseTimestamp | Should -Not -BeNullOrEmpty
        }

        It "Should output TEST_RESULT with success" {
            $testResultLine = $script:TracingTimestampsResult.Output | Where-Object { $_ -match 'TEST_RESULT:' }
            $testResultLine | Should -Not -BeNullOrEmpty
            $testResultLine | Should -Match '"success"\s*:\s*true'
        }

        It "Should capture transaction in Sentry" {
            $script:TransactionEvent | Should -Not -BeNullOrEmpty
        }

        It "Should have explicit transaction start timestamp" {
            [math]::Abs([double]$script:TransactionEvent.startTimestamp - ($script:BaseTimestamp - 10)) | Should -BeLessOrEqual 1
        }

        It "Should have explicit transaction end timestamp" {
            [math]::Abs([double]$script:TransactionEvent.endTimestamp - ($script:BaseTimestamp - 2)) | Should -BeLessOrEqual 1
        }

        It "Should keep status on transaction finished with timestamp" {
            $script:TransactionEvent.contexts.trace.status | Should -Be 'internal_error'
        }

        It "Should keep status on child span finished with timestamp" {
            $childSpan = $script:TransactionEvent.spans | Where-Object { $_.op -eq 'e2e.timestamps.child' }
            $childSpan.status | Should -Be 'internal_error'
        }

        It "Should have explicit child span start timestamp" {
            $childSpan = $script:TransactionEvent.spans | Where-Object { $_.op -eq 'e2e.timestamps.child' }
            $childSpan | Should -Not -BeNullOrEmpty
            [math]::Abs([double]$childSpan.start_timestamp - ($script:BaseTimestamp - 8)) | Should -BeLessOrEqual 1
        }

        It "Should have explicit child span end timestamp" {
            $childSpan = $script:TransactionEvent.spans | Where-Object { $_.op -eq 'e2e.timestamps.child' }
            $childSpan | Should -Not -BeNullOrEmpty
            [math]::Abs([double]$childSpan.timestamp - ($script:BaseTimestamp - 5)) | Should -BeLessOrEqual 1
        }
    }

    Context "Hang Tracking Tests" {
        BeforeAll {
            $script:HangResult = $global:AndroidHangResult
            $script:HangEvent = $null

            # Parse hang event ID from output (format: EVENT_CAPTURED: <guid>)
            $eventIds = Get-EventIds -AppOutput $script:HangResult.Output -ExpectedCount 1

            if ($eventIds -and $eventIds.Count -gt 0) {
                Write-Host "Hang ID captured: $($eventIds[0])" -ForegroundColor Cyan
                $hangId = $eventIds[0]

                # Fetch hang event using the test.hang_id tag (event was uploaded in-session)
                try {
                    $script:HangEvent = Get-SentryTestEvent -TagName 'test.hang_id' -TagValue "$hangId"
                    Write-Host "Hang event fetched from Sentry successfully" -ForegroundColor Green
                }
                catch {
                    Write-Host "Failed to fetch hang event from Sentry: $_" -ForegroundColor Red
                }
            }
            else {
                Write-Host "Warning: No hang event ID found in output" -ForegroundColor Yellow
            }
        }

        It "Should output event ID" {
            $eventIds = Get-EventIds -AppOutput $script:HangResult.Output -ExpectedCount 1
            $eventIds | Should -Not -BeNullOrEmpty
            $eventIds.Count | Should -Be 1
        }

        It "Should output TEST_RESULT with success" {
            $testResultLine = $script:HangResult.Output | Where-Object { $_ -match 'TEST_RESULT:' }
            $testResultLine | Should -Not -BeNullOrEmpty
            $testResultLine | Should -Match '"success"\s*:\s*true'
        }

        It "Should capture hang event in Sentry" {
            $script:HangEvent | Should -Not -BeNullOrEmpty
        }

        It "Should have correct event type and platform" {
            $script:HangEvent.type | Should -Be 'error'
            $script:HangEvent.platform | Should -Be 'native'
        }

        It "Should have exception with expected type and value" {
            $script:HangEvent.exception | Should -Not -BeNullOrEmpty
            $script:HangEvent.exception.values | Should -Not -BeNullOrEmpty
            $exception = $script:HangEvent.exception.values[0]
            $exception.type | Should -Be 'AppHang'
            $exception.value | Should -Match 'App hung for at least \d+ ms'
        }

        It "Should have AppHang mechanism" {
            $exception = $script:HangEvent.exception.values[0]
            $exception.mechanism.type | Should -Be 'AppHang'
        }

        It "Should have stack trace" {
            $exception = $script:HangEvent.exception.values[0]
            $exception.stacktrace | Should -Not -BeNullOrEmpty
            $exception.stacktrace.frames | Should -Not -BeNullOrEmpty
        }

        It "Should have test.hang_id tag for correlation" {
            $tags = $script:HangEvent.tags
            $hangIdTag = $tags | Where-Object { $_.key -eq 'test.hang_id' }
            $hangIdTag | Should -Not -BeNullOrEmpty
            $hangIdTag.value | Should -Not -BeNullOrEmpty
        }

        It "Should have CrashType tag" {
            $tags = $script:HangEvent.tags
            ($tags | Where-Object { $_.key -eq 'CrashType' }).value | Should -Be 'Hang'
        }
    }
}

AfterAll {
    # Disconnect from Sentry API
    Write-Host "Disconnecting from Sentry API..." -ForegroundColor Yellow
    Disconnect-SentryApi

    Write-Host "Integration tests complete" -ForegroundColor Green
}
