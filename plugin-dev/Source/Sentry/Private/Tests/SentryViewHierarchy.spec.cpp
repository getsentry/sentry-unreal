// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "SentryTests.h"

#if WITH_AUTOMATION_TESTS && USE_SENTRY_NATIVE

#include "GenericPlatform/GenericPlatformSentryAttachment.h"
#include "GenericPlatform/SentryViewHierarchy.h"

#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

BEGIN_DEFINE_SPEC(SentryViewHierarchySpec, "Sentry.SentryViewHierarchy", EAutomationTestFlags::ProductFilter | SentryApplicationContextMask)
END_DEFINE_SPEC(SentryViewHierarchySpec)

void SentryViewHierarchySpec::Define()
{
	It("has no attachment before the first snapshot", [this]()
	{
		FSentryViewHierarchy Hierarchy;
		TestFalse("Snapshot", Hierarchy.TryGetSnapshot().IsValid());
	});

	It("captures visible widget types without their text", [this]()
	{
		TSharedRef<STextBlock> Label = SNew(STextBlock).Text(FText::FromString(TEXT("private label")));
		TSharedRef<SBox> Root = SNew(SBox)[Label];
		auto Attachment = FSentryViewHierarchy::Capture(Root.Get());
		if (!TestTrue("Has a snapshot", Attachment.IsValid()))
		{
			return;
		}

		TestEqual("Filename", Attachment->GetFilename(), TEXT("view-hierarchy.json"));
		TestEqual("Content type", Attachment->GetContentType(), TEXT("application/json"));
		TestEqual("Attachment type", Attachment->GetAttachmentType(), TEXT("event.view_hierarchy"));

		TArray<uint8> Bytes = Attachment->GetData();
		Bytes.Add(0);
		const FString Json = UTF8_TO_TCHAR(reinterpret_cast<const char*>(Bytes.GetData()));
		TestFalse("No widget text", Json.Contains(TEXT("private label")));
		TSharedPtr<FJsonObject> Payload;
		if (!TestTrue("Valid JSON", FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Payload)))
		{
			return;
		}

		TestEqual("Rendering system", Payload->GetStringField(TEXT("rendering_system")), TEXT("slate"));
		const auto& Windows = Payload->GetArrayField(TEXT("windows"));
		if (TestEqual("One viewport", Windows.Num(), 1))
		{
			const auto& Children = Windows[0]->AsObject()->GetArrayField(TEXT("children"));
			if (TestEqual("One child", Children.Num(), 1))
			{
				TestEqual("Label type", Children[0]->AsObject()->GetStringField(TEXT("type")), TEXT("STextBlock"));
			}
		}

		Root->SetVisibility(EVisibility::Collapsed);
		TestFalse("Collapsed viewport", FSentryViewHierarchy::Capture(Root.Get()).IsValid());
	});
}

#endif
