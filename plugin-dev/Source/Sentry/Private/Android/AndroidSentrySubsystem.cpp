// Copyright (c) 2025 Sentry. All Rights Reserved.

#include "AndroidSentrySubsystem.h"

#include "AndroidSentryAttachment.h"
#include "AndroidSentryBreadcrumb.h"
#include "AndroidSentryEvent.h"
#include "AndroidSentryFeedback.h"
#include "AndroidSentryHint.h"
#include "AndroidSentryId.h"
#include "AndroidSentryTransaction.h"
#include "AndroidSentryTransactionContext.h"
#include "AndroidSentryTransactionOptions.h"
#include "AndroidSentryUser.h"

#include "SentryBeforeSendHandler.h"
#include "SentryDefines.h"
#include "SentryTraceSampler.h"

#include "SentrySettings.h"

#include "Callbacks/AndroidSentryScopeCallback.h"

#include "Infrastructure/AndroidSentryConverters.h"
#include "Infrastructure/AndroidSentryJavaClasses.h"

#include "Utils/SentryFileUtils.h"

#include "Dom/JsonObject.h"
#include "GenericPlatform/GenericPlatformCrashContext.h"
#include "HAL/FileManager.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDeviceError.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Utils/SentryScreenshotUtils.h"

#include <android/set_abort_message.h>
#include <dlfcn.h>

FAndroidSentrySubsystem::FAndroidSentrySubsystem()
{
	SentryJavaClasses::InitJavaClassRefsCache();
}

FAndroidSentrySubsystem::~FAndroidSentrySubsystem()
{
	SentryJavaClasses::ClearJavaClassRefsCache();
}

void FAndroidSentrySubsystem::InitWithSettings(const USentrySettings* settings, const FSentryCallbackHandlers& callbackHandlers)
{
	USentryBeforeSendHandler* beforeSendHandler = callbackHandlers.BeforeSendHandler;
	USentryBeforeSendFeedbackHandler* beforeSendFeedbackHandler = callbackHandlers.BeforeSendFeedbackHandler;
	USentryBeforeBreadcrumbHandler* beforeBreadcrumbHandler = callbackHandlers.BeforeBreadcrumbHandler;
	USentryBeforeLogHandler* beforeLogHandler = callbackHandlers.BeforeLogHandler;
	USentryBeforeMetricHandler* beforeMetricHandler = callbackHandlers.BeforeMetricHandler;
	USentryTraceSampler* traceSampler = callbackHandlers.TraceSampler;

	isScreenshotAttachmentEnabled = settings->AttachScreenshot;

	if (settings->AttachGameState && !isGameStateBackedUp)
	{
		// Crashes are sent on the next launch, so keep the previous run's game state before it gets overwritten.
		// Re-initializing the SDK in the same process must not replace it.
		SentryFileUtils::BackupGameState();
		isGameStateBackedUp = true;
	}

	bNdkAppHangTracking = settings->EnableHangTracking && settings->UseNativeHangTracking;
	bNdkEnabled = settings->AndroidNativeCrashSource != ESentryAndroidNativeCrashSource::TombstoneOnly;

	TSharedPtr<FJsonObject> SettingsJson = MakeShareable(new FJsonObject);
	SettingsJson->SetStringField(TEXT("dsn"), settings->Dsn);
	SettingsJson->SetStringField(TEXT("release"), settings->GetEffectiveRelease());
	SettingsJson->SetStringField(TEXT("environment"), settings->GetEffectiveEnvironment());
	SettingsJson->SetStringField(TEXT("dist"), settings->Dist);
	SettingsJson->SetBoolField(TEXT("autoSessionTracking"), settings->EnableAutoSessionTracking);
	SettingsJson->SetNumberField(TEXT("sessionTimeout"), settings->SessionTimeout);
	SettingsJson->SetBoolField(TEXT("enableStackTrace"), settings->AttachStacktrace);
	SettingsJson->SetBoolField(TEXT("debug"), settings->Debug);
	SettingsJson->SetStringField(TEXT("debugLevel"), StaticEnum<ESentryLevel>()->GetNameStringByValue(static_cast<int64>(settings->DebugLevel)).ToUpper());
	SettingsJson->SetNumberField(TEXT("sampleRate"), settings->SampleRate);
	SettingsJson->SetNumberField(TEXT("maxBreadcrumbs"), settings->MaxBreadcrumbs);
	SettingsJson->SetNumberField(TEXT("shutdownTimeout"), settings->ShutdownTimeout);
	SettingsJson->SetBoolField(TEXT("attachScreenshot"), settings->AttachScreenshot);
	SettingsJson->SetBoolField(TEXT("attachSessionReplay"), settings->EnableSessionReplay);
	SettingsJson->SetBoolField(TEXT("attachGameState"), settings->AttachGameState);
	SettingsJson->SetArrayField(TEXT("inAppInclude"), FAndroidSentryConverters::StrinArrayToJsonArray(settings->InAppInclude));
	SettingsJson->SetArrayField(TEXT("inAppExclude"), FAndroidSentryConverters::StrinArrayToJsonArray(settings->InAppExclude));
	SettingsJson->SetBoolField(TEXT("sendDefaultPii"), settings->SendDefaultPii);
	SettingsJson->SetBoolField(TEXT("enableAnrTracking"), settings->EnableAppNotRespondingTracking);
	SettingsJson->SetNumberField(TEXT("anrTimeoutMillis"), settings->AppNotRespondingTimeout * 1000.0f);
	SettingsJson->SetBoolField(TEXT("enableNdkAppHangTracking"), bNdkAppHangTracking);
	SettingsJson->SetNumberField(TEXT("ndkAppHangTimeoutMillis"), settings->HangTimeoutDuration * 1000.0f);
	SettingsJson->SetBoolField(TEXT("enableNdk"), bNdkEnabled);
	SettingsJson->SetBoolField(TEXT("enableTombstone"),
		settings->AndroidNativeCrashSource == ESentryAndroidNativeCrashSource::TombstoneOnly || settings->AndroidNativeCrashSource == ESentryAndroidNativeCrashSource::TombstoneMergedWithNdk);
	SettingsJson->SetBoolField(TEXT("enableAutoLogAttachment"), settings->AttachGameLog);
	SettingsJson->SetBoolField(TEXT("enableStructuredLogging"), true);
	SettingsJson->SetBoolField(TEXT("enableMetrics"), true);
	SettingsJson->SetStringField(TEXT("deviceType"), GetDeviceType());
	if (settings->EnableOfflineCaching)
	{
		// sentry-java treats 0 as an empty cache, while the setting uses 0 for no limit
		SettingsJson->SetNumberField(TEXT("maxCacheItems"), settings->CacheMaxItems > 0 ? settings->CacheMaxItems : MAX_int32);
	}
	if (settings->UseProxy && !settings->ProxyUrl.IsEmpty())
	{
		SettingsJson->SetStringField(TEXT("proxy"), settings->ProxyUrl);
	}
	if (settings->EnableTracing && settings->SamplingType == ESentryTracesSamplingType::UniformSampleRate)
	{
		SettingsJson->SetNumberField(TEXT("tracesSampleRate"), settings->TracesSampleRate);
	}
	if (settings->EnableTracing && settings->SamplingType == ESentryTracesSamplingType::TracesSampler && traceSampler != nullptr)
	{
		SettingsJson->SetNumberField(TEXT("tracesSampler"), (jlong)traceSampler);
	}
	if (beforeBreadcrumbHandler != nullptr)
	{
		SettingsJson->SetNumberField(TEXT("beforeBreadcrumb"), (jlong)beforeBreadcrumbHandler);
	}
	if (beforeSendHandler != nullptr)
	{
		SettingsJson->SetNumberField(TEXT("beforeSendHandler"), (jlong)beforeSendHandler);
	}
	if (beforeSendFeedbackHandler != nullptr)
	{
		SettingsJson->SetNumberField(TEXT("beforeSendFeedbackHandler"), (jlong)beforeSendFeedbackHandler);
	}
	if (beforeLogHandler != nullptr)
	{
		SettingsJson->SetNumberField(TEXT("beforeLogHandler"), (jlong)beforeLogHandler);
	}
	if (beforeMetricHandler != nullptr)
	{
		SettingsJson->SetNumberField(TEXT("beforeMetricHandler"), (jlong)beforeMetricHandler);
	}

	FString SettingsJsonStr;
	TSharedRef<TJsonWriter<>> JsonWriter = TJsonWriterFactory<>::Create(&SettingsJsonStr);
	FJsonSerializer::Serialize(SettingsJson.ToSharedRef(), JsonWriter);

	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "init", "(Landroid/app/Activity;Ljava/lang/String;)V",
		FJavaWrapper::GameActivityThis, *FSentryJavaObjectWrapper::GetJString(SettingsJsonStr));

	if (IsEnabled() && isScreenshotAttachmentEnabled)
	{
		OnHandleSystemErrorDelegateHandle = FCoreDelegates::OnHandleSystemError.AddLambda([this]()
		{
			TryCaptureScreenshot();
		});
	}
}

void FAndroidSentrySubsystem::Close()
{
	if (OnHandleSystemErrorDelegateHandle.IsValid())
	{
		FCoreDelegates::OnHandleSystemError.Remove(OnHandleSystemErrorDelegateHandle);
		OnHandleSystemErrorDelegateHandle.Reset();
	}

	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::Sentry, "close", "()V");
}

bool FAndroidSentrySubsystem::IsEnabled()
{
	return FSentryJavaObjectWrapper::CallStaticMethod<bool>(SentryJavaClasses::Sentry, "isEnabled", "()Z");
}

ESentryCrashedLastRun FAndroidSentrySubsystem::IsCrashedLastRun()
{
	ESentryCrashedLastRun unrealIsCrashed = ESentryCrashedLastRun::NotEvaluated;

	switch (FSentryJavaObjectWrapper::CallStaticMethod<int>(SentryJavaClasses::SentryBridgeJava, "isCrashedLastRun", "()I"))
	{
	case -1:
		unrealIsCrashed = ESentryCrashedLastRun::NotEvaluated;
		break;
	case 0:
		unrealIsCrashed = ESentryCrashedLastRun::NotCrashed;
		break;
	case 1:
		unrealIsCrashed = ESentryCrashedLastRun::Crashed;
		break;
	default:
		UE_LOG(LogSentrySdk, Warning, TEXT("Unknown IsCrashedLastRun result. NotEvaluated will be returned."));
	}

	return unrealIsCrashed;
}

void FAndroidSentrySubsystem::AddBreadcrumb(TSharedPtr<ISentryBreadcrumb> breadcrumb)
{
	TSharedPtr<FAndroidSentryBreadcrumb> breadcrumbAndroid = StaticCastSharedPtr<FAndroidSentryBreadcrumb>(breadcrumb);

	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::Sentry, "addBreadcrumb", "(Lio/sentry/Breadcrumb;)V",
		breadcrumbAndroid->GetJObject());
}

void FAndroidSentrySubsystem::AddBreadcrumbWithParams(const FString& Message, const FString& Category, const FString& Type, const TMap<FString, FSentryVariant>& Data, ESentryLevel Level)
{
	TSharedPtr<FAndroidSentryBreadcrumb> breadcrumbAndroid = MakeShareable(new FAndroidSentryBreadcrumb());
	breadcrumbAndroid->SetMessage(Message);
	breadcrumbAndroid->SetCategory(Category);
	breadcrumbAndroid->SetType(Type);
	breadcrumbAndroid->SetData(Data);
	breadcrumbAndroid->SetLevel(Level);

	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::Sentry, "addBreadcrumb", "(Lio/sentry/Breadcrumb;)V",
		breadcrumbAndroid->GetJObject());
}

void FAndroidSentrySubsystem::AddLog(const FString& Message, ESentryLogLevel Level, const TMap<FString, FSentryVariant>& Attributes)
{
	TSharedPtr<FSentryJavaObjectWrapper> attributesMap = FAndroidSentryConverters::VariantMapToNative(Attributes);

	switch (Level)
	{
	case ESentryLogLevel::Fatal:
		FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "addLogFatal", "(Ljava/lang/String;Ljava/util/HashMap;)V",
			*FSentryJavaObjectWrapper::GetJString(Message), attributesMap->GetJObject());
		break;
	case ESentryLogLevel::Error:
		FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "addLogError", "(Ljava/lang/String;Ljava/util/HashMap;)V",
			*FSentryJavaObjectWrapper::GetJString(Message), attributesMap->GetJObject());
		break;
	case ESentryLogLevel::Warning:
		FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "addLogWarn", "(Ljava/lang/String;Ljava/util/HashMap;)V",
			*FSentryJavaObjectWrapper::GetJString(Message), attributesMap->GetJObject());
		break;
	case ESentryLogLevel::Info:
		FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "addLogInfo", "(Ljava/lang/String;Ljava/util/HashMap;)V",
			*FSentryJavaObjectWrapper::GetJString(Message), attributesMap->GetJObject());
		break;
	case ESentryLogLevel::Trace:
		FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "addLogTrace", "(Ljava/lang/String;Ljava/util/HashMap;)V",
			*FSentryJavaObjectWrapper::GetJString(Message), attributesMap->GetJObject());
		break;
	case ESentryLogLevel::Debug:
	default:
		FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "addLogDebug", "(Ljava/lang/String;Ljava/util/HashMap;)V",
			*FSentryJavaObjectWrapper::GetJString(Message), attributesMap->GetJObject());
		break;
	}
}

void FAndroidSentrySubsystem::AddCount(const FString& Key, int32 Value, const TMap<FString, FSentryVariant>& Attributes)
{
	TSharedPtr<FSentryJavaObjectWrapper> attributesMap = FAndroidSentryConverters::VariantMapToNative(Attributes);
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "metricCount", "(Ljava/lang/String;DLjava/util/HashMap;)V",
		*FSentryJavaObjectWrapper::GetJString(Key), static_cast<double>(Value), attributesMap->GetJObject());
}

void FAndroidSentrySubsystem::AddDistribution(const FString& Key, float Value, const FString& Unit, const TMap<FString, FSentryVariant>& Attributes)
{
	TSharedPtr<FSentryJavaObjectWrapper> attributesMap = FAndroidSentryConverters::VariantMapToNative(Attributes);
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "metricDistribution", "(Ljava/lang/String;DLjava/lang/String;Ljava/util/HashMap;)V",
		*FSentryJavaObjectWrapper::GetJString(Key), static_cast<double>(Value), *FSentryJavaObjectWrapper::GetJString(Unit), attributesMap->GetJObject());
}

void FAndroidSentrySubsystem::AddGauge(const FString& Key, float Value, const FString& Unit, const TMap<FString, FSentryVariant>& Attributes)
{
	TSharedPtr<FSentryJavaObjectWrapper> attributesMap = FAndroidSentryConverters::VariantMapToNative(Attributes);
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "metricGauge", "(Ljava/lang/String;DLjava/lang/String;Ljava/util/HashMap;)V",
		*FSentryJavaObjectWrapper::GetJString(Key), static_cast<double>(Value), *FSentryJavaObjectWrapper::GetJString(Unit), attributesMap->GetJObject());
}

void FAndroidSentrySubsystem::ClearBreadcrumbs()
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::Sentry, "clearBreadcrumbs", "()V");
}

void FAndroidSentrySubsystem::AddAttachment(TSharedPtr<ISentryAttachment> attachment)
{
	TSharedPtr<FAndroidSentryAttachment> attachmentAndroid = StaticCastSharedPtr<FAndroidSentryAttachment>(attachment);

	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "addAttachment", "(Lio/sentry/Attachment;)V",
		attachmentAndroid->GetJObject());
}

void FAndroidSentrySubsystem::RemoveAttachment(TSharedPtr<ISentryAttachment> attachment)
{
	TSharedPtr<FAndroidSentryAttachment> attachmentAndroid = StaticCastSharedPtr<FAndroidSentryAttachment>(attachment);

	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "removeAttachment", "(Lio/sentry/Attachment;)V",
		attachmentAndroid->GetJObject());
}

void FAndroidSentrySubsystem::ClearAttachments()
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "clearAttachments", "()V");
}

TSharedPtr<ISentryId> FAndroidSentrySubsystem::CaptureMessage(const FString& message, ESentryLevel level)
{
	auto id = FSentryJavaObjectWrapper::CallStaticObjectMethod<jobject>(SentryJavaClasses::Sentry, "captureMessage", "(Ljava/lang/String;Lio/sentry/SentryLevel;)Lio/sentry/protocol/SentryId;",
		*FSentryJavaObjectWrapper::GetJString(message), FAndroidSentryConverters::SentryLevelToNative(level)->GetJObject());

	return MakeShareable(new FAndroidSentryId(*id));
}

TSharedPtr<ISentryId> FAndroidSentrySubsystem::CaptureMessageWithScope(const FString& message, ESentryLevel level, const FSentryScopeDelegate& onConfigureScope)
{
	int64 scopeCallbackId = AndroidSentryScopeCallback::SaveDelegate(onConfigureScope);

	auto id = FSentryJavaObjectWrapper::CallStaticObjectMethod<jobject>(SentryJavaClasses::SentryBridgeJava, "captureMessageWithScope", "(Ljava/lang/String;Lio/sentry/SentryLevel;J)Lio/sentry/protocol/SentryId;",
		*FSentryJavaObjectWrapper::GetJString(message), FAndroidSentryConverters::SentryLevelToNative(level)->GetJObject(), scopeCallbackId);

	return MakeShareable(new FAndroidSentryId(*id));
}

TSharedPtr<ISentryId> FAndroidSentrySubsystem::CaptureEvent(TSharedPtr<ISentryEvent> event)
{
	TSharedPtr<FAndroidSentryEvent> eventAndroid = StaticCastSharedPtr<FAndroidSentryEvent>(event);

	auto id = FSentryJavaObjectWrapper::CallStaticObjectMethod<jobject>(SentryJavaClasses::Sentry, "captureEvent", "(Lio/sentry/SentryEvent;)Lio/sentry/protocol/SentryId;",
		eventAndroid->GetJObject());

	return MakeShareable(new FAndroidSentryId(*id));
}

TSharedPtr<ISentryId> FAndroidSentrySubsystem::CaptureEventWithScope(TSharedPtr<ISentryEvent> event, const FSentryScopeDelegate& onConfigureScope)
{
	TSharedPtr<FAndroidSentryEvent> eventAndroid = StaticCastSharedPtr<FAndroidSentryEvent>(event);

	int64 scopeCallbackId = AndroidSentryScopeCallback::SaveDelegate(onConfigureScope);

	auto id = FSentryJavaObjectWrapper::CallStaticObjectMethod<jobject>(SentryJavaClasses::SentryBridgeJava, "captureEventWithScope", "(Lio/sentry/SentryEvent;J)Lio/sentry/protocol/SentryId;",
		eventAndroid->GetJObject(), scopeCallbackId);

	return MakeShareable(new FAndroidSentryId(*id));
}

TSharedPtr<ISentryId> FAndroidSentrySubsystem::CaptureEnsure(const FString& type, const FString& message)
{
	TSharedPtr<FAndroidSentryAttachment> ScreenshotAttachment = nullptr;

	if (isScreenshotAttachmentEnabled)
	{
		const FString& ScreenshotPath = TryCaptureScreenshot();
		if (!ScreenshotPath.IsEmpty())
		{
			TArray<uint8> ScreenshotData;
			if (FFileHelper::LoadFileToArray(ScreenshotData, *ScreenshotPath))
			{
				ScreenshotAttachment = MakeShareable(new FAndroidSentryAttachment(ScreenshotData, TEXT("screenshot.png"), TEXT("image/png")));
			}

			if (!IFileManager::Get().Delete(*ScreenshotPath))
			{
				UE_LOG(LogSentrySdk, Error, TEXT("Failed to delete screenshot attachment: %s"), *ScreenshotPath);
			}
		}
	}

	auto id = FSentryJavaObjectWrapper::CallStaticObjectMethod<jobject>(SentryJavaClasses::SentryBridgeJava, "captureEnsure", "(Ljava/lang/String;Ljava/lang/String;Lio/sentry/Attachment;)Lio/sentry/protocol/SentryId;",
		*FSentryJavaObjectWrapper::GetJString(type), *FSentryJavaObjectWrapper::GetJString(message),
		ScreenshotAttachment.IsValid() ? ScreenshotAttachment->GetJObject() : nullptr);

	return MakeShareable(new FAndroidSentryId(*id));
}

TSharedPtr<ISentryId> FAndroidSentrySubsystem::CaptureHang(uint32 HungThreadId)
{
	// Hangs are self-captured by the native SDKs: the JVM ANR watchdog (see EnableAppNotRespondingTracking)
	// and, when enabled, the sentry-native NDK app-hang watchdog fed by PumpAppHangHeartbeat.
	return nullptr;
}

void FAndroidSentrySubsystem::CaptureFeedback(TSharedPtr<ISentryFeedback> feedback)
{
	TSharedPtr<FAndroidSentryFeedback> feedbackAndroid = StaticCastSharedPtr<FAndroidSentryFeedback>(feedback);

	TSharedPtr<FAndroidSentryHint> hintAndroid = feedbackAndroid->GetHint();

	FSentryJavaObjectWrapper::CallStaticObjectMethod<jobject>(SentryJavaClasses::SentryBridgeJava, "captureFeedback", "(Lio/sentry/protocol/Feedback;Lio/sentry/Hint;)Lio/sentry/protocol/SentryId;",
		feedbackAndroid->GetJObject(), hintAndroid ? hintAndroid->GetJObject() : nullptr);
}

void FAndroidSentrySubsystem::CaptureFeedbackWithScope(TSharedPtr<ISentryFeedback> feedback, const FSentryScopeDelegate& onConfigureScope)
{
	TSharedPtr<FAndroidSentryFeedback> feedbackAndroid = StaticCastSharedPtr<FAndroidSentryFeedback>(feedback);

	TSharedPtr<FAndroidSentryHint> hintAndroid = feedbackAndroid->GetHint();

	int64 scopeCallbackId = AndroidSentryScopeCallback::SaveDelegate(onConfigureScope);

	FSentryJavaObjectWrapper::CallStaticObjectMethod<jobject>(SentryJavaClasses::SentryBridgeJava, "captureFeedbackWithScope", "(Lio/sentry/protocol/Feedback;Lio/sentry/Hint;J)Lio/sentry/protocol/SentryId;",
		feedbackAndroid->GetJObject(), hintAndroid ? hintAndroid->GetJObject() : nullptr, scopeCallbackId);
}

void FAndroidSentrySubsystem::SetUser(TSharedPtr<ISentryUser> user)
{
	TSharedPtr<FAndroidSentryUser> userAndroid = StaticCastSharedPtr<FAndroidSentryUser>(user);

	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::Sentry, "setUser", "(Lio/sentry/protocol/User;)V",
		userAndroid->GetJObject());
}

void FAndroidSentrySubsystem::RemoveUser()
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::Sentry, "setUser", "(Lio/sentry/protocol/User;)V", nullptr);
}

void FAndroidSentrySubsystem::SetContext(const FString& key, const TMap<FString, FSentryVariant>& values)
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "setContext", "(Ljava/lang/String;Ljava/util/HashMap;)V",
		*FSentryJavaObjectWrapper::GetJString(key), FAndroidSentryConverters::VariantMapToNative(values)->GetJObject());
}

void FAndroidSentrySubsystem::UpdateContext(const FString& key, const TMap<FString, FSentryVariant>& values)
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "updateContext", "(Ljava/lang/String;Ljava/util/HashMap;)V",
		*FSentryJavaObjectWrapper::GetJString(key), FAndroidSentryConverters::VariantMapToNative(values)->GetJObject());
}

void FAndroidSentrySubsystem::SetTag(const FString& key, const FString& value)
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "setTag", "(Ljava/lang/String;Ljava/lang/String;)V",
		*FSentryJavaObjectWrapper::GetJString(key), *FSentryJavaObjectWrapper::GetJString(value));
}

void FAndroidSentrySubsystem::SetTags(const TMap<FString, FString>& tags)
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "setTags", "(Ljava/util/HashMap;)V",
		FAndroidSentryConverters::StringMapToNative(tags)->GetJObject());
}

void FAndroidSentrySubsystem::RemoveTag(const FString& key)
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "removeTag", "(Ljava/lang/String;)V",
		*FSentryJavaObjectWrapper::GetJString(key));
}

void FAndroidSentrySubsystem::SetAttribute(const FString& key, const FSentryVariant& value)
{
	TSharedPtr<FSentryJavaObjectWrapper> nativeValue = FAndroidSentryConverters::VariantToNative(value);
	if (nativeValue.IsValid())
	{
		FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "setAttribute", "(Ljava/lang/String;Ljava/lang/Object;)V",
			*FSentryJavaObjectWrapper::GetJString(key), nativeValue->GetJObject());
	}
}

void FAndroidSentrySubsystem::RemoveAttribute(const FString& key)
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "removeAttribute", "(Ljava/lang/String;)V",
		*FSentryJavaObjectWrapper::GetJString(key));
}

void FAndroidSentrySubsystem::SetLevel(ESentryLevel level)
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "setLevel", "(Lio/sentry/SentryLevel;)V",
		FAndroidSentryConverters::SentryLevelToNative(level)->GetJObject());
}

void FAndroidSentrySubsystem::SetRelease(const FString& release)
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "setRelease", "(Ljava/lang/String;)V",
		*FSentryJavaObjectWrapper::GetJString(release));
}

void FAndroidSentrySubsystem::SetEnvironment(const FString& environment)
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::SentryBridgeJava, "setEnvironment", "(Ljava/lang/String;)V",
		*FSentryJavaObjectWrapper::GetJString(environment));
}

void FAndroidSentrySubsystem::StartSession()
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::Sentry, "startSession", "()V", nullptr);
}

void FAndroidSentrySubsystem::EndSession()
{
	FSentryJavaObjectWrapper::CallStaticMethod<void>(SentryJavaClasses::Sentry, "endSession", "()V", nullptr);
}

void FAndroidSentrySubsystem::GiveUserConsent()
{
	// No-op; feature not currently implemented for this platform
	UE_LOG(LogSentrySdk, Log, TEXT("GiveUserConsent is not supported on Android."));
}

void FAndroidSentrySubsystem::RevokeUserConsent()
{
	// No-op; feature not currently implemented for this platform
	UE_LOG(LogSentrySdk, Log, TEXT("RevokeUserConsent is not supported on Android."));
}

EUserConsent FAndroidSentrySubsystem::GetUserConsent() const
{
	UE_LOG(LogSentrySdk, Log, TEXT("GetUserConsent is not supported on Android. Returning default `Unknown` value."));
	return EUserConsent::Unknown;
}

bool FAndroidSentrySubsystem::IsUserConsentRequired() const
{
	UE_LOG(LogSentrySdk, Log, TEXT("IsUserConsentRequired is not supported on Android. Returning default `false` value."));
	return false;
}

TSharedPtr<ISentryTransaction> FAndroidSentrySubsystem::StartTransaction(const FString& name, const FString& operation, bool bindToScope)
{
	TSharedPtr<FAndroidSentryTransactionOptions> transactionOptionsAndroid = MakeShareable(new FAndroidSentryTransactionOptions());
	transactionOptionsAndroid->SetBindToScope(bindToScope);

	auto transaction = FSentryJavaObjectWrapper::CallStaticObjectMethod<jobject>(SentryJavaClasses::Sentry, "startTransaction", "(Ljava/lang/String;Ljava/lang/String;Lio/sentry/TransactionOptions;)Lio/sentry/ITransaction;",
		*FSentryJavaObjectWrapper::GetJString(name), *FSentryJavaObjectWrapper::GetJString(operation), transactionOptionsAndroid->GetJObject());

	return MakeShareable(new FAndroidSentryTransaction(*transaction));
}

TSharedPtr<ISentryTransaction> FAndroidSentrySubsystem::StartTransactionWithContext(TSharedPtr<ISentryTransactionContext> context, bool bindToScope)
{
	TSharedPtr<FAndroidSentryTransactionContext> transactionContextAndroid = StaticCastSharedPtr<FAndroidSentryTransactionContext>(context);

	TSharedPtr<FAndroidSentryTransactionOptions> transactionOptionsAndroid = MakeShareable(new FAndroidSentryTransactionOptions());
	transactionOptionsAndroid->SetBindToScope(bindToScope);

	auto transaction = FSentryJavaObjectWrapper::CallStaticObjectMethod<jobject>(SentryJavaClasses::Sentry, "startTransaction", "(Lio/sentry/TransactionContext;Lio/sentry/TransactionOptions;)Lio/sentry/ITransaction;",
		transactionContextAndroid->GetJObject(), transactionOptionsAndroid->GetJObject());

	return MakeShareable(new FAndroidSentryTransaction(*transaction));
}

TSharedPtr<ISentryTransaction> FAndroidSentrySubsystem::StartTransactionWithContextAndTimestamp(TSharedPtr<ISentryTransactionContext> context, int64 timestamp, bool bindToScope)
{
	TSharedPtr<FAndroidSentryTransactionContext> transactionContextAndroid = StaticCastSharedPtr<FAndroidSentryTransactionContext>(context);

	TSharedPtr<FAndroidSentryTransactionOptions> transactionOptionsAndroid = MakeShareable(new FAndroidSentryTransactionOptions());
	transactionOptionsAndroid->SetBindToScope(bindToScope);
	transactionOptionsAndroid->SetStartTimestamp(timestamp);

	auto transaction = FSentryJavaObjectWrapper::CallStaticObjectMethod<jobject>(SentryJavaClasses::Sentry, "startTransaction", "(Lio/sentry/TransactionContext;Lio/sentry/TransactionOptions;)Lio/sentry/ITransaction;",
		transactionContextAndroid->GetJObject(), transactionOptionsAndroid->GetJObject());

	return MakeShareable(new FAndroidSentryTransaction(*transaction));
}

TSharedPtr<ISentryTransaction> FAndroidSentrySubsystem::StartTransactionWithContextAndOptions(TSharedPtr<ISentryTransactionContext> context, const FSentryTransactionOptions& options)
{
	TSharedPtr<FAndroidSentryTransactionContext> transactionContextAndroid = StaticCastSharedPtr<FAndroidSentryTransactionContext>(context);

	TSharedPtr<FAndroidSentryTransactionOptions> transactionOptionsAndroid = MakeShareable(new FAndroidSentryTransactionOptions());
	transactionOptionsAndroid->SetCustomSamplingContext(options.CustomSamplingContext);
	transactionOptionsAndroid->SetBindToScope(options.BindToScope);

	auto transaction = FSentryJavaObjectWrapper::CallStaticObjectMethod<jobject>(SentryJavaClasses::Sentry, "startTransaction", "(Lio/sentry/TransactionContext;Lio/sentry/TransactionOptions;)Lio/sentry/ITransaction;",
		transactionContextAndroid->GetJObject(), transactionOptionsAndroid->GetJObject());

	return MakeShareable(new FAndroidSentryTransaction(*transaction));
}

TSharedPtr<ISentryTransactionContext> FAndroidSentrySubsystem::ContinueTrace(const FString& sentryTrace, const TArray<FString>& baggageHeaders)
{
	auto transactionContext = FSentryJavaObjectWrapper::CallStaticObjectMethod<jobject>(SentryJavaClasses::Sentry, "continueTrace", "(Ljava/lang/String;Ljava/util/List;)Lio/sentry/TransactionContext;",
		*FSentryJavaObjectWrapper::GetJString(sentryTrace), FAndroidSentryConverters::StringArrayToNative(baggageHeaders)->GetJObject());

	if (!transactionContext)
	{
		return nullptr;
	}

	return MakeShareable(new FAndroidSentryTransactionContext(*transactionContext));
}

void FAndroidSentrySubsystem::HandleAssert(const FString& Message)
{
	bool bNativeContextSet = false;

	if (bNdkEnabled)
	{
		// Set on the NDK scope directly since Java scope sync is asynchronous and may not finish before the crash
		if (void* libsentryHandle = dlopen("libsentry.so", RTLD_NOLOAD | RTLD_NOW))
		{
			if (auto SetTagFunc = reinterpret_cast<void (*)(const char*, const char*)>(dlsym(libsentryHandle, "sentry_set_tag")))
			{
				SetTagFunc("CrashType", TCHAR_TO_UTF8(FGenericCrashContext::GetCrashTypeString(ECrashContextType::Assert)));
			}

			if (!Message.IsEmpty())
			{
				bNativeContextSet = SetNativeAssertContext(libsentryHandle, Message);
			}

			dlclose(libsentryHandle);
		}
	}

	if (!bNativeContextSet && !Message.IsEmpty())
	{
		// Without the NDK, or before it is loaded, the crash is reported only from the tombstone, which includes the abort message
		android_set_abort_message(TCHAR_TO_UTF8(*Message));
	}

	GError->HandleError();
	PLATFORM_BREAK();
}

bool FAndroidSentrySubsystem::IsHangTrackingSupported() const
{
	// The engine FThreadHeartBeat watcher (FSentryHangWatcher) is never used on Android — CaptureHang is a
	// no-op here. Keep this false so the top-level subsystem does not create that watcher.
	return false;
}

bool FAndroidSentrySubsystem::IsNativeHangTrackingEnabled() const
{
	return bNdkAppHangTracking;
}

void FAndroidSentrySubsystem::PauseHangTracking()
{
	PauseAppHangTracking();
}

void FAndroidSentrySubsystem::HangTrackingHeartbeat()
{
	PumpAppHangHeartbeat();
}

ESentryHangTrackingSuspendPolicy FAndroidSentrySubsystem::GetHangTrackingSuspendPolicy() const
{
	return ESentryHangTrackingSuspendPolicy::Background;
}

FString FAndroidSentrySubsystem::GetSessionReplayDirectory() const
{
	// Session replay on Android is recorded by sentry-java itself
	return FString();
}

FString FAndroidSentrySubsystem::GetGameStateFilePath() const
{
	return SentryFileUtils::GetGameStatePath();
}

FString FAndroidSentrySubsystem::TryCaptureScreenshot() const
{
	FString ScreenshotPath = SentryFileUtils::GetScreenshotPath();

	if (!SentryScreenshotUtils::CaptureScreenshot(ScreenshotPath))
	{
		return FString("");
	}

	return ScreenshotPath;
}

void FAndroidSentrySubsystem::PumpAppHangHeartbeat()
{
	ResolveAppHangFunctions();

	if (AppHangHeartbeatFunc)
	{
		AppHangHeartbeatFunc();
	}
}

void FAndroidSentrySubsystem::PauseAppHangTracking()
{
	ResolveAppHangFunctions();

	if (AppHangPauseFunc)
	{
		AppHangPauseFunc();
	}
}

void FAndroidSentrySubsystem::ResolveAppHangFunctions()
{
	if (AppHangHeartbeatFunc && AppHangPauseFunc)
	{
		return;
	}

	// libsentry.so is loaded asynchronously by the Java SDK (io.sentry.ndk.SentryNdk), so resolve
	// symbols lazily against the already-loaded library rather than linking them at build time.
	if (void* libsentryHandle = dlopen("libsentry.so", RTLD_NOLOAD | RTLD_NOW))
	{
		if (!AppHangHeartbeatFunc)
		{
			AppHangHeartbeatFunc = reinterpret_cast<void (*)()>(dlsym(libsentryHandle, "sentry_app_hang_heartbeat"));

			if (AppHangHeartbeatFunc)
			{
				UE_LOG(LogSentrySdk, Log, TEXT("Resolved sentry_app_hang_heartbeat for NDK app-hang tracking."));
			}
		}

		if (!AppHangPauseFunc)
		{
			AppHangPauseFunc = reinterpret_cast<void (*)()>(dlsym(libsentryHandle, "sentry_app_hang_pause"));

			if (AppHangPauseFunc)
			{
				UE_LOG(LogSentrySdk, Log, TEXT("Resolved sentry_app_hang_pause for NDK app-hang tracking."));
			}
		}

		dlclose(libsentryHandle);
	}
}

bool FAndroidSentrySubsystem::SetNativeAssertContext(void* LibsentryHandle, const FString& Message) const
{
	// Same layout as `sentry_value_t` in sentry.h, so values can be passed to functions resolved from libsentry.so
	union FNativeSentryValue
	{
		uint64 Bits;
		double Double;
	};

	auto NewObjectFunc = reinterpret_cast<FNativeSentryValue (*)()>(dlsym(LibsentryHandle, "sentry_value_new_object"));
	auto NewStringFunc = reinterpret_cast<FNativeSentryValue (*)(const char*)>(dlsym(LibsentryHandle, "sentry_value_new_string"));
	auto SetByKeyFunc = reinterpret_cast<int (*)(FNativeSentryValue, const char*, FNativeSentryValue)>(dlsym(LibsentryHandle, "sentry_value_set_by_key"));
	auto SetContextFunc = reinterpret_cast<void (*)(const char*, FNativeSentryValue)>(dlsym(LibsentryHandle, "sentry_set_context"));

	if (!NewObjectFunc || !NewStringFunc || !SetByKeyFunc || !SetContextFunc)
	{
		return false;
	}

	FNativeSentryValue AssertContext = NewObjectFunc();
	SetByKeyFunc(AssertContext, "message", NewStringFunc(TCHAR_TO_UTF8(*Message)));
	SetContextFunc("unreal_assert", AssertContext);

	return true;
}
