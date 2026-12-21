// Copyright (c) 2025 Sentry. All Rights Reserved.

#include "SentrySpan.h"
#include "SentryDefines.h"

#include "HAL/PlatformSentrySpan.h"

USentrySpan* USentrySpan::StartChild(const FString& Operation, const FString& Description, bool BindToScope)
{
	if (!NativeImpl || NativeImpl->IsFinished())
		return nullptr;

	if (TSharedPtr<ISentrySpan> ChildSpan = NativeImpl->StartChild(Operation, Description, BindToScope))
	{
		return USentrySpan::Create(ChildSpan);
	}
	else
	{
		UE_LOG(LogSentrySdk, Error, TEXT("Received invalid span after attempting to start child on span"));
		return nullptr;
	}
}

USentrySpan* USentrySpan::StartChildWithTimestamp(const FString& Operation, const FString& Description, int64 Timestamp, bool BindToScope)
{
	if (!NativeImpl || NativeImpl->IsFinished())
		return nullptr;

	if (TSharedPtr<ISentrySpan> ChildSpan = NativeImpl->StartChildWithTimestamp(Operation, Description, Timestamp, BindToScope))
	{
		return USentrySpan::Create(ChildSpan);
	}
	else
	{
		UE_LOG(LogSentrySdk, Error, TEXT("Received invalid span after attempting to start child with timestamp on span"));
		return nullptr;
	}
}

void USentrySpan::Finish()
{
	if (!NativeImpl || NativeImpl->IsFinished())
		return;

	NativeImpl->Finish();
}

void USentrySpan::FinishWithTimestamp(int64 Timestamp)
{
	if (!NativeImpl || NativeImpl->IsFinished())
		return;

	NativeImpl->FinishWithTimestamp(Timestamp);
}

bool USentrySpan::IsFinished() const
{
	if (!NativeImpl)
		return false;

	return NativeImpl->IsFinished();
}

void USentrySpan::SetStatus(ESentrySpanStatus Status)
{
	if (!NativeImpl || NativeImpl->IsFinished())
		return;

	NativeImpl->SetStatus(Status);
}

void USentrySpan::SetTag(const FString& key, const FString& value)
{
	if (!NativeImpl || NativeImpl->IsFinished())
		return;

	NativeImpl->SetTag(key, value);
}

void USentrySpan::RemoveTag(const FString& key)
{
	if (!NativeImpl || NativeImpl->IsFinished())
		return;

	NativeImpl->RemoveTag(key);
}

void USentrySpan::SetData(const FString& key, const TMap<FString, FSentryVariant>& values)
{
	if (!NativeImpl || NativeImpl->IsFinished())
		return;

	NativeImpl->SetData(key, values);
}

void USentrySpan::RemoveData(const FString& key)
{
	if (!NativeImpl || NativeImpl->IsFinished())
		return;

	NativeImpl->RemoveData(key);
}

void USentrySpan::GetTrace(FString& name, FString& value)
{
	if (!NativeImpl || NativeImpl->IsFinished())
		return;

	NativeImpl->GetTrace(name, value);
}

TMap<FString, FString> USentrySpan::GetTraceHeaders()
{
	if (!NativeImpl || NativeImpl->IsFinished())
		return TMap<FString, FString>();

	return NativeImpl->GetTraceHeaders();
}
