// Copyright (c) 2025 Sentry. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Logging/LogVerbosity.h"
#include "SentryDataTypes.h"
#include "UObject/NoExportTypes.h"
#include "SentrySettings.generated.h"

class USentryBeforeSendHandler;
class USentryBeforeSendFeedbackHandler;
class USentryBeforeBreadcrumbHandler;
class USentryBeforeLogHandler;
class USentryBeforeMetricHandler;
class USentryTraceSampler;

UENUM(BlueprintType)
enum class ESentryTracesSamplingType : uint8
{
	// Use uniform sample rate for all transactions
	UniformSampleRate,
	// Control the sample rate based on the transaction itself and the context in which it's captured
	TracesSampler
};

UENUM(BlueprintType)
enum class ESentryCliLogLevel : uint8
{
	Trace,
	Debug,
	Info,
	Warn,
	Error
};

UENUM(BlueprintType)
enum class ESentryDatabaseLocation : uint8
{
	// Root directory of the current project - `FPaths::ProjectDir()`
	ProjectDirectory,
	// Root directory for user-specific game files - `FPaths::ProjectUserDir()`
	ProjectUserDirectory
};

UENUM(BlueprintType)
enum class ESentryCrashReporterCacheKeep : uint8
{
	// Use the crash reporter's compiled-in default (Offline)
	Default,
	// Never retain envelopes after submission attempts
	None,
	// Retain envelopes only when the host appears offline
	Offline,
	// Always retain envelopes regardless of submission outcome
	Always
};

UENUM(BlueprintType)
enum class ESentryCrashReporterView : uint8
{
	Feedback,
	Tags,
	Contexts,
	Extra,
	Sdk UMETA(DisplayName = "SDK"),
	User,
	Attachments,
	Stacktrace,
	Envelope
};

UENUM(BlueprintType)
enum class ESentryCrashBackend : uint8
{
	Auto UMETA(DisplayName = "Auto (recommended)", ToolTip = "Native on Windows, Linux and Xbox. Cocoa on macOS."),
	Native UMETA(ToolTip = "Native on all supported platforms."),
	Legacy UMETA(ToolTip = "Crashpad on Windows and Linux. Breakpad on Xbox. On macOS same as Auto (Cocoa)."),
};

UENUM(BlueprintType)
enum class ESentryAndroidNativeCrashSource : uint8
{
	// Capture crashes using the sentry-native NDK signal handler only
	NdkSignalHandler,
	// Capture crashes using Android tombstones only
	TombstoneOnly,
	// Capture crashes using NDK integration with additional context merged from tombstones (recommended)
	TombstoneMergedWithNdk,
};

USTRUCT(BlueprintType)
struct FAutomaticBreadcrumbs
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Map loading started", ToolTip = "Flag indicating whether to automatically add breadcrumb when map loading starts."))
	bool bOnMapLoadingStarted = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Map loaded", ToolTip = "Flag indicating whether to automatically add breadcrumb after map was loaded."))
	bool bOnMapLoaded = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Game state class changed", ToolTip = "Flag indicating whether to automatically add breadcrumb when application code changes game state."))
	bool bOnGameStateClassChanged = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Game session ID changed", ToolTip = "Flag indicating whether to automatically add breadcrumb when application code changes the currently active game session."))
	bool bOnGameSessionIDChanged = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "User activity string changed", ToolTip = "Flag indicating whether to automatically add breadcrumb when application code changes the user activity hint string for analytics, crash reports, etc."))
	bool bOnUserActivityStringChanged = false;
};

USTRUCT(BlueprintType)
struct FAutomaticBreadcrumbsForLogs
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Fatal", ToolTip = "Flag indicating whether to automatically add breadcrumb when printing log message with Fatal verbosity level."))
	bool bOnFatalLog = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Error", ToolTip = "Flag indicating whether to automatically add breadcrumb when printing log message with Error verbosity level."))
	bool bOnErrorLog = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Warning", ToolTip = "Flag indicating whether to automatically add breadcrumb when printing log message with Warning verbosity level."))
	bool bOnWarningLog = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Display/Log", ToolTip = "Flag indicating whether to automatically add breadcrumb when printing log message with Display/Log verbosity level."))
	bool bOnInfoLog = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Verbose/VeryVerbose", ToolTip = "Flag indicating whether to automatically add breadcrumb when printing log message with Verbose/VeryVerbose verbosity level."))
	bool bOnDebugLog = false;
};

USTRUCT(BlueprintType)
struct FStructuredLogsLevels
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Fatal", ToolTip = "Flag indicating whether to forward Fatal log messages to Sentry structured logging."))
	bool bOnFatalLog = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Error", ToolTip = "Flag indicating whether to forward Error log messages to Sentry structured logging."))
	bool bOnErrorLog = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Warning", ToolTip = "Flag indicating whether to forward Warning log messages to Sentry structured logging."))
	bool bOnWarningLog = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Display/Log", ToolTip = "Flag indicating whether to forward Display/Log messages to Sentry structured logging."))
	bool bOnInfoLog = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Verbose", ToolTip = "Flag indicating whether to forward Verbose messages to Sentry structured logging."))
	bool bOnDebugLog = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "VeryVerbose", ToolTip = "Flag indicating whether to forward VeryVerbose messages to Sentry structured logging."))
	bool bOnTraceLog = false;
};

USTRUCT(BlueprintType)
struct FTagsPromotion
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Build configuration", ToolTip = "Flag indicating whether the build configuration should be promoted to a captured event's tag."))
	bool bPromoteBuildConfiguration = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Target type", ToolTip = "Flag indicating whether the target type should be promoted to a captured event's tag."))
	bool bPromoteTargetType = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Engine mode", ToolTip = "Flag indicating whether the engine mode should be promoted to a captured event's tag."))
	bool bPromoteEngineMode = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Is game", ToolTip = "Flag indicating whether the `IsGame` parameter should be promoted to a captured event's tag."))
	bool bPromoteIsGame = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Is standalone", ToolTip = "Flag indicating whether the `IsStandalone` parameter should be promoted to a captured event's tag."))
	bool bPromoteIsStandalone = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Is unattended", ToolTip = "Flag indicating whether the `IsUnattended` parameter should be promoted to a captured event's tag."))
	bool bPromoteIsUnattended = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Is promoted build", ToolTip = "Flag indicating whether the `IsPromotedBuild` parameter should be promoted to a captured event's tag."))
	bool bPromoteIsPromotedBuild = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Engine branch", ToolTip = "Flag indicating whether the engine branch name should be promoted to a captured event's tag."))
	bool bPromoteEngineBranch = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Engine changelist", ToolTip = "Flag indicating whether the engine changelist number should be promoted to a captured event's tag."))
	bool bPromoteEngineChangelist = true;
};

USTRUCT(BlueprintType)
struct FEnableBuildConfigurations
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Debug", ToolTip = "Flag indicating whether event capturing should be enabled for the Debug build configuration."))
	bool bEnableDebug = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "DebugGame", ToolTip = "Flag indicating whether event capturing should be enabled for the DebugGame build configuration."))
	bool bEnableDebugGame = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Development", ToolTip = "Flag indicating whether event capturing should be enabled for the Development build configuration."))
	bool bEnableDevelopment = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Test", ToolTip = "Flag indicating whether event capturing should be enabled for the Test build configuration."))
	bool bEnableTest = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Shipping", ToolTip = "Flag indicating whether event capturing should be enabled for the Shipping build configuration."))
	bool bEnableShipping = true;
};

USTRUCT(BlueprintType)
struct FEnableBuildTargets
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Client", ToolTip = "Flag indicating whether event capturing should be enabled for the Client target type."))
	bool bEnableClient = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Game", ToolTip = "Flag indicating whether event capturing should be enabled for the Game target type."))
	bool bEnableGame = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Editor", ToolTip = "Flag indicating whether event capturing should be enabled for the Editor target type."))
	bool bEnableEditor = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Server", ToolTip = "Flag indicating whether event capturing should be enabled for the Server target type."))
	bool bEnableServer = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Program", ToolTip = "Flag indicating whether event capturing should be enabled for the Program target type."))
	bool bEnableProgram = true;
};

USTRUCT(BlueprintType)
struct FSentryCrashReporterImagery
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Override default app logo", ToolTip = "Replace the default crash reporter logo with a custom PNG image. On Windows, the image is also used as the crash reporter window and taskbar icon, so a square image is recommended."))
	bool bOverrideAppLogo = false;
};

USTRUCT(BlueprintType)
struct FSentryCrashReporterAppearance
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (InlineEditConditionToggle))
	bool bOverrideWindowTitle = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Window title", ToolTip = "Custom title for the crash reporter window.", EditCondition = "bOverrideWindowTitle"))
	FString WindowTitle;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (InlineEditConditionToggle))
	bool bOverrideHeaderText = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Header text", ToolTip = "Header text shown in the crash reporter dialog.", EditCondition = "bOverrideHeaderText"))
	FString HeaderText;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (InlineEditConditionToggle))
	bool bOverrideHeaderDescription = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Header description (leave empty to hide the text)", ToolTip = "Description text shown below the header. Leave empty to hide.", EditCondition = "bOverrideHeaderDescription"))
	FString HeaderDescription;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (InlineEditConditionToggle))
	bool bOverrideSubmitButtonLabel = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Submit button label", ToolTip = "Label for the submit/send button.", EditCondition = "bOverrideSubmitButtonLabel"))
	FString SubmitButtonLabel;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (InlineEditConditionToggle))
	bool bOverrideCancelButtonLabel = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Cancel button label (leave empty to hide the button)", ToolTip = "Label for the cancel button. Set to empty string to hide the button.", EditCondition = "bOverrideCancelButtonLabel"))
	FString CancelButtonLabel;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (InlineEditConditionToggle))
	bool bOverrideAccentColor = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Accent color", ToolTip = "Primary accent color for the crash reporter UI. Alpha channel is ignored.", EditCondition = "bOverrideAccentColor"))
	FColor AccentColor = FColor(0, 120, 212);

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Window closable", ToolTip = "When disabled, the user cannot close the crash reporter window without submitting the report. The native close button is disabled and the cancel button is hidden."))
	bool bWindowClosable = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Cache mode", ToolTip = "Initial cache mode shown to the user in the crash reporter when they have not selected one. The user can still override this at runtime. 'None' never keeps envelopes after submission, 'Offline' keeps them only while the host is offline, 'Always' keeps them regardless of submission outcome. Leave as 'Default' to let the crash reporter use its built-in default."))
	ESentryCrashReporterCacheKeep CacheKeep = ESentryCrashReporterCacheKeep::Default;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "Views", ToolTip = "Views to show in the crash reporter, in tab order. The first listed view that has data is selected at startup. Leave empty to show all views in the default order."))
	TArray<ESentryCrashReporterView> Views;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General",
		Meta = (DisplayName = "App logo", ToolTip = "Replace the default crash reporter logo with a custom PNG image. The file is stored in Build/SentryCrashReporter/ under your project and staged alongside the plugin during packaging."))
	FSentryCrashReporterImagery Imagery;
};

USTRUCT(BlueprintType)
struct FSentrySessionReplayOptions
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (DisplayName = "Fragment duration (seconds)", ToolTip = "Length of each fMP4 fragment. Shorter values reduce the worst-case lost-tail at crash time, but increase keyframe frequency and lower compression efficiency.",
			ClampMin = 0.1f, ClampMax = 2.0f))
	float FragmentSeconds = 0.5f;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (DisplayName = "Rotation interval (seconds)", ToolTip = "How often the on-disk replay clip is refreshed by atomic rename.",
			ClampMin = 0.25f, ClampMax = 5.0f))
	float RotationIntervalSeconds = 1.0f;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (DisplayName = "Target framerate", ClampMin = 1, ClampMax = 60))
	int32 Framerate = 30;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (DisplayName = "Target bitrate (kbps)", ClampMin = 200, ClampMax = 20000))
	int32 BitrateKbps = 2000;
};

USTRUCT(BlueprintType)
struct FSentryGameStateCaptureOptions
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (DisplayName = "Capture window (seconds)", ToolTip = "Length of the rolling window of game state kept for the crash attachment.",
			ClampMin = 5, ClampMax = 120))
	int32 WindowSeconds = 30;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (DisplayName = "Sample interval (seconds)", ToolTip = "How often to record a game state sample.",
			ClampMin = 0.05f, ClampMax = 1.0f))
	float SampleInterval = 0.2f;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (DisplayName = "Max size (KiB)", ToolTip = "Maximum size of the captured game state. The oldest samples are dropped first when the limit is reached.",
			ClampMin = 64, ClampMax = 10240))
	int32 MaxSizeKb = 1024;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (DisplayName = "Capture UI", ToolTip = "Records the layout of UMG widgets in the viewport (position, type, hover and enabled state, progress bar values) and widget open/close events. Increases the capture size noticeably."))
	bool CaptureUI = false;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (DisplayName = "Capture UI text", ToolTip = "Records the text of text blocks. Editable text is never recorded. Requires `Send default PII` to be enabled since UI text may contain personal data.",
			EditCondition = "CaptureUI"))
	bool CaptureUIText = false;

	UPROPERTY(Config, EditAnywhere, Category = "General",
		Meta = (DisplayName = "Capture UI clicks", ToolTip = "Records mouse clicks and the widget under the cursor.",
			EditCondition = "CaptureUI"))
	bool CaptureUIClicks = true;
};

/**
 * Sentry settings used for plugin configuration.
 */
UCLASS(Config = Engine, defaultconfig)
class SENTRY_API USentrySettings : public UObject
{
	GENERATED_UCLASS_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Core",
		Meta = (DisplayName = "Initialize SDK automatically", ToolTip = "Flag indicating whether to automatically initialize the SDK when the app starts.", ConfigRestartRequired = true))
	bool InitAutomatically;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Core",
		Meta = (DisplayName = "DSN", ToolTip = "The DSN (Data Source Name) tells the SDK where to send the events to. Get your DSN in the Sentry dashboard."))
	FString Dsn;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Core",
		Meta = (DisplayName = "Environment", ToolTip = "Environment which will be used for enriching events."))
	FString Environment;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Core",
		Meta = (DisplayName = "Distribution", ToolTip = "Distribution which will be used for enriching events."))
	FString Dist;

	UPROPERTY(Config, EditAnywhere, Category = "Core",
		Meta = (InlineEditConditionToggle))
	bool OverrideReleaseName;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Core",
		Meta = (DisplayName = "Override release name", ToolTip = "Release name which will be used for enriching events.", EditCondition = "OverrideReleaseName"))
	FString Release;

	UPROPERTY(Config, EditAnywhere, Category = "Core",
		Meta = (DisplayName = "Sample rate", ToolTip = "Configures the sample rate for error events in the range of 0.0 to 1.0. The default is 1.0 which means that 100% of error events are sent. If set to 0.1 only 10% of error events will be sent. Events are picked randomly.", ClampMin = 0.0f, ClampMax = 1.0f))
	float SampleRate;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category = "Core",
		Meta = (DisplayName = "Editor DSN", ToolTip = "DSN (Data Source Name) used when running in the editor. Use it to send events from the editor to a different project than packaged games. Defaults to DSN if not provided."))
	FString EditorDsn;

	UPROPERTY(Config, EditAnywhere, AdvancedDisplay, Category = "Core",
		Meta = (DisplayName = "Enable SDK diagnostic logging", ToolTip = "Flag indicating whether to print the SDK's internal diagnostic messages to the game log."))
	bool Debug;

	UPROPERTY(Config, EditAnywhere, AdvancedDisplay, Category = "Core",
		Meta = (DisplayName = "Diagnostic logging level", ToolTip = "Minimum level of SDK diagnostic messages to print.", EditCondition = "Debug"))
	ESentryLevel DebugLevel;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category = "Core",
		Meta = (DisplayName = "Enable for build configurations"))
	FEnableBuildConfigurations EnableBuildConfigurations;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category = "Core",
		Meta = (DisplayName = "Enable for build target types"))
	FEnableBuildTargets EnableBuildTargets;

	UPROPERTY(Config, EditAnywhere, AdvancedDisplay, Category = "Core",
		Meta = (DisplayName = "Enable for promoted builds only", ToolTip = "Flag indicating whether to enable for promoted builds only."))
	bool EnableForPromotedBuildsOnly;

	UPROPERTY(Config, EditAnywhere, Category = "Crash Handling",
		Meta = (DisplayName = "Override engine crash handling", ToolTip = "Disables Unreal Engine's built-in crash handling so that Sentry captures crashes. When disabled, crashes are handled by the engine and reported through Unreal Crash Reporter.",
			SentryPlatforms = "Win64,Xbox", SentryMinEngine = "5.2"))
	bool OverrideEngineCrashHandling;

	UPROPERTY(Config, EditAnywhere, Category = "Crash Handling",
		Meta = (DisplayName = "Crash backend", ToolTip = "Backend used to capture and send crashes.",
			SentryPlatforms = "Win64,Linux,Mac,Xbox", SentryRequiresRebuild))
	ESentryCrashBackend CrashBackend;

	UPROPERTY(Config, EditAnywhere, Category = "Crash Handling",
		Meta = (DisplayName = "Crash reporting mode", ToolTip = "Controls how crash data is collected and sent to Sentry. Minidump mode sends raw dumps for server-side symbolication. Native stackwalking performs client-side unwinding for faster, smaller payloads.",
			EditCondition = "CrashBackend != ESentryCrashBackend::Legacy"))
	ESentryCrashReportingMode CrashReportingMode;

	UPROPERTY(Config, EditAnywhere, Category = "Crash Handling",
		Meta = (DisplayName = "Minidump capture mode", ToolTip = "Controls how much memory is captured in crash minidumps. Larger captures provide more debugging information but take longer to generate and upload.",
			EditCondition = "CrashBackend != ESentryCrashBackend::Legacy && CrashReportingMode != ESentryCrashReportingMode::NativeStackwalking"))
	ESentryMinidumpMode MinidumpMode;

	UPROPERTY(Config, EditAnywhere, Category = "Crash Handling",
		Meta = (DisplayName = "Thread stackwalk mode", ToolTip = "Controls which threads have their stack walked client-side. Walking every thread gives the most context but can noticeably delay crash processing in applications with a high thread count, such as editor builds. Requires native stackwalking to be enabled in the crash reporting mode.",
			EditCondition = "CrashBackend != ESentryCrashBackend::Legacy"))
	ESentryThreadStackwalkMode ThreadStackwalkMode;

	UPROPERTY(Config, EditAnywhere, Category = "Crash Handling",
		Meta = (DisplayName = "Crash upload mode", ToolTip = "Controls what happens after crash data is captured. Sync keeps the crashed application blocked until the crash daemon finishes uploading. Async lets it terminate immediately while the daemon continues uploading in the background, which avoids long freezes when sending large crash payloads.",
			EditCondition = "CrashBackend != ESentryCrashBackend::Legacy"))
	ESentryCrashUploadMode CrashUploadMode;

	UPROPERTY(Config, EditAnywhere, Category = "Crash Handling",
		Meta = (DisplayName = "Android native crash source", ToolTip = "Mechanism used to capture Android crashes and enrich them with additional context.", SentryPlatforms = "Android"))
	ESentryAndroidNativeCrashSource AndroidNativeCrashSource;

	UPROPERTY(Config, EditAnywhere, AdvancedDisplay, Category = "Crash Handling",
		Meta = (DisplayName = "Delay app shutdown until crash report is uploaded", ToolTip = "Flag indicating whether Crashpad should delay application shutdown until the upload of the crash report is completed. It is useful in Docker environment where the life cycle of all processes is bound by the root process.",
			EditCondition = "CrashBackend == ESentryCrashBackend::Legacy", SentryPlatforms = "Win64,Linux"))
	bool CrashpadWaitForUpload;

	UPROPERTY(Config, EditAnywhere, AdvancedDisplay, Category = "Crash Handling",
		Meta = (DisplayName = "Enable logging during crash handling", ToolTip = "Flag indicating whether the SDK should log additional crash information (such as stack traces and error messages). This is intended for debug builds only and is not safe for production use.",
			SentryPlatforms = "Win64,Linux,Mac:Native,Consoles"))
	bool EnableOnCrashLogging;

	UPROPERTY(Config, EditAnywhere, Category = "Enriching Events",
		Meta = (DisplayName = "Attach stack trace to manually captured events", ToolTip = "Flag indicating whether to attach stack trace automatically to events captured with CaptureMessage or CaptureEvent. Crashes, asserts and ensures always include a stack trace."))
	bool AttachStacktrace;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Enriching Events",
		Meta = (DisplayName = "Promote values to tags"))
	FTagsPromotion TagsPromotion;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Enriching Events|Breadcrumbs",
		Meta = (DisplayName = "Max breadcrumbs", Tooltip = "Total amount of breadcrumbs that should be captured."))
	int32 MaxBreadcrumbs;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Enriching Events|Breadcrumbs",
		Meta = (DisplayName = "Automatically add breadcrumbs for events"))
	FAutomaticBreadcrumbs AutomaticBreadcrumbs;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Enriching Events|Breadcrumbs",
		Meta = (DisplayName = "Automatically add breadcrumbs for log messages with verbosity level"))
	FAutomaticBreadcrumbsForLogs AutomaticBreadcrumbsForLogs;

	UPROPERTY(Config, EditAnywhere, Category = "Enriching Events|Attachments",
		Meta = (DisplayName = "Attach game log", ToolTip = "Flag indicating whether to attach game log automatically to captured events. Not available in shipping builds."))
	bool AttachGameLog;

	UPROPERTY(Config, EditAnywhere, Category = "Enriching Events|Attachments",
		Meta = (DisplayName = "Attach screenshots", ToolTip = "Flag indicating whether to attach a screenshot of the application to crash and ensure events."))
	bool AttachScreenshot;

	UPROPERTY(Config, EditAnywhere, Category = "Enriching Events|Attachments",
		Meta = (DisplayName = "Enable out-of-process screenshot capturing", ToolTip = "Flag indicating whether crash screenshots should be captured out-of-process by the native SDK using OS-level APIs instead of Unreal's Slate renderer. More reliable during crashes since it doesn't depend on the rendering pipeline being functional. Requires `Attach screenshots` to be enabled.",
			EditCondition = "AttachScreenshot", SentryPlatforms = "Win64,Xbox", SentryExperimental))
	bool EnableOutOfProcessScreenshots;

	UPROPERTY(Config, EditAnywhere, Category = "Enriching Events|Attachments",
		Meta = (DisplayName = "Attach GPU dump", ToolTip = "Flag indicating whether to attach GPU crash dump when an error occurs. Currently this feature is supported for Nvidia graphics only.", SentryPlatforms = "Win64"))
	bool AttachGpuDump;

	UPROPERTY(Config, EditAnywhere, Category = "Enriching Events|Attachments",
		Meta = (DisplayName = "Send GPU dump as separate event", ToolTip = "Flag indicating whether to send GPU crash dump with a separate event linked to the crash event. Applies to the native backend only.",
			EditCondition = "AttachGpuDump", SentryPlatforms = "Win64", SentryExperimental))
	bool SplitGpuCrashEvents;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Enriching Events|Attachments",
		Meta = (DisplayName = "Max attachment size (bytes)", Tooltip = "Max attachment size for each attachment in bytes. Default is 20 MiB compressed. Please also check the maximum attachment size of Relay to make sure your attachments don't get discarded there: https://docs.sentry.io/product/relay/options/",
			SentryPlatforms = "Mac:Cocoa,IOS"))
	int32 MaxAttachmentSize;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Enriching Events|Attachments",
		Meta = (DisplayName = "Enable large attachments", ToolTip = "When enabled, attachments above an internal size threshold are uploaded out-of-band via a separate request. When disabled, oversized attachments are rejected by Sentry.",
			SentryPlatforms = "Win64,Linux,Mac:Native,Consoles"))
	bool EnableLargeAttachments;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category = "Enriching Events",
		Meta = (DisplayName = "In-app includes", Tooltip = "A list of string prefixes of module names that belong to the app.", SentryPlatforms = "Mac:Cocoa,IOS,Android"))
	TArray<FString> InAppInclude;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category = "Enriching Events",
		Meta = (DisplayName = "In-app excludes", Tooltip = "A list of string prefixes of module names that don't belong to the app.", SentryPlatforms = "Android"))
	TArray<FString> InAppExclude;

	UPROPERTY(Config, EditAnywhere, Category = "App Hangs",
		Meta = (DisplayName = "Enable hang tracking", ToolTip = "Track application hangs (unresponsive game thread). By default uses Unreal Engine's built-in FThreadHeartBeat, which is available on Windows and Linux only. On other platforms enable `Use native hang tracking`. Only effective in packaged builds."))
	bool EnableHangTracking;

	UPROPERTY(Config, EditAnywhere, Category = "App Hangs",
		Meta = (DisplayName = "Hang timeout (seconds)", ToolTip = "Duration in seconds that a thread must be unresponsive before a hang event is captured.",
			EditCondition = "EnableHangTracking", ClampMin = 1.0f))
	float HangTimeoutDuration;

	UPROPERTY(Config, EditAnywhere, Category = "App Hangs",
		Meta = (DisplayName = "Use native hang tracking", ToolTip = "Detect hangs with the sentry-native SDK's built-in app-hang watchdog instead of Unreal Engine's FThreadHeartBeat-based watcher. Works with any crash handler backend (both Crashpad and Native). Supported on Windows, Linux, macOS (Native) and Xbox. On Android, routes through the NDK app-hang watchdog to monitor the game thread, running alongside (not replacing) the JVM ANR watchdog. Ignored on other platforms.",
			EditCondition = "EnableHangTracking", SentryPlatforms = "Win64,Linux,Mac:Native,Android,Xbox"))
	bool UseNativeHangTracking;

	UPROPERTY(Config, EditAnywhere, Category = "App Hangs",
		Meta = (DisplayName = "Attach all threads to hang events", ToolTip = "Attach the stack traces of all threads to hang events captured by the native hang watchdog. Shows what the game thread waits on, for example the render thread or a worker that holds a lock. Each thread is paused briefly while its stack is captured, so a capture takes longer in processes with many threads.",
			EditCondition = "EnableHangTracking && UseNativeHangTracking", SentryPlatforms = "Win64,Linux,Mac:Native", SentryExperimental))
	bool AttachAllThreadsToHangEvents;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category = "App Hangs",
		Meta = (DisplayName = "Enable main thread hang tracking", ToolTip = "Flag indicating whether to enable tracking of main thread hangs (App Hangs on Apple platforms, ANRs on Android).", SentryPlatforms = "Mac:Cocoa,IOS,Android"))
	bool EnableAppNotRespondingTracking;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category = "App Hangs",
		Meta = (DisplayName = "Main thread hang timeout (seconds)", ToolTip = "Duration the main thread must be unresponsive before an ANR/app-hang event is captured. Applied on Apple (iOS/macOS) and on Android API < 30. On Android API >= 30, the OS controls the threshold via ApplicationExitInfo and this value is ignored.",
			EditCondition = "EnableAppNotRespondingTracking", ClampMin = 1.0f))
	float AppNotRespondingTimeout;

	UPROPERTY(Config, EditAnywhere, Category = "Release Health",
		Meta = (DisplayName = "Enable automatic session tracking", ToolTip = "Flag indicating whether the SDK should automatically start a new session when it is initialized."))
	bool EnableAutoSessionTracking;

	UPROPERTY(Config, EditAnywhere, Category = "Release Health",
		Meta = (DisplayName = "Session timeout (milliseconds)", ToolTip = "Time interval after which session will be terminated if application is in background mode.",
			SentryPlatforms = "Mac:Cocoa,IOS,Android"))
	int32 SessionTimeout;

	UPROPERTY(Config, EditAnywhere, Category = "Tracing",
		Meta = (DisplayName = "Enable tracing", ToolTip = "Flag indicating whether to enable tracing for performance monitoring."))
	bool EnableTracing;

	UPROPERTY(Config, EditAnywhere, Category = "Tracing",
		Meta = (DisplayName = "Sampling type", ToolTip = "Method of controlling the sample rate for transactions.", EditCondition = "EnableTracing"))
	ESentryTracesSamplingType SamplingType;

	UPROPERTY(Config, EditAnywhere, Category = "Tracing",
		Meta = (DisplayName = "Traces sample rate", ToolTip = "Setting a uniform sample rate for all transactions to a number between 0.0 and 1.0. (For example, to send 20% of transactions, set TracesSampleRate to 0.2).",
			EditCondition = "EnableTracing && SamplingType == ESentryTracesSamplingType::UniformSampleRate", EditConditionHides))
	float TracesSampleRate;

	UPROPERTY(Config, EditAnywhere, Category = "Tracing",
		Meta = (DisplayName = "Traces sampler", ToolTip = "Custom handler for determining traces sample rate based on the sampling context.",
			EditCondition = "EnableTracing && SamplingType == ESentryTracesSamplingType::TracesSampler", EditConditionHides))
	TSubclassOf<USentryTraceSampler> TracesSampler;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Logs",
		Meta = (DisplayName = "Structured logging categories", ToolTip = "List of UE_LOG categories to forward to Sentry structured logging. Leave empty to forward all."))
	TArray<FString> StructuredLogsCategories;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Logs",
		Meta = (DisplayName = "Forward log messages with verbosity level"))
	FStructuredLogsLevels StructuredLogsLevels;

	UPROPERTY(Config, EditAnywhere, Category = "Logs",
		Meta = (DisplayName = "Also send breadcrumbs", ToolTip = "Whether log messages forwarded to structured logging also produce breadcrumbs. Other log messages follow the breadcrumb verbosity settings."))
	bool AddBreadcrumbsWithStructuredLogs;

	UPROPERTY(Config, EditAnywhere, Category = "Metrics",
		Meta = (DisplayName = "Collect frame time metrics", ToolTip = "Automatically collect frame time and per-thread performance metrics (frame duration, game thread, render thread, GPU, FPS)."))
	bool EnableAutoFrameTimeMetrics;

	UPROPERTY(Config, EditAnywhere, Category = "Metrics",
		Meta = (DisplayName = "Frame time sample interval (seconds)", ToolTip = "How often to sample frame time metrics (frame time, thread times, GPU time, FPS). Default: 1 second.",
			EditCondition = "EnableAutoFrameTimeMetrics", ClampMin = 0.05))
	float FrameTimeSampleInterval;

	UPROPERTY(Config, EditAnywhere, Category = "Metrics",
		Meta = (DisplayName = "Collect game stats metrics", ToolTip = "Periodically collect game stats (e.g., process memory usage, active UObject count)."))
	bool EnableAutoGameStatsMetrics;

	UPROPERTY(Config, EditAnywhere, Category = "Metrics",
		Meta = (DisplayName = "Game stats sample interval (seconds)", ToolTip = "How often to sample game stats metrics (memory, UObject count). Default: 60 seconds.",
			EditCondition = "EnableAutoGameStatsMetrics", ClampMin = 1))
	int32 GameStatsSampleInterval;

	UPROPERTY(Config, EditAnywhere, Category = "Metrics",
		Meta = (DisplayName = "Collect GC pause metrics", ToolTip = "Emit a metric for each garbage collection pause duration. GC pauses are a common source of hitches in Unreal Engine games.",
			SentryMinEngine = "5.5"))
	bool EnableAutoGCMetrics;

	UPROPERTY(Config, EditAnywhere, Category = "Metrics",
		Meta = (DisplayName = "Collect network metrics", ToolTip = "Emit network performance metrics (ping, bandwidth, packet loss, jitter) during active multiplayer sessions. Only active when a network driver is present.",
			SentryMinEngine = "5.7"))
	bool EnableAutoNetworkMetrics;

	UPROPERTY(Config, EditAnywhere, Category = "Metrics",
		Meta = (DisplayName = "Network metrics sample interval (seconds)", ToolTip = "How often to sample network metrics. Default: 10 seconds.",
			EditCondition = "EnableAutoNetworkMetrics", ClampMin = 1))
	int32 NetworkMetricsSampleInterval;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Hooks",
		Meta = (DisplayName = "Custom `beforeSend` event handler", ToolTip = "Custom handler for processing events before sending them to Sentry."))
	TSubclassOf<USentryBeforeSendHandler> BeforeSendHandler;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Hooks",
		Meta = (DisplayName = "Custom `beforeSendFeedback` handler", ToolTip = "Custom handler for processing user feedback before sending it to Sentry.",
			SentryPlatforms = "!Mac:Cocoa,!IOS"))
	TSubclassOf<USentryBeforeSendFeedbackHandler> BeforeSendFeedbackHandler;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Hooks",
		Meta = (DisplayName = "Custom `beforeBreadcrumb` event handler", ToolTip = "Custom handler for processing breadcrumbs before adding them to the scope."))
	TSubclassOf<USentryBeforeBreadcrumbHandler> BeforeBreadcrumbHandler;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Hooks",
		Meta = (DisplayName = "Custom `beforeLog` event handler", ToolTip = "Custom handler for processing structured logs before sending them to Sentry."))
	TSubclassOf<USentryBeforeLogHandler> BeforeLogHandler;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Hooks",
		Meta = (DisplayName = "Custom `beforeMetric` event handler", ToolTip = "Custom handler for processing metrics before sending them to Sentry."))
	TSubclassOf<USentryBeforeMetricHandler> BeforeMetricHandler;

	UPROPERTY(Config, EditAnywhere, Category = "Privacy & PII",
		Meta = (DisplayName = "Send personally identifiable information", ToolTip = "Flag indicating whether to send personally identifiable information (PII), such as the user's IP address, with captured events."))
	bool SendDefaultPii;

	UPROPERTY(Config, EditAnywhere, Category = "Privacy & PII",
		Meta = (DisplayName = "Require user consent", ToolTip = "True if user's consent is required before the SDK sends any data to Sentry.", SentryPlatforms = "Win64,Linux,Mac:Native,Consoles"))
	bool RequireUserConsent;

	UPROPERTY(Config, EditAnywhere, Category = "Privacy & PII",
		Meta = (DisplayName = "Default user consent given", ToolTip = "True if the default user consent value is 'given'; false if the default value should be 'revoked'.", EditCondition = "RequireUserConsent"))
	bool DefaultUserConsentGiven;

	UPROPERTY(Config, EditAnywhere, Category = "Transport",
		Meta = (InlineEditConditionToggle))
	bool UseProxy;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Transport",
		Meta = (DisplayName = "HTTP proxy", ToolTip = "HTTP proxy through which requests can be tunneled to Sentry.", EditCondition = "UseProxy"))
	FString ProxyUrl;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Transport",
		Meta = (DisplayName = "Shutdown timeout (milliseconds)", ToolTip = "Maximum time to wait for the asynchronous tasks (e.g., in-flight envelope uploads) to finish on shutdown before attempting a forced termination.", ClampMin = 0))
	int32 ShutdownTimeout;

	UPROPERTY(Config, EditAnywhere, Category = "Offline Caching",
		Meta = (DisplayName = "Enable offline caching", ToolTip = "Enables persistent caching of envelopes to disk. When enabled, envelopes are stored in a cache directory and retained regardless of send success or failure. The cache is cleaned up on startup based on the limits configured below. Available on Windows, Linux and Xbox only. On Android and Apple caching is enabled by default."))
	bool EnableOfflineCaching;

	UPROPERTY(Config, EditAnywhere, Category = "Offline Caching",
		Meta = (DisplayName = "Max cached items", ToolTip = "Maximum number of items in the cache directory. On startup, oldest entries are removed until the count is within this limit. Set to 0 for no limit.",
			EditCondition = "EnableOfflineCaching", ClampMin = 0))
	int32 CacheMaxItems;

	UPROPERTY(Config, EditAnywhere, Category = "Offline Caching",
		Meta = (DisplayName = "Max cache size (bytes)", ToolTip = "Maximum total size in bytes for the cache directory. On startup, oldest entries are removed until the size is within this limit. Set to 0 for no limit.",
			EditCondition = "EnableOfflineCaching", ClampMin = 0))
	int32 CacheMaxSize;

	UPROPERTY(Config, EditAnywhere, Category = "Offline Caching",
		Meta = (DisplayName = "Max cache entry age (seconds)", ToolTip = "Maximum age in seconds for cache entries. On startup, entries exceeding this age are removed. Set to 0 for no limit.",
			EditCondition = "EnableOfflineCaching", ClampMin = 0))
	int32 CacheMaxAge;

	UPROPERTY(Config, EditAnywhere, AdvancedDisplay, Category = "Offline Caching",
		Meta = (DisplayName = "Sentry database location", ToolTip = "Location where Sentry stores its internal/temporary files.",
			SentryPlatforms = "Win64,Linux,Mac:Native,Consoles"))
	ESentryDatabaseLocation DatabaseLocation;

	UPROPERTY(Config, EditAnywhere, Category = "Session Replay",
		Meta = (DisplayName = "Enable session replay", ToolTip = "Captures a short gameplay video leading up to a crash and sends it to Sentry's Session Replay. On desktop platforms (Windows/Mac/Linux), requires the AVCodecsCore plugin plus a codec plugin matching the GPU vendor (NVCodecs for NVIDIA on Windows/Linux, AMFCodecs for AMD on Windows, VTCodecs on Mac) and rebuild after changing. On Xbox, development kits only. On Android, a 30s clip sampled at 1 frame/second.",
			SentryPlatforms = "!PS5,!Switch", SentryMinEngine = "5.4", SentryRequiresRebuild, SentryExperimental))
	bool EnableSessionReplay;

	UPROPERTY(Config, EditAnywhere, Category = "Session Replay",
		Meta = (DisplayName = "Replay duration (milliseconds)", ToolTip = "Requested duration of the retroactive replay window. On desktop platforms (Windows/Mac/Linux) this is the rolling clip length kept on disk for the crash replay; on Xbox the requested length of the OS-captured clip (which may be shorter if not enough frames are buffered). Ignored on Android, where the SDK determines the duration. Capped at 20 seconds: Sentry rejects replay videos larger than 10 MiB, and longer clips risk exceeding that limit.",
			EditCondition = "EnableSessionReplay", ClampMin = "1000", ClampMax = "20000"))
	uint32 SessionReplayDurationMs;

	UPROPERTY(Config, EditAnywhere, Category = "Session Replay",
		Meta = (DisplayName = "Record user input", ToolTip = "Records mouse and touch input so that the replay player shows it on top of the video: the mouse cursor with its clicks, and touches while they are held.",
			EditCondition = "EnableSessionReplay", SentryPlatforms = "Win64,Linux,Mac,IOS"))
	bool RecordSessionReplayInput;

	UPROPERTY(Config, EditAnywhere, Category = "Session Replay",
		Meta = (DisplayName = "Advanced recording options", ToolTip = "Low-level encoder/muxer tuning for the desktop (Windows/Mac/Linux) session-replay recorder. Defaults are sensible for most projects.",
			EditCondition = "EnableSessionReplay", AdvancedDisplay))
	FSentrySessionReplayOptions SessionReplayOptions;

	UPROPERTY(Config, EditAnywhere, Category = "Game State Capture",
		Meta = (DisplayName = "Attach game state", ToolTip = "Records a rolling window of game state (player and camera transforms, tracked actors, game state attributes, frame rate) and attaches it to crash events as a JSONL file.",
			SentryExperimental))
	bool AttachGameState;

	UPROPERTY(Config, EditAnywhere, Category = "Game State Capture",
		Meta = (DisplayName = "Capture options", EditCondition = "AttachGameState"))
	FSentryGameStateCaptureOptions GameStateOptions;

	UPROPERTY(Config, EditAnywhere, Category = "Debug Symbols",
		Meta = (DisplayName = "Upload debug symbols automatically", ToolTip = "Flag indicating whether to automatically upload debug symbols to Sentry when packaging the app."))
	bool UploadSymbolsAutomatically;

	UPROPERTY(EditAnywhere, Category = "Debug Symbols",
		Meta = (DisplayName = "Project name", ToolTip = "Name of the project for which debug symbols should be uploaded.", EditCondition = "UploadSymbolsAutomatically"))
	FString ProjectName;

	UPROPERTY(EditAnywhere, Category = "Debug Symbols",
		Meta = (DisplayName = "Organization name", ToolTip = "Name of the organization associated with the project.", EditCondition = "UploadSymbolsAutomatically"))
	FString OrgName;

	UPROPERTY(EditAnywhere, Category = "Debug Symbols",
		Meta = (DisplayName = "Authentication token", ToolTip = "Authentication token for performing actions against Sentry API.", EditCondition = "UploadSymbolsAutomatically"))
	FString AuthToken;

	UPROPERTY(Config, EditAnywhere, Category = "Debug Symbols",
		Meta = (DisplayName = "Upload sources", ToolTip = "Flag indicating whether to automatically scan the debug files for references to source code files and upload them if any.", EditCondition = "UploadSymbolsAutomatically"))
	bool IncludeSources;

	UPROPERTY(Config, EditAnywhere, Category = "Debug Symbols",
		Meta = (DisplayName = "Diagnostic level", ToolTip = "Logs verbosity level during symbol uploading.", EditCondition = "UploadSymbolsAutomatically"))
	ESentryCliLogLevel DiagnosticLevel;

	UPROPERTY(Config, EditAnywhere, Category = "Debug Symbols",
		Meta = (DisplayName = "Use legacy Sentry Gradle plugin", ToolTip = "Flag indicating whether to use legacy Sentry Gradle plugin for debug symbol upload. If enabled, the engine's Gradle version does not need to be bumped. This can be used as a fallback if the newer Gradle 7.5 causes compatibility issues with other third-party plugins.",
			EditCondition = "UploadSymbolsAutomatically", SentryPlatforms = "Android"))
	bool UseLegacyGradlePlugin;

	UPROPERTY(Config, EditAnywhere, Category = "Debug Symbols",
		Meta = (DisplayName = "Upload shader symbols after cook", ToolTip = "Flag indicating whether to upload the shader binaries exported by the cook (requires r.Shaders.Symbols=1) so that GPU crashes show the faulting shader's name and material.",
			SentryPlatforms = "Win64", SentryMinEngine = "5.5", SentryExperimental))
	bool UploadShaderSymbols;

	UPROPERTY(Config, EditAnywhere, Category = "Sentry Crash Reporter",
		Meta = (DisplayName = "Enable Sentry Crash Reporter",
			ToolTip = "When enabled, the Sentry Crash Reporter dialog is shown to the user after a crash, allowing them to review crash details and provide feedback before the report is submitted.",
			SentryPlatforms = "Win64,Linux,Mac:Native", SentryRequiresRebuild))
	bool EnableExternalCrashReporter;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sentry Crash Reporter",
		Meta = (DisplayName = "Sentry Crash Reporter appearance", ToolTip = "Customize the appearance of the Sentry Crash Reporter dialog.",
			EditCondition = "EnableExternalCrashReporter"))
	FSentryCrashReporterAppearance CrashReporterAppearance;

	UPROPERTY(Config, EditAnywhere, Category = "Unreal Crash Reporter",
		Meta = (DisplayName = "Unreal Crash Reporter endpoint", ToolTip = "Endpoint that Unreal Crash Reporter should use in order to upload crash data to Sentry."))
	FString CrashReporterUrl;

	UPROPERTY(Config, EditAnywhere, Category = "Unreal Crash Reporter",
		Meta = (DisplayName = "Allow Unreal Crash Reporter context propagation", ToolTip = "Flag indicating whether to automatically propagate additional data (e.g., tags, context) set via Sentry SDK interface to Unreal Crash Reporter.",
			SentryPlatforms = "Win64,Linux,Mac:Native"))
	bool EnableCrashReporterContextPropagation;

	UPROPERTY(Config, EditAnywhere, Category = "Unreal Crash Reporter",
		Meta = (DisplayName = "Include debug images", ToolTip = "Flag indicating whether to propagate the list of loaded modules to Unreal Crash Reporter. Skipped when the crash reporter runs out-of-process (e.g., in the editor).",
			EditCondition = "EnableCrashReporterContextPropagation", SentryPlatforms = "Win64,Linux,Mac:Native", SentryExperimental))
	bool EnableCrashReporterDebugImages;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	/**
	 * Gets the effective DSN based on current execution context.
	 *
	 * @return Editor DSN when running in the editor and one is set; otherwise, falls back to the default DSN.
	 * If neither is provided, the SDK will attempt to read it from the SENTRY_DSN environment variable.
	 */
	FString GetEffectiveDsn() const;

	/**
	 * Gets the effective environment based on current execution context.
	 *
	 * @return By default, the SDK uses the `Environment` value from the plugin settings if set.
	 * If not, the SDK will attempt to read it from SENTRY_ENVIRONMENT environment variable.
	 * If that is also not set, the environment is automatically derived from the current build configuration.
	 */
	FString GetEffectiveEnvironment() const;

	/**
	 * Gets the environment from the application's build configuration.
	 *
	 * @return Environment string based on build configuration (`Shipping` maps to `Release`, others map directly).
	 */
	FString GetEnvironmentFromBuildConfig() const;

	/**
	 * Gets the effective release name based on current execution context.
	 *
	 * @return By default, the SDK uses the `Release` value from the plugin settings if `OverrideReleaseName` flag is set.
	 * If not, the SDK will attempt to read it from SENTRY_RELEASE environment variable.
	 * If that is also not set, the release name is automatically derived from the current project name and version.
	 */
	FString GetEffectiveRelease() const;

	/**
	 * Gets the release name from the project settings.
	 *
	 * @return Release name derived from the current project name and version to match the format `<ProjectName>@<Version>`.
	 */
	FString GetReleaseFromProjectSettings() const;

	/**
	 * Checks whether the native crash backend is used on the current platform.
	 *
	 * @return True if `CrashBackend` resolves to the native backend on the current platform (`Auto` uses Cocoa on macOS), false otherwise.
	 */
	bool IsNativeBackendEnabled() const;

	bool IsDirty() const;
	void ClearDirtyFlag();

private:
	void LoadDebugSymbolsProperties();

#if WITH_EDITOR
	void ReplaceDuplicateCrashReporterView(int32 Index);
#endif

	bool bIsDirty;
};
