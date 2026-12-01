// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "SentryCrashHandlerDownloader.h"
#include "SentryModule.h"
#include "SentrySettings.h"

#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/EngineVersionComparison.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if UE_VERSION_OLDER_THAN(5, 0, 0)
#include "HAL/PlatformFilemanager.h"
#else
#include "HAL/PlatformFileManager.h"
#endif

const FSentryCrashHandlerDownloader::FPlatform FSentryCrashHandlerDownloader::Platforms[] = {
	{ TEXT("Win64"), TEXT("win-x64") },
	{ TEXT("WinArm64"), TEXT("win-arm64") }
};

const FSentryCrashHandlerDownloader::FHandler FSentryCrashHandlerDownloader::Handlers[] = {
	{ TEXT("crashpad_handler"), TEXT("Crashpad") },
	{ TEXT("sentry-crash"), TEXT("Native") }
};

static const TCHAR* CrashHandlerRepo = TEXT("https://github.com/getsentry/sentry-unreal");

static constexpr float CrashHandlerDownloadTimeoutSec = 600.0f;

FSentryCrashHandlerDownloader::FSentryCrashHandlerDownloader()
{
}

FSentryCrashHandlerDownloader::~FSentryCrashHandlerDownloader()
{
	// The HTTP module keeps in-flight requests alive, so their completion callbacks must not outlive this object
	for (const TSharedPtr<IHttpRequest, ESPMode::ThreadSafe>& Request : DownloadRequests)
	{
		Request->OnProcessRequestComplete().Unbind();
		Request->CancelRequest();
	}
}

void FSentryCrashHandlerDownloader::Download(const TFunction<void(bool)>& OnCompleted)
{
	if (GetStatus() == ESentryCrashHandlerStatus::Downloading)
	{
		return;
	}

	const FString Version = FSentryModule::Get().GetPluginVersion();

	if (Version.IsEmpty())
	{
		OnCompleted(false);
		return;
	}

	// Shared by all requests so that the completion callback fires once after the last one finishes
	struct FDownloadState
	{
		int32 PendingCount;
		bool bSucceeded;
	};

	const TSharedRef<FDownloadState> State = MakeShared<FDownloadState>(FDownloadState{ UE_ARRAY_COUNT(Platforms) * UE_ARRAY_COUNT(Handlers), true });

	DownloadRequests.Reset();

	for (const FPlatform& Platform : Platforms)
	{
		for (const FHandler& Handler : Handlers)
		{
			const FString Url = FString::Printf(TEXT("%s/releases/download/%s/%s-%s.exe"), CrashHandlerRepo, *Version, Handler.Name, Platform.RuntimeId);

			const FString ThirdPartyPath = GetThirdPartyPath(Platform, Handler);
			const FString BinariesPath = GetBinariesPath(Platform, Handler);

			const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();

			Request->OnProcessRequestComplete().BindLambda([this, State, ThirdPartyPath, BinariesPath, OnCompleted](FHttpRequestPtr HttpRequest, FHttpResponsePtr Response, bool bSuccess)
			{
				const bool bDownloaded = bSuccess && Response.IsValid() && EHttpResponseCodes::IsOk(Response->GetResponseCode());

				State->bSucceeded &= bDownloaded && SaveFile(Response->GetContent(), ThirdPartyPath) && (FPaths::FileExists(BinariesPath) || SaveFile(Response->GetContent(), BinariesPath));

				if (--State->PendingCount > 0)
				{
					return;
				}

				OnCompleted(State->bSucceeded && IsInstalled());
			});

			Request->SetURL(Url);
			Request->SetVerb(TEXT("GET"));
			Request->SetTimeout(CrashHandlerDownloadTimeoutSec);

			Request->ProcessRequest();

			DownloadRequests.Add(Request);
		}
	}
}

ESentryCrashHandlerStatus FSentryCrashHandlerDownloader::GetStatus() const
{
	for (const TSharedPtr<IHttpRequest, ESPMode::ThreadSafe>& Request : DownloadRequests)
	{
		if (Request.IsValid() && Request->GetStatus() == EHttpRequestStatus::Processing)
		{
			return ESentryCrashHandlerStatus::Downloading;
		}
	}

	return IsInstalled() ? ESentryCrashHandlerStatus::Configured : ESentryCrashHandlerStatus::Missing;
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

	const FHandler& ActiveHandler = Handlers[FSentryModule::Get().GetSettings()->IsNativeBackendEnabled() ? 1 : 0];

	return FPaths::FileExists(FPaths::Combine(FSentryModule::Get().GetBinariesPath(), FString(ActiveHandler.Name) + TEXT(".exe")));
}

FString FSentryCrashHandlerDownloader::GetThirdPartyPath(const FPlatform& Platform, const FHandler& Handler)
{
	const FString PluginDir = IPluginManager::Get().FindPlugin(TEXT("Sentry"))->GetBaseDir();
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(PluginDir, TEXT("Source"), TEXT("ThirdParty"), Platform.Name, Handler.Backend, TEXT("bin"), FString(Handler.Name) + TEXT(".exe")));
}

FString FSentryCrashHandlerDownloader::GetBinariesPath(const FPlatform& Platform, const FHandler& Handler)
{
	const FString PluginDir = IPluginManager::Get().FindPlugin(TEXT("Sentry"))->GetBaseDir();
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(PluginDir, TEXT("Binaries"), Platform.Name, FString(Handler.Name) + TEXT(".exe")));
}

bool FSentryCrashHandlerDownloader::SaveFile(const TArray<uint8>& Data, const FString& FilePath) const
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();

	const FString TempPath = FilePath + TEXT(".download");

	if (!FFileHelper::SaveArrayToFile(Data, *TempPath))
	{
		PlatformFile.DeleteFile(*TempPath);
		return false;
	}

	if ((PlatformFile.FileExists(*FilePath) && !PlatformFile.DeleteFile(*FilePath)) || !PlatformFile.MoveFile(*FilePath, *TempPath))
	{
		PlatformFile.DeleteFile(*TempPath);
		return false;
	}

	return true;
}
