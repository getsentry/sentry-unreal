// Copyright (c) 2025 Sentry. All Rights Reserved.

#pragma once

#include "AndroidSentryDataTypes.h"

#include "SentryDataTypes.h"

struct SentryJavaClasses
{
	// External Java classes
	const static FSentryJavaClass SentryBridgeJava;
	const static FSentryJavaClass Sentry;
	const static FSentryJavaClass Attachment;
	const static FSentryJavaClass Breadcrumb;
	const static FSentryJavaClass SentryEvent;
	const static FSentryJavaClass SentryId;
	const static FSentryJavaClass Scope;
	const static FSentryJavaClass ScopeImpl;
	const static FSentryJavaClass User;
	const static FSentryJavaClass Feedback;
	const static FSentryJavaClass Message;
	const static FSentryJavaClass SentryLevel;
	const static FSentryJavaClass SentryHint;
	const static FSentryJavaClass Transaction;
	const static FSentryJavaClass Span;
	const static FSentryJavaClass SpanStatus;
	const static FSentryJavaClass SamplingContext;
	const static FSentryJavaClass CustomSamplingContext;
	const static FSentryJavaClass TransactionContext;
	const static FSentryJavaClass TransactionOptions;
	const static FSentryJavaClass SentryTraceHeader;
	const static FSentryJavaClass BaggageHeader;
	const static FSentryJavaClass SentryLogEvent;
	const static FSentryJavaClass SentryLogLevel;
	const static FSentryJavaClass SentryMetricsEvent;
	const static FSentryJavaClass SentryLongDate;

	// System Java classes
	const static FSentryJavaClass ArrayList;
	const static FSentryJavaClass HashMap;
	const static FSentryJavaClass Map;
	const static FSentryJavaClass Set;
	const static FSentryJavaClass Iterator;
	const static FSentryJavaClass MapEntry;
	const static FSentryJavaClass List;
	const static FSentryJavaClass Double;
	const static FSentryJavaClass Integer;
	const static FSentryJavaClass Float;
	const static FSentryJavaClass Boolean;
	const static FSentryJavaClass String;

	// Java class references cache
	static void InitJavaClassRefsCache();
	static void ClearJavaClassRefsCache();

	static jclass GetCachedJavaClassRef(const FSentryJavaClass& ClassData);
	static jclass FindJavaClassRef(const FSentryJavaClass& ClassData);

	// Java enum constants cache (populated alongside the class references cache)
	static jobject GetCachedSentryLevelRef(ESentryLevel Level);
	static jobject GetCachedSentryLogLevelRef(ESentryLevel Level);
	static jobject GetCachedSpanStatusRef(ESentrySpanStatus Status);

private:
	static jobject FindStaticObjectFieldRef(const FSentryJavaClass& ClassData, const char* FieldName, const char* FieldSignature);

	static TMap<FName, jclass> JavaClassRefsCache;
	static TMap<ESentryLevel, jobject> SentryLevelRefsCache;
	static TMap<ESentryLevel, jobject> SentryLogLevelRefsCache;
	static TMap<ESentrySpanStatus, jobject> SpanStatusRefsCache;
};
