// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "Integrations/SentryEngineHangTrackingIntegration.h"

#include "SentrySettings.h"

#include "HangTracking/SentryHangWatcher.h"
#include "Interface/SentrySubsystemInterface.h"

FSentryEngineHangTrackingIntegration::FSentryEngineHangTrackingIntegration(const TSharedRef<ISentrySubsystem>& InNativeImpl)
	: NativeImpl(InNativeImpl)
{
}

bool FSentryEngineHangTrackingIntegration::Setup(const USentrySettings& Settings)
{
	if (!Settings.EnableHangTracking || !NativeImpl->IsHangTrackingSupported() || NativeImpl->IsNativeHangTrackingEnabled())
	{
		return false;
	}

	HangWatcher = MakeShared<FSentryHangWatcher>(Settings.HangTimeoutDuration);

	// Called from the watcher thread
	HangWatcher->OnHangDetected.BindLambda([NativeImpl = NativeImpl](uint32 HungThreadId, double HangDuration)
	{
		NativeImpl->CaptureHang(HungThreadId);
	});

	return HangWatcher->Start();
}

void FSentryEngineHangTrackingIntegration::Teardown()
{
	if (HangWatcher.IsValid())
	{
		// Joins the watcher thread so no hangs can be reported afterwards
		HangWatcher->Stop();
		HangWatcher.Reset();
	}
}
