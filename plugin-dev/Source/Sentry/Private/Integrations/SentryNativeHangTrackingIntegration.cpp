// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "Integrations/SentryNativeHangTrackingIntegration.h"

#include "SentrySettings.h"

#include "Interface/SentrySubsystemInterface.h"

#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/CoreDelegates.h"
#include "Misc/EngineVersionComparison.h"
#include "UObject/UObjectGlobals.h"

FSentryNativeHangTrackingIntegration::FSentryNativeHangTrackingIntegration(const TSharedRef<ISentrySubsystem>& InNativeImpl)
	: NativeImpl(InNativeImpl)
{
}

bool FSentryNativeHangTrackingIntegration::Setup(const USentrySettings& Settings)
{
	if (!Settings.EnableHangTracking || !NativeImpl->IsNativeHangTrackingEnabled())
	{
		return false;
	}

	bAppIsActive.AtomicSet(true);
	bAppIsForeground.AtomicSet(true);

	// OnEndFrame is broadcast on the game thread, so the first heartbeat latches it as the monitored thread
	FCoreDelegates::OnEndFrame.AddRaw(this, &FSentryNativeHangTrackingIntegration::OnEndFrame);

	const ESentryHangTrackingSuspendPolicy SuspendPolicy = NativeImpl->GetHangTrackingSuspendPolicy();

	if (SuspendPolicy != ESentryHangTrackingSuspendPolicy::None)
	{
		FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddRaw(this, &FSentryNativeHangTrackingIntegration::OnWillEnterBackground);
		FCoreDelegates::ApplicationHasEnteredForegroundDelegate.AddRaw(this, &FSentryNativeHangTrackingIntegration::OnHasEnteredForeground);
	}

	if (SuspendPolicy == ESentryHangTrackingSuspendPolicy::BackgroundAndDeactivation)
	{
		FCoreDelegates::ApplicationWillDeactivateDelegate.AddRaw(this, &FSentryNativeHangTrackingIntegration::OnWillDeactivate);
		FCoreDelegates::ApplicationHasReactivatedDelegate.AddRaw(this, &FSentryNativeHangTrackingIntegration::OnHasReactivated);
	}

	FCoreUObjectDelegates::PreLoadMap.AddRaw(this, &FSentryNativeHangTrackingIntegration::OnPreLoadMap);
	FCoreDelegates::OnAsyncLoadingFlush.AddRaw(this, &FSentryNativeHangTrackingIntegration::OnAsyncLoadingFlush);
	FWorldDelegates::OnSeamlessTravelTransition.AddRaw(this, &FSentryNativeHangTrackingIntegration::OnSeamlessTravelTransition);

	return true;
}

void FSentryNativeHangTrackingIntegration::Teardown()
{
	FCoreDelegates::OnEndFrame.RemoveAll(this);
	FCoreDelegates::ApplicationWillEnterBackgroundDelegate.RemoveAll(this);
	FCoreDelegates::ApplicationHasEnteredForegroundDelegate.RemoveAll(this);
	FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
	FCoreDelegates::ApplicationHasReactivatedDelegate.RemoveAll(this);
	FCoreUObjectDelegates::PreLoadMap.RemoveAll(this);
	FCoreDelegates::OnAsyncLoadingFlush.RemoveAll(this);
	FWorldDelegates::OnSeamlessTravelTransition.RemoveAll(this);
}

void FSentryNativeHangTrackingIntegration::OnEndFrame()
{
	// A late frame must not rearm the watchdog after the app is suspended
	if (bAppIsActive && bAppIsForeground)
	{
		NativeImpl->HangTrackingHeartbeat();
	}
}

void FSentryNativeHangTrackingIntegration::OnWillDeactivate()
{
	bAppIsActive.AtomicSet(false);
	NativeImpl->PauseHangTracking();
}

void FSentryNativeHangTrackingIntegration::OnHasReactivated()
{
	bAppIsActive.AtomicSet(true);
}

void FSentryNativeHangTrackingIntegration::OnWillEnterBackground()
{
	bAppIsForeground.AtomicSet(false);
	NativeImpl->PauseHangTracking();
}

void FSentryNativeHangTrackingIntegration::OnHasEnteredForeground()
{
	bAppIsForeground.AtomicSet(true);
}

void FSentryNativeHangTrackingIntegration::OnPreLoadMap(const FString& MapName)
{
	NativeImpl->PauseHangTracking();
}

void FSentryNativeHangTrackingIntegration::OnSeamlessTravelTransition(UWorld* World)
{
	NativeImpl->PauseHangTracking();
}

void FSentryNativeHangTrackingIntegration::OnAsyncLoadingFlush()
{
	// Flushes requested by the game itself must still be reported as hangs
	if (IsInGameThread() && IsInBlockingLevelStreaming())
	{
		NativeImpl->PauseHangTracking();
	}
}

bool FSentryNativeHangTrackingIntegration::IsInBlockingLevelStreaming()
{
	if (!GEngine)
	{
		return false;
	}

	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		const UWorld* World = Context.World();
		if (!World)
		{
			continue;
		}

#if UE_VERSION_OLDER_THAN(5, 0, 0)
		if (World->FlushLevelStreamingType == EFlushLevelStreamingType::Full)
#else
		if (World->GetIsInBlockTillLevelStreamingCompleted())
#endif
		{
			return true;
		}
	}

	return false;
}
