// Copyright (c) 2025 Sentry. All Rights Reserved.

#include "SentryScope.h"
#include "SentryTests.h"

#include "SentryDataTypes.h"

#include "Misc/AutomationTest.h"

#include "HAL/PlatformSentryScope.h"
#include "Interface/SentryScopeInterface.h"

#if WITH_AUTOMATION_TESTS

BEGIN_DEFINE_SPEC(SentryScopeSpec, "Sentry.SentryScope", EAutomationTestFlags::ProductFilter | SentryApplicationContextMask)
	USentryScope* SentryScope;
	TSharedPtr<ISentryScope> ScopeImpl;
	FString TestDist;
	FString TestEnvironment;
	TMap<FString, FString> TestTags;
	TMap<FString, FSentryVariant> TestExtras;
	TMap<FString, FSentryVariant> TestContext;
	TArray<FString> TestFingerprint;
END_DEFINE_SPEC(SentryScopeSpec)

void SentryScopeSpec::Define()
{
	BeforeEach([this]()
	{
		ScopeImpl = MakeShareable(new FPlatformSentryScope);
		SentryScope = USentryScope::Create(ScopeImpl);

		TestTags.Add(TEXT("TagsKey1"), TEXT("TagsVal1"));
		TestTags.Add(TEXT("TagsKey2"), TEXT("TagsVal2"));

		TestExtras.Add(TEXT("ExtrasKey1"), TEXT("ExtrasVal1"));
		TestExtras.Add(TEXT("ExtrasKey2"), TEXT("ExtrasVal2"));

		TestContext.Add(TEXT("ContextKey1"), TEXT("ContextVal1"));
		TestContext.Add(TEXT("ContextKey2"), TEXT("ContextVal2"));

		TestFingerprint.Add(TEXT("F1"));
		TestFingerprint.Add(TEXT("F2"));
		TestFingerprint.Add(TEXT("F3"));
	});

	Describe("Scope tags", [this]()
	{
		It("should persist value when single item set", [this]()
		{
			SentryScope->SetTag(TEXT("Key1"), TEXT("Val1"));

			TestEqual("Tag exists", ScopeImpl->GetTag(TEXT("Key1")), TEXT("Val1"));
		});

		It("should persist value when multiple items set", [this]()
		{
			SentryScope->SetTags(TestTags);

			TMap<FString, FString> ReceivedTags = ScopeImpl->GetTags();
			TestEqual("Tag 1 exists", ReceivedTags[TEXT("TagsKey1")], TestTags[TEXT("TagsKey1")]);
			TestEqual("Tag 2 exists", ReceivedTags[TEXT("TagsKey2")], TestTags[TEXT("TagsKey2")]);
		});

		It("should be removable", [this]()
		{
			SentryScope->SetTag(TEXT("Key1"), TEXT("Val1"));

			SentryScope->RemoveTag(TEXT("Key1"));

			TestEqual("Tag removed", ScopeImpl->GetTag(TEXT("Key1")), TEXT(""));
		});
	});

	Describe("Scope contexts", [this]()
	{
		It("should persist their values", [this]()
		{
			TMap<FString, FSentryVariant> NonExistingContext;
			TestFalse("No context with given key available before it was added", ScopeImpl->TryGetContext(TEXT("TestContext"), NonExistingContext));

			SentryScope->SetContext(TEXT("TestContext"), TestContext);

			TMap<FString, FSentryVariant> RetrievedContext = ScopeImpl->GetContext(TEXT("TestContext"));

			TestEqual("Scope context retains all values", RetrievedContext.Num(), 2);
			TestEqual("Scope context 1", RetrievedContext[TEXT("ContextKey1")], TestContext[TEXT("ContextKey1")]);
			TestEqual("Scope context 2", RetrievedContext[TEXT("ContextKey2")], TestContext[TEXT("ContextKey2")]);

			SentryScope->RemoveContext(TEXT("TestContext"));
			TestFalse("No context with given key available after it was removed", ScopeImpl->TryGetContext(TEXT("TestContext"), NonExistingContext));
		});
	});

	Describe("Scope extras", [this]()
	{
		It("should persist value when single item set", [this]()
		{
			SentryScope->SetExtra(TEXT("Key1"), TEXT("Val1"));

			TestEqual("Extra value exists", ScopeImpl->GetExtra(TEXT("Key1")).GetValue<FString>(), TEXT("Val1"));
		});

		It("should persist value when multiple items set", [this]()
		{
			SentryScope->SetExtras(TestExtras);

			TMap<FString, FSentryVariant> ReceivedExtras = ScopeImpl->GetExtras();
			TestEqual("Extra 1 exists", ReceivedExtras[TEXT("ExtrasKey1")], TestExtras[TEXT("ExtrasKey1")]);
			TestEqual("Extra 2 exists", ReceivedExtras[TEXT("ExtrasKey2")], TestExtras[TEXT("ExtrasKey2")]);
		});

		It("should be removable", [this]()
		{
			SentryScope->SetTag(TEXT("Key1"), TEXT("Val1"));

			SentryScope->RemoveTag(TEXT("Key1"));

			TestEqual("Extra value removed", ScopeImpl->GetTag(TEXT("Key1")), TEXT(""));
		});
	});

	Describe("Scope params", [this]()
	{
		It("should persist their values", [this]()
		{
			SentryScope->SetFingerprint(TestFingerprint);

			TestEqual("Scope fingerprint", ScopeImpl->GetFingerprint(), TestFingerprint);
		});
	});

	Describe("Scope params", [this]()
	{
		It("should be possible to clear", [this]()
		{
			SentryScope->SetFingerprint(TestFingerprint);
			SentryScope->SetTags(TestTags);
			SentryScope->SetExtras(TestExtras);

			SentryScope->Clear();

			TestTrue("Scope fingerprint", ScopeImpl->GetFingerprint().Num() == 0);
			TestTrue("Scope tags", ScopeImpl->GetTags().Num() == 0);
			TestTrue("Scope extras", ScopeImpl->GetExtras().Num() == 0);
		});
	});

	Describe("Scope extras with empty value", [this]()
	{
		It("should not affect other extras", [this]()
		{
			SentryScope->SetExtra(TEXT("EmptyKey"), FSentryVariant());
			SentryScope->SetExtra(TEXT("ValidKey"), TEXT("ValidVal"));

			TestEqual("Valid extra retains its value", ScopeImpl->GetExtra(TEXT("ValidKey")).GetValue<FString>(), TEXT("ValidVal"));
		});
	});
}

#endif
