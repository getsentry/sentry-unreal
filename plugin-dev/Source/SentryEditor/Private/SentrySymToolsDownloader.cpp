// Copyright (c) 2025 Sentry. All Rights Reserved.

#include "SentrySymToolsDownloader.h"

#include "Misc/Paths.h"

const FName FSentrySymToolsDownloader::Id = TEXT("SymTools");

#if PLATFORM_WINDOWS
const FString FSentrySymToolsDownloader::SentryCliExecName = TEXT("sentry-windows-x64.exe");
#elif PLATFORM_MAC && PLATFORM_MAC_ARM64
const FString FSentrySymToolsDownloader::SentryCliExecName = TEXT("sentry-darwin-arm64");
#elif PLATFORM_MAC
const FString FSentrySymToolsDownloader::SentryCliExecName = TEXT("sentry-darwin-x64");
#elif PLATFORM_LINUX
const FString FSentrySymToolsDownloader::SentryCliExecName = TEXT("sentry-linux-x64");
#endif

static const TCHAR* SentryCliPropertiesFile = TEXT("sentry-cli.properties");

FText FSentrySymToolsDownloader::GetDisplayName() const
{
	return FText::FromString(TEXT("Sentry CLI"));
}

FText FSentrySymToolsDownloader::GetDescription() const
{
	return FText::FromString(SentryCliExecName);
}

FText FSentrySymToolsDownloader::GetMissingMessage() const
{
	return FText::FromString(TEXT("Sentry CLI is missing. Debug symbols can't be uploaded."));
}

FString FSentrySymToolsDownloader::GetVersion() const
{
	return ReadPluginProperty(SentryCliPropertiesFile, TEXT("version"));
}

TArray<FSentryDependencyArtifact> FSentrySymToolsDownloader::GetArtifacts() const
{
	TArray<FSentryDependencyArtifact> Artifacts;

	const FString Repo = ReadPluginProperty(SentryCliPropertiesFile, TEXT("repo"));
	const FString Version = GetVersion();

	if (Repo.IsEmpty() || Version.IsEmpty())
	{
		return Artifacts;
	}

	FSentryDependencyArtifact Artifact;
	Artifact.Url = FString::Printf(TEXT("%s/releases/download/%s/%s"), *Repo, *Version, *SentryCliExecName);
	Artifact.Targets.Add({ GetSentryCliPath(), true });
	Artifact.bExecutable = true;

	Artifacts.Add(Artifact);

	return Artifacts;
}

bool FSentrySymToolsDownloader::IsInstalled() const
{
	const FString SentryCliPath = GetSentryCliPath();
	return FPaths::FileExists(SentryCliPath) && HasExecutePermission(SentryCliPath);
}

FString FSentrySymToolsDownloader::GetSentryCliPath()
{
	return FPaths::Combine(GetPluginDir(), TEXT("Source"), TEXT("ThirdParty"), TEXT("CLI"), SentryCliExecName);
}
