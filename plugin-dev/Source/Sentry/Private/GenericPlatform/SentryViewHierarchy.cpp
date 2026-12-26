// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "SentryViewHierarchy.h"

#if USE_SENTRY_NATIVE

#include "GenericPlatformSentryAttachment.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/Children.h"
#include "Misc/ScopeRWLock.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonWriter.h"
#include "Widgets/SViewport.h"

namespace
{
using FHierarchyWriter = TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>;

void WriteWidget(FHierarchyWriter& Writer, SWidget& Widget, const FVector2D& Origin, int32 Depth, int32& Remaining)
{
	--Remaining;
	if (!Widget.GetVisibility().IsVisible())
	{
		return;
	}

	const FGeometry& Geometry = Widget.GetCachedGeometry();
	const FVector2D Position = FVector2D(Geometry.GetAbsolutePosition()) - Origin;
	const FVector2D Size = Geometry.GetAbsoluteSize();
	if (Position.ContainsNaN() || Size.ContainsNaN())
	{
		return;
	}

	// Never read labels, editable text, tooltips or widget names.
	Writer.WriteObjectStart();
	Writer.WriteValue(TEXT("type"), Widget.GetTypeAsString());
	Writer.WriteValue(TEXT("x"), Position.X);
	Writer.WriteValue(TEXT("y"), Position.Y);
	Writer.WriteValue(TEXT("width"), Size.X);
	Writer.WriteValue(TEXT("height"), Size.Y);

	FChildren* Children = Widget.GetChildren();
	if (Children && Children->Num() > 0 && Depth < 32 && Remaining > 0)
	{
		Writer.WriteArrayStart(TEXT("children"));
		for (int32 Index = 0; Index < Children->Num() && Remaining > 0; ++Index)
		{
			WriteWidget(Writer, Children->GetChildAt(Index).Get(), Origin, Depth + 1, Remaining);
		}
		Writer.WriteArrayEnd();
	}
	Writer.WriteObjectEnd();
}
}

TSharedPtr<FGenericPlatformSentryAttachment> FSentryViewHierarchy::Capture(SWidget& Root)
{
	if (!Root.GetVisibility().IsVisible())
	{
		return nullptr;
	}

	FString Json;
	auto Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json);
	Writer->WriteObjectStart();
	Writer->WriteValue(TEXT("rendering_system"), TEXT("slate"));
	Writer->WriteValue(TEXT("positioning"), TEXT("absolute"));
	Writer->WriteArrayStart(TEXT("windows"));
	int32 Remaining = 512;
	WriteWidget(Writer.Get(), Root, Root.GetCachedGeometry().GetAbsolutePosition(), 0, Remaining);
	Writer->WriteArrayEnd();
	Writer->WriteObjectEnd();
	if (!Writer->Close())
	{
		return nullptr;
	}

	FTCHARToUTF8 Utf8(*Json);
	TArray<uint8> Bytes;
	Bytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
	auto Attachment = MakeShared<FGenericPlatformSentryAttachment>(Bytes, TEXT("view-hierarchy.json"), TEXT("application/json"));
	Attachment->SetAttachmentType(UTF8_TO_TCHAR(SENTRY_ATTACHMENT_TYPE_VIEW_HIERARCHY));
	return Attachment;
}

void FSentryViewHierarchy::OnEndFrame()
{
	const double Now = FPlatformTime::Seconds();
	if (!IsInGameThread() || Now < NextCaptureTime)
	{
		return;
	}
	NextCaptureTime = Now + 1.0;

	TSharedPtr<FGenericPlatformSentryAttachment> NewSnapshot;
	if (FSlateApplication::IsInitialized() && GEngine && GEngine->GameViewport)
	{
		if (TSharedPtr<SViewport> Viewport = GEngine->GameViewport->GetGameViewportWidget())
		{
			NewSnapshot = Capture(*Viewport);
		}
	}

	FWriteScopeLock Lock(SnapshotLock);
	Swap(Snapshot, NewSnapshot);
}

TSharedPtr<FGenericPlatformSentryAttachment> FSentryViewHierarchy::TryGetSnapshot()
{
	// The crash may have interrupted the writer. Never wait for it to finish.
	if (!SnapshotLock.TryReadLock())
	{
		return nullptr;
	}

	TSharedPtr<FGenericPlatformSentryAttachment> Result = Snapshot;
	SnapshotLock.ReadUnlock();
	return Result;
}

#endif
