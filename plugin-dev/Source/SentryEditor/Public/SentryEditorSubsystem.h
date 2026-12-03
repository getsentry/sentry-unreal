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

	/**
	 * Checks whether all plugin runtime dependencies (crash handlers, Sentry Crash Reporter, Sentry CLI) are in place.
	 */
	UFUNCTION(BlueprintPure, Category = "Sentry")
	bool AreDependenciesReady() const;

	/**
	 * Starts downloading the plugin runtime dependencies which are missing. Downloads run in the background.
	 */
	UFUNCTION(BlueprintCallable, Category = "Sentry")
	void DownloadMissingDependencies();

private:
	TSharedPtr<FSentryDependencyManager> DependencyManager;
};
