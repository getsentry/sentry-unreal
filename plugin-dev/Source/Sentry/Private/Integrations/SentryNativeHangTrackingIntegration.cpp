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

	FCoreUObjectDelegates::PreLoadMap.AddRaw(this, &FSentryNativeHangTrackingIntegration::OnPreLoadMap);
	FCoreDelegates::OnAsyncLoadingFlush.AddRaw(this, &FSentryNativeHangTrackingIntegration::OnAsyncLoadingFlush);
	FWorldDelegates::OnSeamlessTravelTransition.AddRaw(this, &FSentryNativeHangTrackingIntegration::OnSeamlessTravelTransition);

	return true;
}

void FSentryNativeHangTrackingIntegration::Teardown()
{
	FCoreUObjectDelegates::PreLoadMap.RemoveAll(this);
	FCoreDelegates::OnAsyncLoadingFlush.RemoveAll(this);
	FWorldDelegates::OnSeamlessTravelTransition.RemoveAll(this);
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
