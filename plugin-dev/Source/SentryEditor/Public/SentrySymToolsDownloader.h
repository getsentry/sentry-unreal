// Copyright (c) 2025 Sentry. All Rights Reserved.

#pragma once

#include "SentryDependencyDownloader.h"

class SENTRYEDITOR_API FSentrySymToolsDownloader : public FSentryDependencyDownloader
{
public:
	static const FName Id;

	virtual FName GetId() const override { return Id; }
	virtual FText GetDisplayName() const override;
	virtual FText GetDescription() const override;
	virtual FText GetMissingMessage() const override;
	virtual FString GetVersion() const override;

protected:
	virtual TArray<FSentryDependencyArtifact> GetArtifacts() const override;
	virtual bool IsInstalled() const override;

private:
	static FString GetSentryCliPath();

	const static FString SentryCliExecName;
};
