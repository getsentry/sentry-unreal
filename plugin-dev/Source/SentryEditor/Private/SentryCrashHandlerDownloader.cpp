// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "SentryCrashHandlerDownloader.h"
#include "SentryModule.h"
#include "SentrySettings.h"

#include "Misc/Paths.h"

const FName FSentryCrashHandlerDownloader::Id = TEXT("CrashHandler");

const FSentryCrashHandlerDownloader::FPlatform FSentryCrashHandlerDownloader::Platforms[] = {
	{ TEXT("Win64"), TEXT("win-x64") },
	{ TEXT("WinArm64"), TEXT("win-arm64") }
};

const FSentryCrashHandlerDownloader::FHandler FSentryCrashHandlerDownloader::Handlers[] = {
	{ TEXT("crashpad_handler"), TEXT("Crashpad") },
	{ TEXT("sentry-crash"), TEXT("Native") }
};

static const TCHAR* CrashHandlerRepo = TEXT("https://github.com/getsentry/sentry-unreal");

FText FSentryCrashHandlerDownloader::GetDisplayName() const
{
	return FText::FromString(TEXT("Crash handlers"));
}

FText FSentryCrashHandlerDownloader::GetDescription() const
{
	return FText::FromString(TEXT("crashpad_handler, sentry-crash"));
}

FText FSentryCrashHandlerDownloader::GetMissingMessage() const
{
	return FText::FromString(TEXT("Crash handler executables are missing. Crash capturing is disabled."));
}

FString FSentryCrashHandlerDownloader::GetVersion() const
{
	// Handlers have to match the native SDK libraries the plugin is linked with
	return FSentryModule::GetNativeSdkVersion();
}

TArray<FSentryDependencyArtifact> FSentryCrashHandlerDownloader::GetArtifacts() const
{
	TArray<FSentryDependencyArtifact> Artifacts;

	// Handlers are published along with the plugin release which is built against the matching native SDK version
	const FString ReleaseTag = FSentryModule::Get().GetPluginVersion();

	if (ReleaseTag.IsEmpty())
	{
		return Artifacts;
	}

	for (const FPlatform& Platform : Platforms)
	{
		for (const FHandler& Handler : Handlers)
		{
			FSentryDependencyArtifact Artifact;
			Artifact.Url = FString::Printf(TEXT("%s/releases/download/%s/%s-%s.exe"), CrashHandlerRepo, *ReleaseTag, Handler.Name, Platform.RuntimeId);
			Artifact.TargetPaths.Add(GetThirdPartyPath(Platform, Handler));
			Artifact.TargetPaths.Add(GetBinariesPath(Platform, Handler));

			Artifacts.Add(Artifact);
		}
	}

	return Artifacts;
}

bool FSentryCrashHandlerDownloader::IsInstalled() const
{
	// ThirdParty copies are staged into packaged builds while the editor uses the one in its own Binaries directory at runtime
	for (const FPlatform& Platform : Platforms)
	{
		for (const FHandler& Handler : Handlers)
		{
			if (!FPaths::FileExists(GetThirdPartyPath(Platform, Handler)))
			{
				return false;
			}
		}
	}

	return FPaths::FileExists(GetActiveHandlerPath());
}

bool FSentryCrashHandlerDownloader::ReadInstalledVersion(FString& OutVersion) const
{
	TArray<FString> HandlerPaths;

	for (const FPlatform& Platform : Platforms)
	{
		for (const FHandler& Handler : Handlers)
		{
			HandlerPaths.Add(GetThirdPartyPath(Platform, Handler));
		}
	}

	HandlerPaths.Add(GetActiveHandlerPath());

	const FString ExpectedVersion = GetVersion();

	// The first handler of an unexpected version is the one to report
	for (const FString& HandlerPath : HandlerPaths)
	{
		OutVersion = ReadFileVersion(HandlerPath);

		if (OutVersion != ExpectedVersion)
		{
			break;
		}
	}

	return true;
}

FString FSentryCrashHandlerDownloader::GetThirdPartyPath(const FPlatform& Platform, const FHandler& Handler)
{
	return FPaths::Combine(GetPluginDir(), TEXT("Source"), TEXT("ThirdParty"), Platform.Name, Handler.Backend, TEXT("bin"), FString(Handler.Name) + TEXT(".exe"));
}

FString FSentryCrashHandlerDownloader::GetBinariesPath(const FPlatform& Platform, const FHandler& Handler)
{
	return FPaths::Combine(GetPluginDir(), TEXT("Binaries"), Platform.Name, FString(Handler.Name) + TEXT(".exe"));
}

FString FSentryCrashHandlerDownloader::GetActiveHandlerPath()
{
	const FHandler& ActiveHandler = Handlers[FSentryModule::Get().GetSettings()->UseNativeBackend ? 1 : 0];

	return FPaths::Combine(FSentryModule::Get().GetBinariesPath(), FString(ActiveHandler.Name) + TEXT(".exe"));
}
