// Copyright (c) 2026 Sentry. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#if USE_SENTRY_NATIVE

class FGenericPlatformSentryAttachment;
class SWidget;

/** Samples the game viewport on the game thread. The crash handler only reads a completed snapshot. */
class FSentryViewHierarchy
{
public:
	void OnEndFrame();
	TSharedPtr<FGenericPlatformSentryAttachment> TryGetSnapshot();

	static TSharedPtr<FGenericPlatformSentryAttachment> Capture(SWidget& Root);

private:
	double NextCaptureTime = 0.0;
	FRWLock SnapshotLock;
	TSharedPtr<FGenericPlatformSentryAttachment> Snapshot;
};

#endif
