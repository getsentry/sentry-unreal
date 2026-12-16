// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "Utils/SentryAssertUtils.h"

#include "Misc/CString.h"
#include "Misc/Parse.h"

FString SentryAssertUtils::FormatAssertMessage(const FString& Message)
{
	TArray<FString> Lines;
	Message.Replace(TEXT("\r\n"), TEXT("\n")).ParseIntoArray(Lines, TEXT("\n"), false);

	FString Result;
	for (const FString& Line : Lines)
	{
		if (IsStackFrameLine(Line))
		{
			break;
		}

		if (!Result.IsEmpty())
		{
			Result.AppendChar(TEXT('\n'));
		}

		Result.Append(Line.TrimEnd());
	}

	Result.TrimStartAndEndInline();

	if (Result.Len() > MaxAssertMessageLength)
	{
		int32 CutLength = MaxAssertMessageLength;
		const uint32 LastChar = static_cast<uint32>(Result[CutLength - 1]);
		if (LastChar >= 0xD800 && LastChar <= 0xDBFF)
		{
			--CutLength;
		}

		Result.LeftInline(CutLength);
	}

	return Result;
}

bool SentryAssertUtils::IsStackFrameLine(const FString& Line)
{
	// Fatal errors on some platforms append raw frames to the message, e.g. "0x00007ff6a1b2c3d4 MyGame.exe!Func() [File.cpp:12]"
	const TCHAR* Cursor = *Line;
	FString Address, Symbol;
	FParse::Token(Cursor, Address, false);
	FParse::Token(Cursor, Symbol, false);

	if (Address.Len() < 10 || !Address.StartsWith(TEXT("0x")) || !Symbol.Contains(TEXT("!")))
	{
		return false;
	}

	for (int32 Index = 2; Index < Address.Len(); ++Index)
	{
		if (!FChar::IsHexDigit(Address[Index]))
		{
			return false;
		}
	}

	return true;
}
