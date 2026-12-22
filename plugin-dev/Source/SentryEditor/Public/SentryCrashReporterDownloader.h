// Copyright (c) 2026 Sentry. All Rights Reserved.

#pragma once

#include "SentryDependencyDownloader.h"

class SENTRYEDITOR_API FSentryCrashReporterDownloader : public FSentryDependencyDownloader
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

	static FString GetThirdPartyPath(const FString& Platform);
	static FString GetBinariesPath(const FString& Platform);

	static const FPlatform Platforms[];

	const static FString CrashReporterExecName;
};
