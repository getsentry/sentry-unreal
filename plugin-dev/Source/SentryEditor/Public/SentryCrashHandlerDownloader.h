// Copyright (c) 2026 Sentry. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class IHttpRequest;

enum class ESentryCrashHandlerStatus : uint8
{
	Missing = 0,
	Downloading,
	Configured
};

class FSentryCrashHandlerDownloader
{
public:
	FSentryCrashHandlerDownloader();
	~FSentryCrashHandlerDownloader();

	void Download(const TFunction<void(bool)>& OnCompleted);

	ESentryCrashHandlerStatus GetStatus() const;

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

	bool IsInstalled() const;

	static FString GetThirdPartyPath(const FPlatform& Platform, const FHandler& Handler);
	static FString GetBinariesPath(const FPlatform& Platform, const FHandler& Handler);

	bool SaveFile(const TArray<uint8>& Data, const FString& FilePath) const;

	static const FPlatform Platforms[];
	static const FHandler Handlers[];

	TArray<TSharedPtr<IHttpRequest, ESPMode::ThreadSafe>> DownloadRequests;
};
