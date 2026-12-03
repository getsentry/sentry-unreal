// Copyright (c) 2025 Sentry. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "SentryDataTypes.h"
#include "SentryTransactionOptions.h"
#include "SentryVariant.h"

#include "Utils/SentryCallbackHandlers.h"

class ISentryAttachment;
class ISentryBreadcrumb;
class ISentryEvent;
class ISentryFeedback;
class ISentryUser;
class ISentryTransaction;
class ISentryTransactionContext;
class ISentryId;
class ISentryScope;

class USentrySettings;

DECLARE_DELEGATE_OneParam(FSentryScopeDelegate, TSharedPtr<ISentryScope>);

/** App lifecycle events that suspend native hang tracking */
enum class ESentryHangTrackingSuspendPolicy : uint8
{
	None,
	Background,
	BackgroundAndDeactivation
};

class ISentrySubsystem
{
public:
	virtual ~ISentrySubsystem() = default;

	/** Methods that map directly to the platform's Sentry SDK API */
	virtual void InitWithSettings(const USentrySettings* settings, const FSentryCallbackHandlers& callbackHandlers) = 0;
	virtual void Close() = 0;
	virtual bool IsEnabled() = 0;
	virtual bool IsCrashing() const = 0;
	virtual ESentryCrashedLastRun IsCrashedLastRun() = 0;
	virtual void AddBreadcrumb(TSharedPtr<ISentryBreadcrumb> breadcrumb) = 0;
	virtual void AddBreadcrumbWithParams(const FString& Message, const FString& Category, const FString& Type, const TMap<FString, FSentryVariant>& Data, ESentryLevel Level) = 0;
	virtual void AddLog(const FString& Message, ESentryLevel Level, const TMap<FString, FSentryVariant>& Attributes) = 0;
	virtual void AddCount(const FString& Key, int32 Value, const TMap<FString, FSentryVariant>& Attributes) = 0;
	virtual void AddDistribution(const FString& Key, float Value, const FString& Unit, const TMap<FString, FSentryVariant>& Attributes) = 0;
	virtual void AddGauge(const FString& Key, float Value, const FString& Unit, const TMap<FString, FSentryVariant>& Attributes) = 0;
	virtual void ClearBreadcrumbs() = 0;
	virtual void AddAttachment(TSharedPtr<ISentryAttachment> attachment) = 0;
	virtual void RemoveAttachment(TSharedPtr<ISentryAttachment> attachment) = 0;
	virtual void ClearAttachments() = 0;
	virtual TSharedPtr<ISentryId> CaptureMessage(const FString& message, ESentryLevel level) = 0;
	virtual TSharedPtr<ISentryId> CaptureMessageWithScope(const FString& message, ESentryLevel level, const FSentryScopeDelegate& onConfigureScope) = 0;
	virtual TSharedPtr<ISentryId> CaptureEvent(TSharedPtr<ISentryEvent> event) = 0;
	virtual TSharedPtr<ISentryId> CaptureEventWithScope(TSharedPtr<ISentryEvent> event, const FSentryScopeDelegate& onConfigureScope) = 0;
	virtual TSharedPtr<ISentryId> CaptureEnsure(const FString& type, const FString& message) = 0;
	virtual TSharedPtr<ISentryId> CaptureHang(uint32 HungThreadId) = 0;
	virtual void CaptureFeedback(TSharedPtr<ISentryFeedback> feedback) = 0;
	virtual void CaptureFeedbackWithScope(TSharedPtr<ISentryFeedback> feedback, const FSentryScopeDelegate& onConfigureScope) = 0;
	virtual void SetUser(TSharedPtr<ISentryUser> user) = 0;
	virtual void RemoveUser() = 0;
	virtual void SetContext(const FString& key, const TMap<FString, FSentryVariant>& values) = 0;
	virtual void UpdateContext(const FString& key, const TMap<FString, FSentryVariant>& values) = 0;
	virtual void SetTag(const FString& key, const FString& value) = 0;
	virtual void SetTags(const TMap<FString, FString>& tags) = 0;
	virtual void RemoveTag(const FString& key) = 0;
	virtual void SetAttribute(const FString& key, const FSentryVariant& value) = 0;
	virtual void RemoveAttribute(const FString& key) = 0;
	virtual void SetLevel(ESentryLevel level) = 0;
	virtual void SetRelease(const FString& release) = 0;
	virtual void SetEnvironment(const FString& environment) = 0;
	virtual void StartSession() = 0;
	virtual void EndSession() = 0;
	virtual void GiveUserConsent() = 0;
	virtual void RevokeUserConsent() = 0;
	virtual EUserConsent GetUserConsent() const = 0;
	virtual bool IsUserConsentRequired() const = 0;
	virtual TSharedPtr<ISentryTransaction> StartTransaction(const FString& name, const FString& operation, bool bindToScope) = 0;
	virtual TSharedPtr<ISentryTransaction> StartTransactionWithContext(TSharedPtr<ISentryTransactionContext> context, bool bindToScope) = 0;
	virtual TSharedPtr<ISentryTransaction> StartTransactionWithContextAndTimestamp(TSharedPtr<ISentryTransactionContext> context, int64 timestamp, bool bindToScope) = 0;
	virtual TSharedPtr<ISentryTransaction> StartTransactionWithContextAndOptions(TSharedPtr<ISentryTransactionContext> context, const FSentryTransactionOptions& options) = 0;
	virtual TSharedPtr<ISentryTransactionContext> ContinueTrace(const FString& sentryTrace, const TArray<FString>& baggageHeaders) = 0;

	/** Unreal-specific methods that are not part of the platform's Sentry SDK API */
	virtual void HandleAssert() = 0;
	virtual bool IsHangTrackingSupported() const = 0;
	virtual bool IsNativeHangTrackingEnabled() const = 0;
	virtual void PauseHangTracking() = 0;
	virtual void HangTrackingHeartbeat() = 0;
	virtual ESentryHangTrackingSuspendPolicy GetHangTrackingSuspendPolicy() const = 0;
	virtual FString GetDeviceType() const = 0;
	virtual FString GetSessionReplayDirectory() const = 0;
	virtual FString GetGameStateFilePath() const = 0;
};