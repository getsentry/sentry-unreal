// Copyright (c) 2025 Sentry. All Rights Reserved.

#pragma once

#include "Convenience/GenericPlatformSentryInclude.h"
#include "GenericPlatform/GenericPlatformCrashContext.h"
#include "HAL/ThreadSafeBool.h"
#include "UObject/StrongObjectPtr.h"

#include "Interface/SentrySubsystemInterface.h"

class FGenericPlatformSentryAttachment;
class FSentryViewHierarchy;
class FGenericPlatformSentryScope;
class FGenericPlatformSentryCrashReporter;
class ISentryHint;
class USentryEvent;
class USentryHint;
class USentryBeforeSendFeedbackHandler;

#if USE_SENTRY_NATIVE

class FGenericPlatformSentrySubsystem : public ISentrySubsystem
{
public:
	FGenericPlatformSentrySubsystem();

	virtual void InitWithSettings(const USentrySettings* settings, const FSentryCallbackHandlers& callbackHandlers) override;
	virtual void Close() override;
	virtual bool IsEnabled() override;
	virtual bool IsCrashing() const override;
	virtual ESentryCrashedLastRun IsCrashedLastRun() override;
	virtual void AddBreadcrumb(TSharedPtr<ISentryBreadcrumb> breadcrumb) override;
	virtual void AddBreadcrumbWithParams(const FString& Message, const FString& Category, const FString& Type, const TMap<FString, FSentryVariant>& Data, ESentryLevel Level) override;
	virtual void AddLog(const FString& Message, ESentryLevel Level, const TMap<FString, FSentryVariant>& Attributes) override;
	virtual void AddCount(const FString& Key, int32 Value, const TMap<FString, FSentryVariant>& Attributes) override;
	virtual void AddDistribution(const FString& Key, float Value, const FString& Unit, const TMap<FString, FSentryVariant>& Attributes) override;
	virtual void AddGauge(const FString& Key, float Value, const FString& Unit, const TMap<FString, FSentryVariant>& Attributes) override;
	virtual void ClearBreadcrumbs() override;
	virtual void AddAttachment(TSharedPtr<ISentryAttachment> attachment) override;
	virtual void RemoveAttachment(TSharedPtr<ISentryAttachment> attachment) override;
	virtual void ClearAttachments() override;
	virtual TSharedPtr<ISentryId> CaptureMessage(const FString& message, ESentryLevel level) override;
	virtual TSharedPtr<ISentryId> CaptureMessageWithScope(const FString& message, ESentryLevel level, const FSentryScopeDelegate& onConfigureScope) override;
	virtual TSharedPtr<ISentryId> CaptureEvent(TSharedPtr<ISentryEvent> event) override;
	virtual TSharedPtr<ISentryId> CaptureEventWithScope(TSharedPtr<ISentryEvent> event, const FSentryScopeDelegate& onScopeConfigure) override;
	virtual TSharedPtr<ISentryId> CaptureEnsure(const FString& type, const FString& message) override;
	virtual TSharedPtr<ISentryId> CaptureHang(uint32 HungThreadId) override;
	virtual void CaptureFeedback(TSharedPtr<ISentryFeedback> feedback) override;
	virtual void CaptureFeedbackWithScope(TSharedPtr<ISentryFeedback> feedback, const FSentryScopeDelegate& onConfigureScope) override;
	virtual void SetUser(TSharedPtr<ISentryUser> user) override;
	virtual void RemoveUser() override;
	virtual void SetContext(const FString& key, const TMap<FString, FSentryVariant>& values) override;
	virtual void UpdateContext(const FString& key, const TMap<FString, FSentryVariant>& values) override;
	virtual void SetTag(const FString& key, const FString& value) override;
	virtual void SetTags(const TMap<FString, FString>& tags) override;
	virtual void RemoveTag(const FString& key) override;
	virtual void SetAttribute(const FString& key, const FSentryVariant& value) override;
	virtual void RemoveAttribute(const FString& key) override;
	virtual void SetLevel(ESentryLevel level) override;
	virtual void SetRelease(const FString& release) override;
	virtual void SetEnvironment(const FString& environment) override;
	virtual void StartSession() override;
	virtual void EndSession() override;
	virtual void GiveUserConsent() override;
	virtual void RevokeUserConsent() override;
	virtual EUserConsent GetUserConsent() const override;
	virtual bool IsUserConsentRequired() const override;
	virtual TSharedPtr<ISentryTransaction> StartTransaction(const FString& name, const FString& operation, bool bindToScope) override;
	virtual TSharedPtr<ISentryTransaction> StartTransactionWithContext(TSharedPtr<ISentryTransactionContext> context, bool bindToScope) override;
	virtual TSharedPtr<ISentryTransaction> StartTransactionWithContextAndTimestamp(TSharedPtr<ISentryTransactionContext> context, int64 timestamp, bool bindToScope) override;
	virtual TSharedPtr<ISentryTransaction> StartTransactionWithContextAndOptions(TSharedPtr<ISentryTransactionContext> context, const FSentryTransactionOptions& options) override;
	virtual TSharedPtr<ISentryTransactionContext> ContinueTrace(const FString& sentryTrace, const TArray<FString>& baggageHeaders) override;

	virtual void HandleAssert(const FString& Message) override;
	virtual bool IsHangTrackingSupported() const override { return false; }
	virtual bool IsNativeHangTrackingEnabled() const override { return bNativeHangTracking; }
	virtual void PauseHangTracking() override;
	virtual void HangTrackingHeartbeat() override;
	virtual ESentryHangTrackingSuspendPolicy GetHangTrackingSuspendPolicy() const override;
	virtual FString GetDeviceType() const override { return TEXT("Desktop"); }
	virtual FString GetSessionReplayDirectory() const override;
	virtual FString GetGameStateFilePath() const override;

	USentryBeforeSendHandler* GetBeforeSendHandler() const;
	USentryBeforeSendFeedbackHandler* GetBeforeSendFeedbackHandler() const;
	USentryBeforeBreadcrumbHandler* GetBeforeBreadcrumbHandler() const;
	USentryBeforeLogHandler* GetBeforeLogHandler() const;
	USentryBeforeMetricHandler* GetBeforeMetricHandler() const;
	USentryTraceSampler* GetTraceSampler() const;

	FString TryCaptureScreenshot() const;
	FString TryCaptureGpuDump() const;

	TArray<FString> GetSessionGpuShaderDebugInfoPaths() const;

	void AddGpuDumpAttachments(ISentryHint& Hint) const;

	void CaptureGpuCrashEvent();

protected:
	virtual void ConfigureHandlerPath(sentry_options_t* Options) {}
	virtual void ConfigureDatabasePath(sentry_options_t* Options) {}
	virtual void ConfigureCertsPath(sentry_options_t* Options) {}
	virtual void ConfigureLogFileAttachment(sentry_options_t* Options) {}
	virtual void ConfigureNetworkConnectFunc(sentry_options_t* Options) {}
	virtual void ConfigureStackCaptureStrategy(sentry_options_t* Options) {}
	virtual void ConfigureCrashReporterPath(sentry_options_t* Options) {}
	virtual void ConfigureScreenshotCapturing(sentry_options_t* Options) {}
	virtual void ConfigureSessionReplayCapturing(sentry_options_t* Options) {}

	void ConfigureCrashReporterAppearance(const USentrySettings* Settings);

	FString GetHandlerPath() const;
	FString GetDatabasePath() const;
	FString GetScreenshotPath() const;
	FString GetCrashReporterPath() const;
	FString GetCrashReporterLogoPath() const;
	virtual FString GetHandlerExecutableName() const { return TEXT("invalid"); }
	virtual FString GetCrashReporterExecutableName() const { return TEXT("invalid"); }

	virtual sentry_value_t OnBeforeSend(sentry_value_t event, sentry_hint_t* hint, void* closure, bool isCrash);
	virtual sentry_value_t OnBeforeSendFeedback(sentry_value_t event, sentry_hint_t* hint, void* closure);
	virtual sentry_value_t OnBeforeBreadcrumb(sentry_value_t breadcrumb, void* closure);
	virtual sentry_value_t OnBeforeLog(sentry_value_t log, void* closure);
	virtual sentry_value_t OnBeforeMetric(sentry_value_t metric, void* closure);
	virtual sentry_value_t OnCrash(const sentry_ucontext_t* uctx, sentry_value_t event, sentry_hint_t* hint, void* closure);
	virtual double OnTraceSampling(const sentry_transaction_context_t* transaction_ctx, sentry_value_t custom_sampling_ctx, const int* parent_sampled);

	virtual bool IsScreenshotSupported() const;
	virtual bool IsOutOfProcessScreenshotEnabled() const { return false; }

	virtual ECrashContextType ResolveCrashType() const;

	virtual void AddCrashMemoryContext(sentry_value_t event) {}

	void InitCrashReporter(const USentrySettings* Settings);

	virtual void AddFileAttachment(TSharedPtr<ISentryAttachment> attachment);
	virtual void AddByteAttachment(TSharedPtr<ISentryAttachment> attachment);

	void SetEventCrashType(sentry_value_t event, ECrashContextType crashType);
	void SetEventTag(sentry_value_t event, const char* key, const char* value);
	void SetEventContextValue(sentry_value_t event, const char* context, const char* key, sentry_value_t value);

	virtual void AttachStackTrace(sentry_value_t target);

	bool bUseNativeBackend;
	bool bCrashHandlerMissing;

	TArray<TSharedPtr<FGenericPlatformSentryAttachment>> attachments;

private:
	/**
	 * Static wrappers that are passed to the Sentry library.
	 */
	static sentry_value_t HandleBeforeSend(sentry_value_t event, sentry_hint_t* hint, void* closure);
	static sentry_value_t HandleBeforeSendFeedback(sentry_value_t event, sentry_hint_t* hint, void* closure);
	static sentry_value_t HandleBeforeBreadcrumb(sentry_value_t breadcrumb, void* closure);
	static sentry_value_t HandleBeforeLog(sentry_value_t log, void* closure);
	static sentry_value_t HandleBeforeMetric(sentry_value_t metric, void* closure);
	static sentry_value_t HandleOnCrash(const sentry_ucontext_t* uctx, sentry_value_t event, sentry_hint_t* hint, void* closure);
	static double HandleTraceSampling(const sentry_transaction_context_t* transaction_ctx, sentry_value_t custom_sampling_ctx, const int* parent_sampled, void* closure);

	USentryBeforeSendHandler* beforeSend;
	USentryBeforeSendFeedbackHandler* beforeSendFeedback;
	USentryBeforeBreadcrumbHandler* beforeBreadcrumb;
	USentryBeforeLogHandler* beforeLog;
	USentryBeforeMetricHandler* beforeMetric;
	USentryTraceSampler* sampler;

	TSharedPtr<FGenericPlatformSentryCrashReporter> crashReporter;

	TSharedPtr<FGenericPlatformSentryAttachment> gameStateAttachment;
	TSharedPtr<FSentryViewHierarchy> ViewHierarchy;

	bool isEnabled;

	bool isStackTraceEnabled;
	bool isPiiAttachmentEnabled;
	bool isScreenshotAttachmentEnabled;
	bool isSessionReplayAttachmentEnabled;
	bool isGpuDumpAttachmentEnabled;
	bool isGpuCrashSplitEnabled;

	bool bNativeHangTracking;

	FDateTime initTimestamp;

	FString databaseParentPath;

	TStrongObjectPtr<USentryEvent> PooledCrashEvent;
	TStrongObjectPtr<USentryHint> PooledCrashHint;

	FThreadSafeBool bIsCrashing;

	TArray<ANSICHAR> AssertMessage;
	FThreadSafeBool bAssertMessageSet;
};

#endif
