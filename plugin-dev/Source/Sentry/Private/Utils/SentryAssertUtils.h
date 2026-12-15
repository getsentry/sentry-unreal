// Copyright (c) 2026 Sentry. All Rights Reserved.

#pragma once

#include "Containers/UnrealString.h"
#include "CoreTypes.h"

class SentryAssertUtils
{
public:
	static constexpr int32 MaxAssertMessageLength = 1024;

	/** Normalizes the text of a failed assertion: drops trailing stack frames, trims whitespace and limits the length. */
	static FString FormatAssertMessage(const FString& Message);

private:
	static bool IsStackFrameLine(const FString& Line);
};
