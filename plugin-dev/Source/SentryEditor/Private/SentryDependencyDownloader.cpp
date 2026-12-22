// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "SentryDependencyDownloader.h"
#include "SentryEditorModule.h"

#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/EngineVersionComparison.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

#if UE_VERSION_OLDER_THAN(5, 0, 0)
#include "HAL/PlatformFilemanager.h"
#else
#include "HAL/PlatformFileManager.h"
#endif

#if PLATFORM_LINUX || PLATFORM_MAC
#include <sys/stat.h>
#endif

static constexpr float DependencyDownloadTimeoutSec = 600.0f;
static constexpr double InstalledCacheLifetimeSec = 1.0;

static const TCHAR* StagedFileSuffix = TEXT(".download");
static const TCHAR* StaleFileSuffix = TEXT(".old");

FSentryDependencyDownloader::~FSentryDependencyDownloader()
{
	AbortRequests();
	DiscardStagedFiles();
}

void FSentryDependencyDownloader::Download()
{
	if (bDownloading)
	{
		return;
	}

	bLastDownloadFailed = false;
	LastError.Reset();

	const TArray<FSentryDependencyArtifact> Artifacts = GetArtifacts();

	if (Artifacts.Num() == 0)
	{
		Fail(TEXT("download location is unknown"));
		return;
	}

	bDownloading = true;
	PendingCount = Artifacts.Num();
	Requests.Reset();
	Requests.SetNum(Artifacts.Num());

	const TWeakPtr<FSentryDependencyDownloader> WeakSelf = AsShared();

	for (int32 Index = 0; Index < Artifacts.Num(); ++Index)
	{
		const FSentryDependencyArtifact& Artifact = Artifacts[Index];

		const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();

		Request->OnProcessRequestComplete().BindLambda([WeakSelf, Index, Artifact](FHttpRequestPtr HttpRequest, FHttpResponsePtr Response, bool bSucceeded)
		{
			if (const TSharedPtr<FSentryDependencyDownloader> This = WeakSelf.Pin())
			{
				static const TArray<uint8> EmptyContent;
				This->HandleRequestCompleted(Index, Artifact, bSucceeded && Response.IsValid(),
					Response.IsValid() ? Response->GetResponseCode() : 0,
					Response.IsValid() ? Response->GetContent() : EmptyContent);
			}
		});

#if UE_VERSION_OLDER_THAN(5, 4, 0)
		Request->OnRequestProgress().BindLambda([WeakSelf, Index](FHttpRequestPtr HttpRequest, int32 BytesSent, int32 BytesReceived)
#else
		Request->OnRequestProgress64().BindLambda([WeakSelf, Index](FHttpRequestPtr HttpRequest, uint64 BytesSent, uint64 BytesReceived)
#endif
		{
			if (const TSharedPtr<FSentryDependencyDownloader> This = WeakSelf.Pin())
			{
				const FHttpResponsePtr Response = HttpRequest.IsValid() ? HttpRequest->GetResponse() : nullptr;
				This->HandleRequestProgress(Index, static_cast<int64>(BytesReceived), Response.IsValid() ? static_cast<int64>(Response->GetContentLength()) : 0);
			}
		});

		Request->SetURL(Artifact.Url);
		Request->SetVerb(TEXT("GET"));
		Request->SetTimeout(DependencyDownloadTimeoutSec);

		Requests[Index].Request = Request;
	}

	UE_LOG(LogSentryEditor, Log, TEXT("Downloading %s (%s)"), *GetDisplayName().ToString(), *GetVersion());

	// Requests are started only after all of them are registered since a request can complete synchronously
	for (int32 Index = 0; bDownloading && Index < Requests.Num(); ++Index)
	{
		const TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> Request = Requests[Index].Request;
		Request->ProcessRequest();
	}
}

void FSentryDependencyDownloader::RemoveStaleFiles() const
{
	IFileManager& FileManager = IFileManager::Get();

	for (const FSentryDependencyArtifact& Artifact : GetArtifacts())
	{
		for (const FString& TargetPath : Artifact.TargetPaths)
		{
			TArray<FString> StaleFiles;
			FileManager.FindFiles(StaleFiles, *(TargetPath + TEXT("*") + StaleFileSuffix), true, false);

			for (const FString& StaleFile : StaleFiles)
			{
				FileManager.Delete(*FPaths::Combine(FPaths::GetPath(TargetPath), StaleFile), false, true, true);
			}

			// Left behind when the editor is closed in the middle of a download
			FileManager.Delete(*(TargetPath + StagedFileSuffix), false, true, true);
		}
	}
}

void FSentryDependencyDownloader::Cancel()
{
	if (!bDownloading)
	{
		return;
	}

	UE_LOG(LogSentryEditor, Log, TEXT("%s download was cancelled"), *GetDisplayName().ToString());

	Finish(ESentryDependencyDownloadResult::Cancelled);
}

ESentryDependencyStatus FSentryDependencyDownloader::GetStatus() const
{
	if (bDownloading)
	{
		return ESentryDependencyStatus::Downloading;
	}

	if (IsAvailable())
	{
		if (!HasVersionMismatch())
		{
			return ESentryDependencyStatus::Ready;
		}

		return bLastDownloadFailed ? ESentryDependencyStatus::Failed : ESentryDependencyStatus::VersionMismatch;
	}

	return bLastDownloadFailed ? ESentryDependencyStatus::Failed : ESentryDependencyStatus::Missing;
}

bool FSentryDependencyDownloader::IsAvailable() const
{
	RefreshInstalledState();

	return bInstalledCache;
}

bool FSentryDependencyDownloader::HasVersionMismatch() const
{
	RefreshInstalledState();

	return bVersionMismatchCache;
}

FString FSentryDependencyDownloader::GetInstalledVersion() const
{
	RefreshInstalledState();

	return InstalledVersionCache;
}

TOptional<float> FSentryDependencyDownloader::GetProgress() const
{
	int64 Received = 0;
	int64 Total = 0;

	for (const FPendingRequest& Request : Requests)
	{
		if (Request.BytesTotal <= 0)
		{
			return TOptional<float>();
		}

		Received += Request.BytesReceived;
		Total += Request.BytesTotal;
	}

	if (Total <= 0)
	{
		return TOptional<float>();
	}

	return FMath::Clamp(static_cast<float>(static_cast<double>(Received) / static_cast<double>(Total)), 0.0f, 1.0f);
}

int64 FSentryDependencyDownloader::GetBytesReceived() const
{
	int64 Received = 0;

	for (const FPendingRequest& Request : Requests)
	{
		Received += Request.BytesReceived;
	}

	return Received;
}

FString FSentryDependencyDownloader::FindProperty(const TArray<FString>& Lines, const FString& Key)
{
	const FString Prefix = Key + TEXT("=");

	for (const FString& Line : Lines)
	{
		const FString TrimmedLine = Line.TrimStartAndEnd();
		if (TrimmedLine.StartsWith(Prefix))
		{
			return TrimmedLine.RightChop(Prefix.Len()).TrimStartAndEnd();
		}
	}

	return FString();
}

FString FSentryDependencyDownloader::ReadPluginProperty(const FString& FileName, const FString& Key)
{
	TArray<FString> Lines;
	FFileHelper::LoadFileToStringArray(Lines, *FPaths::Combine(GetPluginDir(), FileName));

	return FindProperty(Lines, Key);
}

FString FSentryDependencyDownloader::GetPluginDir()
{
	return FPaths::ConvertRelativePathToFull(IPluginManager::Get().FindPlugin(TEXT("Sentry"))->GetBaseDir());
}

bool FSentryDependencyDownloader::HasExecutePermission(const FString& FilePath)
{
#if PLATFORM_LINUX || PLATFORM_MAC
	struct stat FileInfo;
	if (stat(TCHAR_TO_UTF8(*FilePath), &FileInfo) == 0)
	{
		return (FileInfo.st_mode & (S_IXUSR | S_IXGRP | S_IXOTH)) != 0;
	}

	return false;
#else
	return true;
#endif
}

FString FSentryDependencyDownloader::ReadFileVersion(const FString& FilePath)
{
#if PLATFORM_WINDOWS
	const uint64 FileVersion = FPlatformMisc::GetFileVersion(FilePath);
	if (FileVersion != 0)
	{
		return FString::Printf(TEXT("%d.%d.%d"), static_cast<int32>((FileVersion >> 48) & 0xFFFF), static_cast<int32>((FileVersion >> 32) & 0xFFFF), static_cast<int32>((FileVersion >> 16) & 0xFFFF));
	}
#endif

	return FString();
}

void FSentryDependencyDownloader::HandleRequestProgress(int32 RequestIndex, int64 BytesReceived, int64 BytesTotal)
{
	if (!bDownloading || !Requests.IsValidIndex(RequestIndex))
	{
		return;
	}

	Requests[RequestIndex].BytesReceived = BytesReceived;

	// A redirect response reports its own small size as fully received before the actual download starts
	if (BytesTotal > BytesReceived)
	{
		Requests[RequestIndex].BytesTotal = BytesTotal;
	}

	DownloadProgressDelegate.Broadcast(AsShared());
}

void FSentryDependencyDownloader::HandleRequestCompleted(int32 RequestIndex, const FSentryDependencyArtifact& Artifact, bool bSucceeded, int32 ResponseCode, const TArray<uint8>& Content)
{
	if (!bDownloading)
	{
		return;
	}

	FString Error;

	if (!bSucceeded)
	{
		Error = TEXT("connection error");
	}
	else if (!EHttpResponseCodes::IsOk(ResponseCode))
	{
		Error = FString::Printf(TEXT("HTTP %d"), ResponseCode);
	}
	else if (Content.Num() == 0)
	{
		Error = TEXT("empty response");
	}
	else
	{
		for (const FString& TargetPath : Artifact.TargetPaths)
		{
			if (!StageFile(Content, TargetPath, Artifact.bExecutable))
			{
				Error = FString::Printf(TEXT("can't write %s"), *TargetPath);
				break;
			}

			StagedFiles.Add(TargetPath);
		}
	}

	if (!Error.IsEmpty())
	{
		UE_LOG(LogSentryEditor, Warning, TEXT("Failed to download %s: %s"), *Artifact.Url, *Error);

		// Nothing is put in place unless all files are received, so there is no point in waiting for the remaining ones
		Fail(Error);
		return;
	}

	if (Requests.IsValidIndex(RequestIndex))
	{
		Requests[RequestIndex].BytesReceived = Content.Num();
		Requests[RequestIndex].BytesTotal = Content.Num();
	}

	if (--PendingCount > 0)
	{
		return;
	}

	if (!CommitStagedFiles())
	{
		Fail(TEXT("can't replace existing files"));
		return;
	}

	Finish(ESentryDependencyDownloadResult::Succeeded);
}

void FSentryDependencyDownloader::Finish(ESentryDependencyDownloadResult Result)
{
	AbortRequests();
	DiscardStagedFiles();

	bDownloading = false;
	PendingCount = 0;
	InstalledCacheTime = 0.0;

	if (Result == ESentryDependencyDownloadResult::Succeeded && !IsInstalled())
	{
		LastError = TEXT("downloaded files are incomplete");
		Result = ESentryDependencyDownloadResult::Failed;
	}

	bLastDownloadFailed = Result == ESentryDependencyDownloadResult::Failed;

	if (Result == ESentryDependencyDownloadResult::Succeeded)
	{
		UE_LOG(LogSentryEditor, Log, TEXT("%s was downloaded successfully"), *GetDisplayName().ToString());
	}
	else if (Result == ESentryDependencyDownloadResult::Failed)
	{
		UE_LOG(LogSentryEditor, Warning, TEXT("%s download failed: %s"), *GetDisplayName().ToString(), *LastError);
	}

	DownloadFinishedDelegate.Broadcast(AsShared(), Result);
}

void FSentryDependencyDownloader::Fail(const FString& Error)
{
	LastError = Error;
	Finish(ESentryDependencyDownloadResult::Failed);
}

void FSentryDependencyDownloader::RefreshInstalledState() const
{
	// Files can be replaced manually at any time so their state is re-evaluated periodically
	const double Now = FPlatformTime::Seconds();
	if (InstalledCacheTime != 0.0 && Now - InstalledCacheTime <= InstalledCacheLifetimeSec)
	{
		return;
	}

	bInstalledCache = IsInstalled();

	InstalledVersionCache.Reset();
	bVersionMismatchCache = bInstalledCache && ReadInstalledVersion(InstalledVersionCache) && InstalledVersionCache != GetVersion();

	InstalledCacheTime = Now;
}

void FSentryDependencyDownloader::AbortRequests()
{
	// The HTTP module keeps in-flight requests alive, so their callbacks have to be unbound before cancelling
	for (const FPendingRequest& Pending : Requests)
	{
		if (Pending.Request.IsValid() && Pending.Request->GetStatus() == EHttpRequestStatus::Processing)
		{
			Pending.Request->OnProcessRequestComplete().Unbind();
#if UE_VERSION_OLDER_THAN(5, 4, 0)
			Pending.Request->OnRequestProgress().Unbind();
#else
			Pending.Request->OnRequestProgress64().Unbind();
#endif
			Pending.Request->CancelRequest();
		}
	}

	Requests.Reset();
}

bool FSentryDependencyDownloader::StageFile(const TArray<uint8>& Data, const FString& FilePath, bool bExecutable)
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();

	const FString DirPath = FPaths::GetPath(FilePath);
	if (!PlatformFile.DirectoryExists(*DirPath) && !PlatformFile.CreateDirectoryTree(*DirPath))
	{
		return false;
	}

	const FString StagedPath = FilePath + StagedFileSuffix;

	bool bSaved = FFileHelper::SaveArrayToFile(Data, *StagedPath);

#if PLATFORM_LINUX || PLATFORM_MAC
	if (bSaved && bExecutable)
	{
		struct stat FileInfo;
		bSaved = stat(TCHAR_TO_UTF8(*StagedPath), &FileInfo) == 0 &&
				 chmod(TCHAR_TO_UTF8(*StagedPath), FileInfo.st_mode | S_IXUSR | S_IXGRP | S_IXOTH) == 0;
	}
#endif

	if (!bSaved)
	{
		PlatformFile.DeleteFile(*StagedPath);
	}

	return bSaved;
}

bool FSentryDependencyDownloader::CommitStagedFiles()
{
	for (const FString& FilePath : StagedFiles)
	{
		if (!ReplaceFile(FilePath, FilePath + StagedFileSuffix))
		{
			UE_LOG(LogSentryEditor, Warning, TEXT("Failed to replace %s"), *FilePath);
			return false;
		}
	}

	StagedFiles.Reset();

	return true;
}

void FSentryDependencyDownloader::DiscardStagedFiles()
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();

	for (const FString& FilePath : StagedFiles)
	{
		PlatformFile.DeleteFile(*(FilePath + StagedFileSuffix));
	}

	StagedFiles.Reset();
}

bool FSentryDependencyDownloader::ReplaceFile(const FString& FilePath, const FString& NewFilePath)
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();

	if (!PlatformFile.FileExists(*FilePath))
	{
		return PlatformFile.MoveFile(*FilePath, *NewFilePath);
	}

	// The existing file is moved aside instead of being deleted so that it can be put back if the new one can't take its place.
	// This also works for an executable which is in use (e.g. the crash handler of the running editor) as it can't be deleted but can be renamed.
	FString StalePath = FilePath + StaleFileSuffix;

	if (PlatformFile.FileExists(*StalePath) && !PlatformFile.DeleteFile(*StalePath))
	{
		StalePath = FilePath + TEXT(".") + FGuid::NewGuid().ToString() + StaleFileSuffix;
	}

	if (!PlatformFile.MoveFile(*StalePath, *FilePath))
	{
		return false;
	}

	if (!PlatformFile.MoveFile(*FilePath, *NewFilePath))
	{
		PlatformFile.MoveFile(*FilePath, *StalePath);
		return false;
	}

	// A file which is in use stays until the next editor start
	PlatformFile.DeleteFile(*StalePath);

	return true;
}
