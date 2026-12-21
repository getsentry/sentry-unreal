// Copyright (c) 2025 Sentry. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SentryDataTypes.h"
#include "SentryImplWrapper.h"
#include "SentryVariant.h"

#include "SentrySpan.generated.h"

class ISentrySpan;

/**
 * Unit of work within a transaction.
 *
 * NOTE: USentrySpan should not be constructed with NewObject<...>() etc., and should instead
 *       only be created by calling methods like StartChild(...) on this object or USentryTransaction.
 */
UCLASS(BlueprintType, NotBlueprintable, HideDropdown)
class SENTRY_API USentrySpan : public UObject, public TSentryImplWrapper<ISentrySpan, USentrySpan>
{
	GENERATED_BODY()

public:
	/** Starts a new child span.
	 *
	 * @note: On Android, if the span is bound to scope
	 * the SDK will put the new child span on the scope as well.
	 */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	USentrySpan* StartChild(const FString& Operation, const FString& Description, bool BindToScope = false);

	/** Starts a new child span with timestamp.
	 *
	 * @note: On Android, if the span is bound to scope
	 * the SDK will put the new child span on the scope as well.
	 */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	USentrySpan* StartChildWithTimestamp(const FString& Operation, const FString& Description, int64 Timestamp, bool BindToScope = false);

	/** Finishes and sends a span to Sentry. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void Finish();

	/** Finishes with timestamp and sends a span to Sentry. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void FinishWithTimestamp(int64 Timestamp);

	/** Checks whether the span finished. */
	UFUNCTION(BlueprintPure, Category = "Sentry")
	bool IsFinished() const;

	/** Sets the outcome of the span. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void SetStatus(ESentrySpanStatus Status);

	/** Sets tag associated with the span. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void SetTag(const FString& key, const FString& value);

	/** Removes tag associated with the span. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void RemoveTag(const FString& key);

	/** Sets data associated with the span. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void SetData(const FString& key, const TMap<FString, FSentryVariant>& values);

	/** Removes data associated with the span. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void RemoveData(const FString& key);

	/** Gets trace information that could be sent as a `sentry-trace` header */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void GetTrace(FString& name, FString& value);

	/** Gets trace propagation headers (`sentry-trace`, `baggage`) that could be attached to outgoing requests. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	TMap<FString, FString> GetTraceHeaders();
};
