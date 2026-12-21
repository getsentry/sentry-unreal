// Copyright (c) 2025 Sentry. All Rights Reserved.

#pragma once

#if !USE_SENTRY_NATIVE

#include "Interface/SentryTransactionInterface.h"

@class SentryObjCSpan;

class FAppleSentryTransaction : public ISentryTransaction
{
public:
	FAppleSentryTransaction(SentryObjCSpan* transaction);
	virtual ~FAppleSentryTransaction() override;

	SentryObjCSpan* GetNativeObject();

	virtual TSharedPtr<ISentrySpan> StartChildSpan(const FString& operation, const FString& desctiption, bool bindToScope) override;
	virtual TSharedPtr<ISentrySpan> StartChildSpanWithTimestamp(const FString& operation, const FString& desctiption, int64 timestamp, bool bindToScope) override;
	virtual void Finish() override;
	virtual void FinishWithTimestamp(int64 timestamp) override;
	virtual bool IsFinished() const override;
	virtual void SetStatus(ESentrySpanStatus status) override;
	virtual void SetName(const FString& name) override;
	virtual void SetTag(const FString& key, const FString& value) override;
	virtual void RemoveTag(const FString& key) override;
	virtual void SetData(const FString& key, const TMap<FString, FSentryVariant>& values) override;
	virtual void RemoveData(const FString& key) override;
	virtual void GetTrace(FString& name, FString& value) override;
	virtual TMap<FString, FString> GetTraceHeaders() override;

private:
	SentryObjCSpan* TransactionApple;
};

typedef FAppleSentryTransaction FPlatformSentryTransaction;

#endif // !USE_SENTRY_NATIVE
