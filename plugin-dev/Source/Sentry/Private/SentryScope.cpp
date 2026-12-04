// Copyright (c) 2025 Sentry. All Rights Reserved.

#include "SentryScope.h"
#include "SentryAttachment.h"
#include "SentryBreadcrumb.h"

#include "HAL/PlatformSentryScope.h"

void USentryScope::Initialize()
{
	NativeImpl = MakeShareable(new FPlatformSentryScope);
}

void USentryScope::AddBreadcrumb(USentryBreadcrumb* Breadcrumb)
{
	if (!NativeImpl)
		return;

	NativeImpl->AddBreadcrumb(Breadcrumb->GetNativeObject());
}

void USentryScope::ClearBreadcrumbs()
{
	if (!NativeImpl)
		return;

	NativeImpl->ClearBreadcrumbs();
}

void USentryScope::AddAttachment(USentryAttachment* Attachment)
{
	if (!NativeImpl)
		return;

	NativeImpl->AddAttachment(Attachment->GetNativeObject());
}

void USentryScope::ClearAttachments()
{
	if (!NativeImpl)
		return;

	NativeImpl->ClearAttachments();
}

void USentryScope::SetTag(const FString& Key, const FString& Value)
{
	if (!NativeImpl)
		return;

	NativeImpl->SetTag(Key, Value);
}

void USentryScope::RemoveTag(const FString& Key)
{
	if (!NativeImpl)
		return;

	NativeImpl->RemoveTag(Key);
}

void USentryScope::SetTags(const TMap<FString, FString>& Tags)
{
	if (!NativeImpl)
		return;

	NativeImpl->SetTags(Tags);
}

void USentryScope::SetFingerprint(const TArray<FString>& Fingerprint)
{
	if (!NativeImpl)
		return;

	NativeImpl->SetFingerprint(Fingerprint);
}

void USentryScope::SetLevel(ESentryLevel Level)
{
	if (!NativeImpl)
		return;

	NativeImpl->SetLevel(Level);
}

void USentryScope::SetContext(const FString& Key, const TMap<FString, FSentryVariant>& Values)
{
	if (!NativeImpl)
		return;

	NativeImpl->SetContext(Key, Values);
}

void USentryScope::RemoveContext(const FString& Key)
{
	if (!NativeImpl)
		return;

	NativeImpl->RemoveContext(Key);
}

void USentryScope::SetExtra(const FString& Key, const FSentryVariant& Value)
{
	if (!NativeImpl)
		return;

	NativeImpl->SetExtra(Key, Value);
}

void USentryScope::RemoveExtra(const FString& Key)
{
	if (!NativeImpl)
		return;

	NativeImpl->RemoveExtra(Key);
}

void USentryScope::SetExtras(const TMap<FString, FSentryVariant>& Extras)
{
	if (!NativeImpl)
		return;

	NativeImpl->SetExtras(Extras);
}

void USentryScope::Clear()
{
	if (!NativeImpl)
		return;

	NativeImpl->Clear();
}
