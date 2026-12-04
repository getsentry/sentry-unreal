// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "SentryEditorSubsystem.h"
#include "SentryDependencyManager.h"

void USentryEditorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	DependencyManager = MakeShared<FSentryDependencyManager>();
}

void USentryEditorSubsystem::Deinitialize()
{
	DependencyManager.Reset();

	Super::Deinitialize();
}
