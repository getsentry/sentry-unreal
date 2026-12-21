// Copyright (c) 2025 Sentry. All Rights Reserved.

#pragma once

#if !USE_SENTRY_NATIVE

#include "Interface/SentrySpanInterface.h"

@class SentryObjCSpan;

class FAppleSentrySpan : public ISentrySpan
{
public:
	FAppleSentrySpan(SentryObjCSpan* span);
	virtual ~FAppleSentrySpan() override;

	SentryObjCSpan* GetNativeObject();

	virtual TSharedPtr<ISentrySpan> StartChild(const FString& operation, const FString& desctiption, bool bindToScope) override;
	virtual TSharedPtr<ISentrySpan> StartChildWithTimestamp(const FString& operation, const FString& desctiption, int64 timestamp, bool bindToScope) override;
	virtual void Finish() override;
	virtual void FinishWithTimestamp(int64 timestamp) override;
	virtual bool IsFinished() const override;
	virtual void SetStatus(ESentrySpanStatus status) override;
	virtual void SetTag(const FString& key, const FString& value) override;
	virtual void RemoveTag(const FString& key) override;
	virtual void SetData(const FString& key, const TMap<FString, FSentryVariant>& values) override;
	virtual void RemoveData(const FString& key) override;
	virtual void GetTrace(FString& name, FString& value) override;
	virtual TMap<FString, FString> GetTraceHeaders() override;

private:
	SentryObjCSpan* SpanApple;
};

typedef FAppleSentrySpan FPlatformSentrySpan;

#endif // !USE_SENTRY_NATIVE
