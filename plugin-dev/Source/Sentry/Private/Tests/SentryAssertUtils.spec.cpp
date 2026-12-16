// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "SentryTests.h"

#include "Utils/SentryAssertUtils.h"

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS

BEGIN_DEFINE_SPEC(SentryAssertUtilsSpec, "Sentry.SentryAssertUtils", EAutomationTestFlags::ProductFilter | SentryApplicationContextMask)
END_DEFINE_SPEC(SentryAssertUtilsSpec)

void SentryAssertUtilsSpec::Define()
{
	Describe("FormatAssertMessage", [this]()
	{
		It("should keep the expression, location and description of an assertion", [this]()
		{
			const FString Message = TEXT("Assertion failed: Ptr != nullptr [File:D:/Game/Source/Game.cpp] [Line: 42] \nInvalid index 42 for array of size 10\n");

			TestEqual("Formatted message", SentryAssertUtils::FormatAssertMessage(Message),
				TEXT("Assertion failed: Ptr != nullptr [File:D:/Game/Source/Game.cpp] [Line: 42]\nInvalid index 42 for array of size 10"));
		});

		It("should normalize line endings and trim surrounding whitespace", [this]()
		{
			const FString Message = TEXT("\r\n  Fatal error: [File:Game.cpp] [Line: 7]  \r\nSomething went wrong\r\n\r\n");

			TestEqual("Formatted message", SentryAssertUtils::FormatAssertMessage(Message), TEXT("Fatal error: [File:Game.cpp] [Line: 7]\nSomething went wrong"));
		});

		It("should drop raw stack frames that follow the message", [this]()
		{
			const FString Message = TEXT("Fatal error: [File:Game.cpp] [Line: 7] \nSomething went wrong\n\n0x00000001052042b8 Game!Func() [Game.cpp:7]\n0x00000001052042c0 Game!Main() [Main.cpp:3]");

			TestEqual("Formatted message", SentryAssertUtils::FormatAssertMessage(Message), TEXT("Fatal error: [File:Game.cpp] [Line: 7]\nSomething went wrong"));
		});

		It("should keep description lines that start with a hex value", [this]()
		{
			const FString Message = TEXT("Assertion failed: Flags == 0 \n0x00000010 is not a valid flag\n0x7ff6a1b2c3d4 address is not aligned");

			TestEqual("Formatted message", SentryAssertUtils::FormatAssertMessage(Message),
				TEXT("Assertion failed: Flags == 0\n0x00000010 is not a valid flag\n0x7ff6a1b2c3d4 address is not aligned"));
		});

		It("should return an empty string for empty input", [this]()
		{
			TestTrue("Empty message", SentryAssertUtils::FormatAssertMessage(FString()).IsEmpty());
			TestTrue("Whitespace message", SentryAssertUtils::FormatAssertMessage(TEXT(" \r\n\t ")).IsEmpty());
		});

		It("should limit the message length", [this]()
		{
			const FString Message = FString::ChrN(SentryAssertUtils::MaxAssertMessageLength + 100, TEXT('a'));

			TestEqual("Formatted message length", SentryAssertUtils::FormatAssertMessage(Message).Len(), SentryAssertUtils::MaxAssertMessageLength);
		});

		It("should not split a surrogate pair when limiting the message length", [this]()
		{
			const FString Message = FString::ChrN(SentryAssertUtils::MaxAssertMessageLength - 1, TEXT('a')) + TEXT("🎮🎮");

			const FString Formatted = SentryAssertUtils::FormatAssertMessage(Message);

			if (sizeof(TCHAR) == 2)
			{
				TestEqual("Formatted message length", Formatted.Len(), SentryAssertUtils::MaxAssertMessageLength - 1);
			}
			else
			{
				TestEqual("Formatted message length", Formatted.Len(), SentryAssertUtils::MaxAssertMessageLength);
			}

			const uint32 LastChar = Formatted.IsEmpty() ? 0 : static_cast<uint32>(Formatted[Formatted.Len() - 1]);
			TestFalse("Ends with a high surrogate", LastChar >= 0xD800 && LastChar <= 0xDBFF);
		});

		It("should preserve non-ASCII characters", [this]()
		{
			const FString Message = TEXT("Assertion failed: Name.IsEmpty() \nНевірне ім'я: 用户🎮");

			TestEqual("Formatted message", SentryAssertUtils::FormatAssertMessage(Message), TEXT("Assertion failed: Name.IsEmpty()\nНевірне ім'я: 用户🎮"));
		});
	});
}

#endif
