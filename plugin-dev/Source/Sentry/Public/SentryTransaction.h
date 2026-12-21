// Copyright (c) 2025 Sentry. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SentryDataTypes.h"
#include "SentryImplWrapper.h"
#include "SentryVariant.h"

#include "SentryTransaction.generated.h"

class ISentryTransaction;
class USentrySpan;

/**
 * Representation of an activity to measure or track.
 *
 * NOTE: USentryTransaction should not be constructed with NewObject<...>() etc., and should instead
 *       only be created by calling methods like StartTransaction(...) on USentrySubsystem.
 */
UCLASS(BlueprintType, NotBlueprintable, HideDropdown)
class SENTRY_API USentryTransaction : public UObject, public TSentryImplWrapper<ISentryTransaction, USentryTransaction>
{
	GENERATED_BODY()

public:
	/** Starts a new child span.
	 *
	 * @note: On Android, if the transaction is bound to scope
	 * the SDK will put the new child span on the scope as well.
	 */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	USentrySpan* StartChildSpan(const FString& Operation, const FString& Description, bool BindToScope = false);

	/** Starts a new child span with timestamp.
	 *
	 * @note: On Android, if the transaction is bound to scope
	 * the SDK will put the new child span on the scope as well.
	 */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	USentrySpan* StartChildSpanWithTimestamp(const FString& Operation, const FString& Description, int64 Timestamp, bool BindToScope = false);

	/** Finishes and sends a transaction to Sentry. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void Finish();

	/** Finishes with timestamp and sends a transaction to Sentry. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void FinishWithTimestamp(int64 Timestamp);

	/** Checks whether the transaction finished. */
	UFUNCTION(BlueprintPure, Category = "Sentry")
	bool IsFinished() const;

	/** Sets the outcome of the transaction. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void SetStatus(ESentrySpanStatus Status);

	/** Sets transactions name. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void SetName(const FString& name);

	/** Sets tag associated with the transaction. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void SetTag(const FString& key, const FString& value);

	/** Removes tag associated with the transaction. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void RemoveTag(const FString& key);

	/** Sets data associated with the transaction. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void SetData(const FString& key, const TMap<FString, FSentryVariant>& values);

	/** Removes data associated with the transaction. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void RemoveData(const FString& key);

	/** Gets trace information that could be sent as a `sentry-trace` header */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void GetTrace(FString& name, FString& value);

	/** Gets trace propagation headers (`sentry-trace`, `baggage`) that could be attached to outgoing requests. */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	TMap<FString, FString> GetTraceHeaders();
};
