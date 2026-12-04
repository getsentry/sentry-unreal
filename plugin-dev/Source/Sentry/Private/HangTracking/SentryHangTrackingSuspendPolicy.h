// Copyright (c) 2026 Sentry. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** App lifecycle events that suspend native hang tracking */
enum class ESentryHangTrackingSuspendPolicy : uint8
{
	None,
	Background,
	BackgroundAndDeactivation
};
