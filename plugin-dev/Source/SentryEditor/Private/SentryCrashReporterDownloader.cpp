// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "SentryCrashReporterDownloader.h"
#include "SentryModule.h"

#include "Misc/Paths.h"

const FName FSentryCrashReporterDownloader::Id = TEXT("CrashReporter");

const FSentryCrashReporterDownloader::FPlatform FSentryCrashReporterDownloader::Platforms[] = {
	{ TEXT("Win64"), TEXT("win-x64") },
	{ TEXT("WinArm64"), TEXT("win-arm64") }
};

const FString FSentryCrashReporterDownloader::CrashReporterExecName = TEXT("Sentry.CrashReporter.exe");

static const TCHAR* CrashReporterPropertiesFile = TEXT("sentry-crash-reporter.properties");

FText FSentryCrashReporterDownloader::GetDisplayName() const
{
	return FText::FromString(TEXT("Sentry Crash Reporter"));
}

FText FSentryCrashReporterDownloader::GetDescription() const
{
	return FText::FromString(TEXT("Sentry.CrashReporter"));
}

FText FSentryCrashReporterDownloader::GetMissingMessage() const
{
	return FText::FromString(TEXT("Sentry Crash Reporter executables are missing."));
}

FString FSentryCrashReporterDownloader::GetVersion() const
{
	return ReadPluginProperty(CrashReporterPropertiesFile, TEXT("version"));
}

TArray<FSentryDependencyArtifact> FSentryCrashReporterDownloader::GetArtifacts() const
{
	TArray<FSentryDependencyArtifact> Artifacts;

	const FString Repo = ReadPluginProperty(CrashReporterPropertiesFile, TEXT("repo"));
	const FString Version = GetVersion();

	if (Repo.IsEmpty() || Version.IsEmpty())
	{
		return Artifacts;
	}

	for (const FPlatform& Platform : Platforms)
	{
		FSentryDependencyArtifact Artifact;
		Artifact.Url = FString::Printf(TEXT("%s/releases/download/%s/sentry-desktop-crash-reporter-%s-%s.exe"), *Repo, *Version, *Version, Platform.RuntimeId);
		Artifact.TargetPaths.Add(GetThirdPartyPath(Platform.Name));
		Artifact.TargetPaths.Add(GetBinariesPath(Platform.Name));

		Artifacts.Add(Artifact);
	}

	return Artifacts;
}

bool FSentryCrashReporterDownloader::IsInstalled() const
{
	// ThirdParty copies are staged into packaged builds while the editor uses the one in its own Binaries directory at runtime
	for (const FPlatform& Platform : Platforms)
	{
		if (!FPaths::FileExists(GetThirdPartyPath(Platform.Name)))
		{
			return false;
		}
	}

	return FPaths::FileExists(FPaths::Combine(FSentryModule::Get().GetBinariesPath(), CrashReporterExecName));
}

bool FSentryCrashReporterDownloader::ReadInstalledVersion(FString& OutVersion) const
{
	TArray<FString> ExecPaths;

	for (const FPlatform& Platform : Platforms)
	{
		ExecPaths.Add(GetThirdPartyPath(Platform.Name));
	}

	ExecPaths.Add(FPaths::Combine(FSentryModule::Get().GetBinariesPath(), CrashReporterExecName));

	const FString ExpectedVersion = GetVersion();

	// Stops at the first executable with an unexpected version so that it's the one reported
	for (const FString& ExecPath : ExecPaths)
	{
		OutVersion = ReadFileVersion(ExecPath);

		if (OutVersion != ExpectedVersion)
		{
			break;
		}
	}

	return true;
}

FString FSentryCrashReporterDownloader::GetThirdPartyPath(const FString& Platform)
{
	return FPaths::Combine(GetPluginDir(), TEXT("Source"), TEXT("ThirdParty"), Platform, CrashReporterExecName);
}

FString FSentryCrashReporterDownloader::GetBinariesPath(const FString& Platform)
{
	return FPaths::Combine(GetPluginDir(), TEXT("Binaries"), Platform, CrashReporterExecName);
}
