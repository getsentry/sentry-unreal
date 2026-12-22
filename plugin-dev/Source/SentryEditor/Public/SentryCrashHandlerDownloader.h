// Copyright (c) 2026 Sentry. All Rights Reserved.

#pragma once

#include "SentryDependencyDownloader.h"

class SENTRYEDITOR_API FSentryCrashHandlerDownloader : public FSentryDependencyDownloader
{
public:
	static const FName Id;

	virtual FName GetId() const override { return Id; }
	virtual FText GetDisplayName() const override;
	virtual FText GetDescription() const override;
	virtual FText GetMissingMessage() const override;
	virtual FString GetVersion() const override;
	virtual bool IsRestartRequired() const override { return true; }

protected:
	virtual TArray<FSentryDependencyArtifact> GetArtifacts() const override;
	virtual bool IsInstalled() const override;
	virtual bool ReadInstalledVersion(FString& OutVersion) const override;

private:
	struct FPlatform
	{
		const TCHAR* Name;
		const TCHAR* RuntimeId;
	};

	struct FHandler
	{
		const TCHAR* Name;
		const TCHAR* Backend;
	};

	static FString GetThirdPartyPath(const FPlatform& Platform, const FHandler& Handler);
	static FString GetBinariesPath(const FPlatform& Platform, const FHandler& Handler);
	static FString GetActiveHandlerPath();

	static const FPlatform Platforms[];
	static const FHandler Handlers[];
};
