// Copyright (c) 2025 Sentry. All Rights Reserved.

#include "SentrySubsystem.h"

#include "SentryAttachment.h"
#include "SentryBeforeBreadcrumbHandler.h"
#include "SentryBeforeLogHandler.h"
#include "SentryBeforeMetricHandler.h"
#include "SentryBeforeSendFeedbackHandler.h"
#include "SentryBeforeSendHandler.h"
#include "SentryBreadcrumb.h"
#include "SentryDefines.h"
#include "SentryEvent.h"
#include "SentryFeedback.h"
#include "SentryModule.h"
#include "SentrySettings.h"
#include "SentryTraceSampler.h"
#include "SentryTransaction.h"
#include "SentryTransactionContext.h"
#include "SentryUser.h"

#include "Integrations/SentryAssertTrackingIntegration.h"
#include "Integrations/SentryBreadcrumbsIntegration.h"
#include "Integrations/SentryEngineHangTrackingIntegration.h"
#include "Integrations/SentryEnsureTrackingIntegration.h"
#include "Integrations/SentryGameStateIntegration.h"
#include "Integrations/SentryIntegration.h"
#include "Integrations/SentryLoggingIntegration.h"
#include "Integrations/SentryNativeHangTrackingIntegration.h"
#include "Integrations/SentryPerformanceMetricsIntegration.h"
#include "Integrations/SentrySessionReplayIntegration.h"

#include "Interface/SentrySubsystemInterface.h"

#include "HAL/PlatformSentryFeedback.h"
#include "HAL/PlatformSentryId.h"
#include "HAL/PlatformSentrySubsystem.h"

#include "Utils/SentryCallbackHandlers.h"

#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformDriver.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "Misc/App.h"
#include "Misc/AssertionMacros.h"
#include "Misc/CoreDelegates.h"
#include "Misc/EngineVersion.h"
#include "Misc/EngineVersionComparison.h"

void USentrySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	SubsystemNativeImpl = MakeShareable(new FPlatformSentrySubsystem());

	const USentrySettings* Settings = FSentryModule::Get().GetSettings();
	check(Settings);

	UE_LOG(LogSentrySdk, Log, TEXT("Sentry plugin auto initialization: %s"), *LexToString(Settings->InitAutomatically));

	if (Settings->InitAutomatically)
	{
		Initialize();
	}
}

void USentrySubsystem::Deinitialize()
{
	Close();

	Super::Deinitialize();
}

void USentrySubsystem::Initialize()
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl)
	{
		UE_LOG(LogSentrySdk, Error, TEXT("Sentry subsystem is invalid and can't be initialized."));
		return;
	}

	if (SubsystemNativeImpl->IsEnabled())
	{
		UE_LOG(LogSentrySdk, Warning, TEXT("Sentry is already initialized. It will be shut down automatically before re-init."));
		Close();
	}

	const USentrySettings* Settings = FSentryModule::Get().GetSettings();
	check(Settings);

	if (Settings->GetEffectiveDsn().IsEmpty())
	{
		UE_LOG(LogSentrySdk, Warning, TEXT("Sentry requires minimal configuration for its initialization - please provide the DSN in plugin settings."));
		return;
	}

	if (!IsCurrentBuildConfigurationEnabled() || !IsCurrentBuildTargetEnabled())
	{
		UE_LOG(LogSentrySdk, Log, TEXT("Sentry initialization skipped since event capturing is disabled for the current configuration/target/build in plugin settings."));
		return;
	}

	if (IsPromotedBuildsOnlyEnabled() && !FApp::GetEngineIsPromotedBuild())
	{
		UE_LOG(LogSentrySdk, Log, TEXT("Sentry initialization skipped since event capturing is disabled for the non-promoted builds in plugin settings."));
		return;
	}

	BeforeSendHandler =
		Settings->BeforeSendHandler != nullptr
			? NewObject<USentryBeforeSendHandler>(this, static_cast<UClass*>(Settings->BeforeSendHandler))
			: nullptr;

	BeforeSendFeedbackHandler =
		Settings->BeforeSendFeedbackHandler != nullptr
			? NewObject<USentryBeforeSendFeedbackHandler>(this, static_cast<UClass*>(Settings->BeforeSendFeedbackHandler))
			: nullptr;

	BeforeBreadcrumbHandler =
		Settings->BeforeBreadcrumbHandler != nullptr
			? NewObject<USentryBeforeBreadcrumbHandler>(this, static_cast<UClass*>(Settings->BeforeBreadcrumbHandler))
			: nullptr;

	BeforeLogHandler =
		Settings->BeforeLogHandler != nullptr
			? NewObject<USentryBeforeLogHandler>(this, static_cast<UClass*>(Settings->BeforeLogHandler))
			: nullptr;

	BeforeMetricHandler =
		Settings->BeforeMetricHandler != nullptr
			? NewObject<USentryBeforeMetricHandler>(this, static_cast<UClass*>(Settings->BeforeMetricHandler))
			: nullptr;

	TraceSampler =
		Settings->TracesSampler != nullptr
			? NewObject<USentryTraceSampler>(this, static_cast<UClass*>(Settings->TracesSampler))
			: nullptr;

	FSentryCallbackHandlers CallbackHandlers;
	CallbackHandlers.BeforeSendHandler = BeforeSendHandler;
	CallbackHandlers.BeforeSendFeedbackHandler = BeforeSendFeedbackHandler;
	CallbackHandlers.BeforeBreadcrumbHandler = BeforeBreadcrumbHandler;
	CallbackHandlers.BeforeLogHandler = BeforeLogHandler;
	CallbackHandlers.BeforeMetricHandler = BeforeMetricHandler;
	CallbackHandlers.TraceSampler = TraceSampler;

	SubsystemNativeImpl->InitWithSettings(Settings, CallbackHandlers);

	if (!SubsystemNativeImpl->IsEnabled())
	{
		UE_LOG(LogSentrySdk, Error, TEXT("Sentry initialization failed."));
		return;
	}

	AddDefaultContext();
	AddGpuContext();
	AddDeviceContext();

	PromoteTags();

	SetupIntegrations(*Settings);
}

void USentrySubsystem::InitializeWithSettings(const FConfigureSettingsDelegate& OnConfigureSettings)
{
	return InitializeWithSettings(FConfigureSettingsNativeDelegate::CreateUFunction(const_cast<UObject*>(OnConfigureSettings.GetUObject()), OnConfigureSettings.GetFunctionName()));
}

void USentrySubsystem::InitializeWithSettings(const FConfigureSettingsNativeDelegate& OnConfigureSettings)
{
	USentrySettings* Settings = FSentryModule::Get().GetSettings();
	check(Settings);

	OnConfigureSettings.ExecuteIfBound(Settings);

	Initialize();
}

void USentrySubsystem::Close()
{
	TeardownIntegrations();

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->Close();
}

bool USentrySubsystem::IsEnabled() const
{
	return SubsystemNativeImpl ? SubsystemNativeImpl->IsEnabled() : false;
}

ESentryCrashedLastRun USentrySubsystem::IsCrashedLastRun() const
{
	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return ESentryCrashedLastRun::NotEvaluated;
	}

	return SubsystemNativeImpl->IsCrashedLastRun();
}

void USentrySubsystem::AddBreadcrumb(USentryBreadcrumb* Breadcrumb)
{
	check(SubsystemNativeImpl);
	check(Breadcrumb);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	if (!Breadcrumb)
	{
		return;
	}

	SubsystemNativeImpl->AddBreadcrumb(Breadcrumb->GetNativeObject());
}

void USentrySubsystem::AddBreadcrumbWithParams(const FString& Message, const FString& Category, const FString& Type, const TMap<FString, FSentryVariant>& Data, ESentryLevel Level)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->AddBreadcrumbWithParams(Message, Category, Type, Data, Level);
}

void USentrySubsystem::LogTrace(const FString& Message, const FString& Category)
{
	AddLog(Message, ESentryLogLevel::Trace, TMap<FString, FSentryVariant>(), Category);
}

void USentrySubsystem::LogTraceWithAttributes(const FString& Message, const TMap<FString, FSentryVariant>& Attributes, const FString& Category)
{
	AddLog(Message, ESentryLogLevel::Trace, Attributes, Category);
}

void USentrySubsystem::LogDebug(const FString& Message, const FString& Category)
{
	AddLog(Message, ESentryLogLevel::Debug, TMap<FString, FSentryVariant>(), Category);
}

void USentrySubsystem::LogDebugWithAttributes(const FString& Message, const TMap<FString, FSentryVariant>& Attributes, const FString& Category)
{
	AddLog(Message, ESentryLogLevel::Debug, Attributes, Category);
}

void USentrySubsystem::LogInfo(const FString& Message, const FString& Category)
{
	AddLog(Message, ESentryLogLevel::Info, TMap<FString, FSentryVariant>(), Category);
}

void USentrySubsystem::LogInfoWithAttributes(const FString& Message, const TMap<FString, FSentryVariant>& Attributes, const FString& Category)
{
	AddLog(Message, ESentryLogLevel::Info, Attributes, Category);
}

void USentrySubsystem::LogWarning(const FString& Message, const FString& Category)
{
	AddLog(Message, ESentryLogLevel::Warning, TMap<FString, FSentryVariant>(), Category);
}

void USentrySubsystem::LogWarningWithAttributes(const FString& Message, const TMap<FString, FSentryVariant>& Attributes, const FString& Category)
{
	AddLog(Message, ESentryLogLevel::Warning, Attributes, Category);
}

void USentrySubsystem::LogError(const FString& Message, const FString& Category)
{
	AddLog(Message, ESentryLogLevel::Error, TMap<FString, FSentryVariant>(), Category);
}

void USentrySubsystem::LogErrorWithAttributes(const FString& Message, const TMap<FString, FSentryVariant>& Attributes, const FString& Category)
{
	AddLog(Message, ESentryLogLevel::Error, Attributes, Category);
}

void USentrySubsystem::LogFatal(const FString& Message, const FString& Category)
{
	AddLog(Message, ESentryLogLevel::Fatal, TMap<FString, FSentryVariant>(), Category);
}

void USentrySubsystem::LogFatalWithAttributes(const FString& Message, const TMap<FString, FSentryVariant>& Attributes, const FString& Category)
{
	AddLog(Message, ESentryLogLevel::Fatal, Attributes, Category);
}

void USentrySubsystem::AddCount(const FString& Key, int32 Value)
{
	AddCountWithAttributes(Key, Value, TMap<FString, FSentryVariant>());
}

void USentrySubsystem::AddCountWithAttributes(const FString& Key, int32 Value, const TMap<FString, FSentryVariant>& Attributes)
{
	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->AddCount(Key, Value, Attributes);
}

void USentrySubsystem::AddDistribution(const FString& Key, float Value, const FSentryUnit& Unit)
{
	AddDistributionWithAttributes(Key, Value, Unit, TMap<FString, FSentryVariant>());
}

void USentrySubsystem::AddDistributionWithAttributes(const FString& Key, float Value, const FSentryUnit& Unit, const TMap<FString, FSentryVariant>& Attributes)
{
	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->AddDistribution(Key, Value, Unit.ToString(), Attributes);
}

void USentrySubsystem::AddGauge(const FString& Key, float Value, const FSentryUnit& Unit)
{
	AddGaugeWithAttributes(Key, Value, Unit, TMap<FString, FSentryVariant>());
}

void USentrySubsystem::AddGaugeWithAttributes(const FString& Key, float Value, const FSentryUnit& Unit, const TMap<FString, FSentryVariant>& Attributes)
{
	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->AddGauge(Key, Value, Unit.ToString(), Attributes);
}

void USentrySubsystem::ClearBreadcrumbs()
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->ClearBreadcrumbs();
}

void USentrySubsystem::AddAttachment(USentryAttachment* Attachment)
{
	check(SubsystemNativeImpl);
	check(Attachment);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	if (!Attachment)
	{
		return;
	}

	SubsystemNativeImpl->AddAttachment(Attachment->GetNativeObject());
}

void USentrySubsystem::ClearAttachments()
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->ClearAttachments();
}

FString USentrySubsystem::CaptureMessage(const FString& Message, ESentryLevel Level)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return FString();
	}

	TSharedPtr<ISentryId> SentryId = SubsystemNativeImpl->CaptureMessage(Message, Level);
	if (!SentryId)
	{
		return FString();
	}

	return SentryId->ToString();
}

FString USentrySubsystem::CaptureMessageWithScope(const FString& Message, const FConfigureScopeDelegate& OnConfigureScope, ESentryLevel Level)
{
	return CaptureMessageWithScope(Message, FConfigureScopeNativeDelegate::CreateUFunction(const_cast<UObject*>(OnConfigureScope.GetUObject()), OnConfigureScope.GetFunctionName()), Level);
}

FString USentrySubsystem::CaptureMessageWithScope(const FString& Message, const FConfigureScopeNativeDelegate& OnConfigureScope, ESentryLevel Level)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return FString();
	}

	const auto ConfigureScopeLambda = FSentryScopeDelegate::CreateLambda([OnConfigureScope](TSharedPtr<ISentryScope> NativeScope)
	{
		USentryScope* UnrealScope = USentryScope::Create(NativeScope);
		OnConfigureScope.ExecuteIfBound(UnrealScope);
	});

	TSharedPtr<ISentryId> SentryId = SubsystemNativeImpl->CaptureMessageWithScope(Message, Level, ConfigureScopeLambda);
	if (!SentryId)
	{
		return FString();
	}

	return SentryId->ToString();
}

FString USentrySubsystem::CaptureEvent(USentryEvent* Event)
{
	check(SubsystemNativeImpl);
	check(Event);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return FString();
	}

	if (!Event)
	{
		return FString();
	}

	TSharedPtr<ISentryId> SentryId = SubsystemNativeImpl->CaptureEvent(Event->GetNativeObject());
	if (!SentryId)
	{
		return FString();
	}

	return SentryId->ToString();
}

FString USentrySubsystem::CaptureEventWithScope(USentryEvent* Event, const FConfigureScopeDelegate& OnConfigureScope)
{
	return CaptureEventWithScope(Event, FConfigureScopeNativeDelegate::CreateUFunction(const_cast<UObject*>(OnConfigureScope.GetUObject()), OnConfigureScope.GetFunctionName()));
}

FString USentrySubsystem::CaptureEventWithScope(USentryEvent* Event, const FConfigureScopeNativeDelegate& OnConfigureScope)
{
	check(SubsystemNativeImpl);
	check(Event);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return FString();
	}

	if (!Event)
	{
		return FString();
	}

	const auto ConfigureScopeLambda = FSentryScopeDelegate::CreateLambda([OnConfigureScope](TSharedPtr<ISentryScope> NativeScope)
	{
		USentryScope* UnrealScope = USentryScope::Create(NativeScope);
		OnConfigureScope.ExecuteIfBound(UnrealScope);
	});

	TSharedPtr<ISentryId> SentryId = SubsystemNativeImpl->CaptureEventWithScope(Event->GetNativeObject(), ConfigureScopeLambda);
	if (!SentryId)
	{
		return FString();
	}

	return SentryId->ToString();
}

void USentrySubsystem::CaptureFeedback(USentryFeedback* Feedback)
{
	check(SubsystemNativeImpl);
	check(Feedback);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	if (!Feedback)
	{
		return;
	}

	SubsystemNativeImpl->CaptureFeedback(Feedback->GetNativeObject());
}

void USentrySubsystem::CaptureFeedbackWithScope(USentryFeedback* Feedback, const FConfigureScopeDelegate& OnConfigureScope)
{
	CaptureFeedbackWithScope(Feedback, FConfigureScopeNativeDelegate::CreateUFunction(const_cast<UObject*>(OnConfigureScope.GetUObject()), OnConfigureScope.GetFunctionName()));
}

void USentrySubsystem::CaptureFeedbackWithScope(USentryFeedback* Feedback, const FConfigureScopeNativeDelegate& OnConfigureScope)
{
	check(SubsystemNativeImpl);
	check(Feedback);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	if (!Feedback)
	{
		return;
	}

	const auto ConfigureScopeLambda = FSentryScopeDelegate::CreateLambda([OnConfigureScope](TSharedPtr<ISentryScope> NativeScope)
	{
		USentryScope* UnrealScope = USentryScope::Create(NativeScope);
		OnConfigureScope.ExecuteIfBound(UnrealScope);
	});

	SubsystemNativeImpl->CaptureFeedbackWithScope(Feedback->GetNativeObject(), ConfigureScopeLambda);
}

void USentrySubsystem::CaptureFeedbackWithParams(const FString& Message, const FString& Name, const FString& Email, const FString& EventId)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	TSharedPtr<ISentryFeedback> Feedback = MakeShareable(new FPlatformSentryFeedback(Message));

	if (!Name.IsEmpty())
		Feedback->SetName(Name);
	if (!Email.IsEmpty())
		Feedback->SetContactEmail(Email);
	if (!EventId.IsEmpty())
		Feedback->SetAssociatedEvent(EventId);

	SubsystemNativeImpl->CaptureFeedback(Feedback);
}

void USentrySubsystem::SetUser(USentryUser* User)
{
	check(SubsystemNativeImpl);
	check(User);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	if (!User)
	{
		return;
	}

	SubsystemNativeImpl->SetUser(User->GetNativeObject());
}

void USentrySubsystem::RemoveUser()
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->RemoveUser();
}

void USentrySubsystem::SetContext(const FString& Key, const TMap<FString, FSentryVariant>& Values)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->SetContext(Key, Values);
}

void USentrySubsystem::SetTag(const FString& Key, const FString& Value)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->SetTag(Key, Value);
}

void USentrySubsystem::SetTags(const TMap<FString, FString>& Tags)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->SetTags(Tags);
}

void USentrySubsystem::RemoveTag(const FString& Key)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->RemoveTag(Key);
}

void USentrySubsystem::SetAttribute(const FString& Key, const FSentryVariant& Value)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->SetAttribute(Key, Value);
}

void USentrySubsystem::RemoveAttribute(const FString& Key)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->RemoveAttribute(Key);
}

void USentrySubsystem::AddGameStateTrackedActor(AActor* Actor, const FString& Id, const FString& Tag)
{
	if (FSentryGameStateIntegration* GameState = GetGameStateIntegration())
	{
		GameState->AddTrackedActor(Actor, Id, Tag);
	}
}

void USentrySubsystem::RemoveGameStateTrackedActor(AActor* Actor)
{
	if (FSentryGameStateIntegration* GameState = GetGameStateIntegration())
	{
		GameState->RemoveTrackedActor(Actor);
	}
}

void USentrySubsystem::SetGameStateAttribute(const FString& Key, const FSentryVariant& Value)
{
	if (FSentryGameStateIntegration* GameState = GetGameStateIntegration())
	{
		GameState->SetAttribute(Key, Value);
	}
}

void USentrySubsystem::RemoveGameStateAttribute(const FString& Key)
{
	if (FSentryGameStateIntegration* GameState = GetGameStateIntegration())
	{
		GameState->RemoveAttribute(Key);
	}
}

void USentrySubsystem::SetLevel(ESentryLevel Level)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->SetLevel(Level);
}

void USentrySubsystem::SetRelease(const FString& Release)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->SetRelease(Release);
}

void USentrySubsystem::SetEnvironment(const FString& Environment)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->SetEnvironment(Environment);
}

void USentrySubsystem::StartSession()
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->StartSession();
}

void USentrySubsystem::EndSession()
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->EndSession();
}

void USentrySubsystem::GiveUserConsent()
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->GiveUserConsent();
}

void USentrySubsystem::RevokeUserConsent()
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	SubsystemNativeImpl->RevokeUserConsent();
}

EUserConsent USentrySubsystem::GetUserConsent() const
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return EUserConsent::Unknown;
	}

	return SubsystemNativeImpl->GetUserConsent();
}

bool USentrySubsystem::IsUserConsentRequired() const
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return false;
	}

	return SubsystemNativeImpl->IsUserConsentRequired();
}

USentryTransaction* USentrySubsystem::StartTransaction(const FString& Name, const FString& Operation, bool BindToScope)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return nullptr;
	}

	TSharedPtr<ISentryTransaction> SentryTransaction = SubsystemNativeImpl->StartTransaction(Name, Operation, BindToScope);
	if (!SentryTransaction)
	{
		return nullptr;
	}

	return USentryTransaction::Create(SentryTransaction);
}

USentryTransaction* USentrySubsystem::StartTransactionWithContext(USentryTransactionContext* Context, bool BindToScope)
{
	check(SubsystemNativeImpl);
	check(Context);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return nullptr;
	}

	if (!Context)
	{
		return nullptr;
	}

	TSharedPtr<ISentryTransaction> SentryTransaction = SubsystemNativeImpl->StartTransactionWithContext(Context->GetNativeObject(), BindToScope);
	if (!SentryTransaction)
	{
		return nullptr;
	}

	return USentryTransaction::Create(SentryTransaction);
}

USentryTransaction* USentrySubsystem::StartTransactionWithContextAndTimestamp(USentryTransactionContext* Context, int64 Timestamp, bool BindToScope)
{
	check(SubsystemNativeImpl);
	check(Context);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return nullptr;
	}

	if (!Context)
	{
		return nullptr;
	}

	TSharedPtr<ISentryTransaction> SentryTransaction = SubsystemNativeImpl->StartTransactionWithContextAndTimestamp(Context->GetNativeObject(), Timestamp, BindToScope);
	if (!SentryTransaction)
	{
		return nullptr;
	}

	return USentryTransaction::Create(SentryTransaction);
}

USentryTransaction* USentrySubsystem::StartTransactionWithContextAndOptions(USentryTransactionContext* Context, const FSentryTransactionOptions& Options)
{
	check(SubsystemNativeImpl);
	check(Context);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return nullptr;
	}

	if (!Context)
	{
		return nullptr;
	}

	TSharedPtr<ISentryTransaction> SentryTransaction = SubsystemNativeImpl->StartTransactionWithContextAndOptions(Context->GetNativeObject(), Options);
	if (!SentryTransaction)
	{
		return nullptr;
	}

	return USentryTransaction::Create(SentryTransaction);
}

USentryTransactionContext* USentrySubsystem::ContinueTrace(const FString& SentryTrace, const TArray<FString>& BaggageHeaders)
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return nullptr;
	}

	TSharedPtr<ISentryTransactionContext> SentryTransactionContext = SubsystemNativeImpl->ContinueTrace(SentryTrace, BaggageHeaders);
	if (!SentryTransactionContext)
	{
		return nullptr;
	}

	return USentryTransactionContext::Create(SentryTransactionContext);
}

bool USentrySubsystem::IsSupportedForCurrentSettings() const
{
	if (!IsCurrentBuildConfigurationEnabled() || !IsCurrentBuildTargetEnabled())
	{
		return false;
	}

	if (IsPromotedBuildsOnlyEnabled() && !FApp::GetEngineIsPromotedBuild())
	{
		return false;
	}

	return true;
}

bool USentrySubsystem::IsCrashing() const
{
	return SubsystemNativeImpl ? SubsystemNativeImpl->IsCrashing() : false;
}

TSharedPtr<ISentrySubsystem> USentrySubsystem::GetNativeObject() const
{
	return SubsystemNativeImpl;
}

void USentrySubsystem::AddDefaultContext()
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	const FEngineVersion& EngineVersion = FEngineVersion::Current();

	TMap<FString, FSentryVariant> DefaultContext;
	DefaultContext.Add(TEXT("Engine version"), EngineVersion.ToString(EVersionComponent::Changelist));
	if (!EngineVersion.GetBranch().IsEmpty())
	{
		DefaultContext.Add(TEXT("Engine branch"), EngineVersion.GetBranch());
	}
	if (EngineVersion.GetChangelist() != 0)
	{
		DefaultContext.Add(TEXT("Engine changelist"), FString::Printf(TEXT("%u"), EngineVersion.GetChangelist()));
	}
	DefaultContext.Add(TEXT("Plugin version"), FSentryModule::Get().GetPluginVersion());
	DefaultContext.Add(TEXT("Is Marketplace version"), LexToString(FSentryModule::Get().IsMarketplaceVersion()));
	DefaultContext.Add(TEXT("Configuration"), LexToString(FApp::GetBuildConfiguration()));
	DefaultContext.Add(TEXT("Target Type"), LexToString(FApp::GetBuildTargetType()));
	DefaultContext.Add(TEXT("Engine mode"), FGenericPlatformMisc::GetEngineMode());
	DefaultContext.Add(TEXT("Is game"), LexToString(FApp::IsGame()));
	DefaultContext.Add(TEXT("Is standalone"), LexToString(FApp::IsStandalone()));
	DefaultContext.Add(TEXT("Is unattended"), LexToString(FApp::IsUnattended()));
	DefaultContext.Add(TEXT("Is promoted build"), LexToString(FApp::GetEngineIsPromotedBuild() != 0));
	DefaultContext.Add(TEXT("Game name"), FApp::GetName());

	SubsystemNativeImpl->SetContext(TEXT("Unreal Engine"), DefaultContext);
}

void USentrySubsystem::AddGpuContext()
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	FGPUDriverInfo GpuDriverInfo = FPlatformMisc::GetGPUDriverInfo(FPlatformMisc::GetPrimaryGPUBrand());

	if (GpuDriverInfo.IsValid())
	{
		TMap<FString, FSentryVariant> GpuContext;
		GpuContext.Add(TEXT("name"), GpuDriverInfo.DeviceDescription);
		GpuContext.Add(TEXT("vendor_name"), GpuDriverInfo.ProviderName);
		GpuContext.Add(TEXT("driver_version"), GpuDriverInfo.UserDriverVersion);

		SubsystemNativeImpl->SetContext(TEXT("gpu"), GpuContext);
	}
}

void USentrySubsystem::AddDeviceContext()
{
	check(SubsystemNativeImpl);

	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	const FPlatformMemoryConstants& MemoryConstants = FPlatformMemory::GetConstants();

	TMap<FString, FSentryVariant> DeviceContext;
	DeviceContext.Add(TEXT("device_type"), SubsystemNativeImpl->GetDeviceType());
	DeviceContext.Add(TEXT("cpu_description"), FPlatformMisc::GetCPUBrand());
	DeviceContext.Add(TEXT("number_of_cores"), FString::FromInt(FPlatformMisc::NumberOfCores()));
	DeviceContext.Add(TEXT("number_of_cores_including_hyperthreads"), FString::FromInt(FPlatformMisc::NumberOfCoresIncludingHyperthreads()));
	DeviceContext.Add(TEXT("physical_memory_size_gb"), FString::FromInt(MemoryConstants.TotalPhysicalGB));

	SubsystemNativeImpl->UpdateContext(TEXT("device"), DeviceContext);
}

void USentrySubsystem::PromoteTags()
{
	check(SubsystemNativeImpl);

	const USentrySettings* Settings = FSentryModule::Get().GetSettings();
	check(Settings);

	TMap<FString, FString> PromotedTags;

	if (Settings->TagsPromotion.bPromoteBuildConfiguration)
	{
		PromotedTags.Add(TEXT("Configuration"), LexToString(FApp::GetBuildConfiguration()));
	}

	if (Settings->TagsPromotion.bPromoteTargetType)
	{
		PromotedTags.Add(TEXT("Target Type"), LexToString(FApp::GetBuildTargetType()));
	}

	if (Settings->TagsPromotion.bPromoteEngineMode)
	{
		PromotedTags.Add(TEXT("Engine Mode"), FGenericPlatformMisc::GetEngineMode());
	}

	if (Settings->TagsPromotion.bPromoteIsGame)
	{
		PromotedTags.Add(TEXT("Is game"), LexToString(FApp::IsGame()));
	}

	if (Settings->TagsPromotion.bPromoteIsStandalone)
	{
		PromotedTags.Add(TEXT("Is standalone"), LexToString(FApp::IsStandalone()));
	}

	if (Settings->TagsPromotion.bPromoteIsUnattended)
	{
		PromotedTags.Add(TEXT("Is unattended"), LexToString(FApp::IsUnattended()));
	}

	if (Settings->TagsPromotion.bPromoteIsPromotedBuild)
	{
		PromotedTags.Add(TEXT("Is promoted build"), LexToString(FApp::GetEngineIsPromotedBuild() != 0));
	}

	const FEngineVersion& EngineVersion = FEngineVersion::Current();

	if (Settings->TagsPromotion.bPromoteEngineBranch && !EngineVersion.GetBranch().IsEmpty())
	{
		PromotedTags.Add(TEXT("Engine branch"), EngineVersion.GetBranch());
	}

	if (Settings->TagsPromotion.bPromoteEngineChangelist && EngineVersion.GetChangelist() != 0)
	{
		PromotedTags.Add(TEXT("Engine changelist"), FString::Printf(TEXT("%u"), EngineVersion.GetChangelist()));
	}

	if (PromotedTags.Num() > 0)
	{
		SubsystemNativeImpl->SetTags(PromotedTags);
	}
}

void USentrySubsystem::SetupIntegrations(const USentrySettings& Settings)
{
	const TSharedRef<ISentrySubsystem> NativeImpl = SubsystemNativeImpl.ToSharedRef();

	// Integrations are torn down in reverse order
	AddIntegration(MakeShared<FSentryAssertTrackingIntegration>(NativeImpl), Settings);
	AddIntegration(MakeShared<FSentryEnsureTrackingIntegration>(NativeImpl), Settings);
	AddIntegration(MakeShared<FSentryLoggingIntegration>(NativeImpl), Settings);
	AddIntegration(MakeShared<FSentryBreadcrumbsIntegration>(NativeImpl), Settings);
	AddIntegration(MakeShared<FSentryEngineHangTrackingIntegration>(NativeImpl), Settings);
	AddIntegration(MakeShared<FSentryNativeHangTrackingIntegration>(NativeImpl), Settings);
	AddIntegration(MakeShared<FSentryPerformanceMetricsIntegration>(NativeImpl), Settings);

#ifdef USE_SENTRY_SESSION_REPLAY
	AddIntegration(MakeShared<FSentrySessionReplayIntegration>(NativeImpl), Settings);
#endif

	AddIntegration(MakeShared<FSentryGameStateIntegration>(NativeImpl), Settings);
}

void USentrySubsystem::AddIntegration(const TSharedRef<ISentryIntegration>& Integration, const USentrySettings& Settings)
{
	if (Integration->Setup(Settings))
	{
		UE_LOG(LogSentrySdk, Log, TEXT("Sentry integration added: %s"), Integration->GetName());
		Integrations.Add(Integration);
	}
	else
	{
		// Integration may have bound some of its hooks before opting out, so clean them up
		// to avoid leaving dangling callbacks once it's destroyed
		Integration->Teardown();
	}
}

void USentrySubsystem::TeardownIntegrations()
{
	for (int32 Index = Integrations.Num() - 1; Index >= 0; --Index)
	{
		Integrations[Index]->Teardown();
	}

	Integrations.Empty();
}

FSentryGameStateIntegration* USentrySubsystem::GetGameStateIntegration()
{
	if (!IsInGameThread())
	{
		UE_LOG(LogSentrySdk, Warning, TEXT("Game state capture can only be updated from the game thread."));
		return nullptr;
	}

	if (const TSharedPtr<FSentryGameStateIntegration> Cached = GameStateIntegration.Pin())
	{
		return Cached.Get();
	}

	for (const TSharedRef<ISentryIntegration>& Integration : Integrations)
	{
		if (FCString::Strcmp(Integration->GetName(), FSentryGameStateIntegration::StaticName()) == 0)
		{
			const TSharedRef<FSentryGameStateIntegration> GameState = StaticCastSharedRef<FSentryGameStateIntegration>(Integration);
			GameStateIntegration = GameState;
			return &GameState.Get();
		}
	}

	return nullptr;
}

bool USentrySubsystem::IsCurrentBuildConfigurationEnabled() const
{
	const USentrySettings* Settings = FSentryModule::Get().GetSettings();
	check(Settings);

	switch (FApp::GetBuildConfiguration())
	{
	case EBuildConfiguration::Debug:
		return Settings->EnableBuildConfigurations.bEnableDebug;
	case EBuildConfiguration::DebugGame:
		return Settings->EnableBuildConfigurations.bEnableDebugGame;
	case EBuildConfiguration::Development:
		return Settings->EnableBuildConfigurations.bEnableDevelopment;
	case EBuildConfiguration::Shipping:
		return Settings->EnableBuildConfigurations.bEnableShipping;
	case EBuildConfiguration::Test:
		return Settings->EnableBuildConfigurations.bEnableTest;
	default:
		return false;
	}
}

bool USentrySubsystem::IsCurrentBuildTargetEnabled() const
{
	const USentrySettings* Settings = FSentryModule::Get().GetSettings();
	check(Settings);

	switch (FApp::GetBuildTargetType())
	{
	case EBuildTargetType::Game:
		return Settings->EnableBuildTargets.bEnableGame;
	case EBuildTargetType::Server:
		return Settings->EnableBuildTargets.bEnableServer;
	case EBuildTargetType::Client:
		return Settings->EnableBuildTargets.bEnableClient;
	case EBuildTargetType::Editor:
		return Settings->EnableBuildTargets.bEnableEditor;
	case EBuildTargetType::Program:
		return Settings->EnableBuildTargets.bEnableProgram;
	default:
		return false;
	}
}

bool USentrySubsystem::IsPromotedBuildsOnlyEnabled() const
{
	const USentrySettings* Settings = FSentryModule::Get().GetSettings();
	check(Settings);

	return Settings->EnableForPromotedBuildsOnly;
}

void USentrySubsystem::AddLog(const FString& Message, ESentryLogLevel Level, const TMap<FString, FSentryVariant>& Attributes, const FString& Category)
{
	if (!SubsystemNativeImpl || !SubsystemNativeImpl->IsEnabled())
	{
		return;
	}

	if (Message.IsEmpty())
	{
		return;
	}

	if (!Category.IsEmpty())
	{
		const FString FormattedMessage = FString::Printf(TEXT("[%s] %s"), *Category, *Message);

		TMap<FString, FSentryVariant> FinalAttributes = Attributes;
		if (!Attributes.Contains(TEXT("category")))
		{
			FinalAttributes.Add(TEXT("category"), Category);
		}

		SubsystemNativeImpl->AddLog(FormattedMessage, Level, FinalAttributes);
	}
	else
	{
		SubsystemNativeImpl->AddLog(Message, Level, Attributes);
	}
}
