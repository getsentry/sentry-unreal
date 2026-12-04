// Copyright (c) 2026 Sentry. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "EditorSubsystem.h"

#include "SentryEditorSubsystem.generated.h"

class FSentryDependencyManager;

/**
 * Editor-wide Sentry plugin state that has to outlive individual editor windows.
 */
UCLASS()
class SENTRYEDITOR_API USentryEditorSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Gets the manager of the plugin runtime dependencies, valid while the subsystem is initialized. */
	TSharedPtr<FSentryDependencyManager> GetDependencyManager() const { return DependencyManager; }

private:
	TSharedPtr<FSentryDependencyManager> DependencyManager;
};
