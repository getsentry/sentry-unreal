// Copyright (c) 2026 Sentry. All Rights Reserved.

#pragma once

#include "Integrations/SentryIntegration.h"

class ISentrySubsystem;

/**
 * Pauses hang tracking of the underlying platform SDK during map loads and blocking
 * level streaming, which stall the game thread for one long frame by design.
 */
class FSentryNativeHangTrackingIntegration final : public ISentryIntegration
{
public:
	explicit FSentryNativeHangTrackingIntegration(const TSharedRef<ISentrySubsystem>& InNativeImpl);

	virtual const TCHAR* GetName() const override { return TEXT("NativeHangTracking"); }

	virtual bool Setup(const USentrySettings& Settings) override;
	virtual void Teardown() override;

private:
	void OnPreLoadMap(const FString& MapName);
	void OnAsyncLoadingFlush();

	static bool IsInBlockingLevelStreaming();

	TSharedRef<ISentrySubsystem> NativeImpl;
};
