// Copyright (c) 2026 Sentry. All Rights Reserved.

#pragma once

#include "Integrations/SentryIntegration.h"

#include "HAL/ThreadSafeBool.h"

class ISentrySubsystem;
class UWorld;

/**
 * Drives hang tracking of the underlying platform SDK: sends the per-frame heartbeat and pauses
 * tracking while the app is suspended and during map loads, seamless travel and blocking level
 * streaming, which stall the game thread for one long frame by design.
 */
class FSentryNativeHangTrackingIntegration final : public ISentryIntegration
{
public:
	explicit FSentryNativeHangTrackingIntegration(const TSharedRef<ISentrySubsystem>& InNativeImpl);

	virtual const TCHAR* GetName() const override { return TEXT("NativeHangTracking"); }

	virtual bool Setup(const USentrySettings& Settings) override;
	virtual void Teardown() override;

private:
	void OnEndFrame();
	void OnWillDeactivate();
	void OnHasReactivated();
	void OnWillEnterBackground();
	void OnHasEnteredForeground();
	void OnPreLoadMap(const FString& MapName);
	void OnSeamlessTravelTransition(UWorld* World);
	void OnAsyncLoadingFlush();

	static bool IsInBlockingLevelStreaming();

	TSharedRef<ISentrySubsystem> NativeImpl;

	FThreadSafeBool bAppIsActive;
	FThreadSafeBool bAppIsForeground;
};
