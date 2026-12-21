// Copyright (c) 2026 Sentry. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class IHttpRequest;

enum class ESentryDependencyStatus : uint8
{
	Missing = 0,
	Downloading,
	Ready,
	VersionMismatch,
	Failed
};

enum class ESentryDependencyDownloadResult : uint8
{
	Succeeded = 0,
	Failed,
	Cancelled
};

/** A single remote file and the locations it has to be saved to. */
struct FSentryDependencyArtifact
{
	FString Url;
	TArray<FString> TargetPaths;
	bool bExecutable = false;
};

/**
 * Base for the plugin runtime dependencies which aren't shipped with every plugin package
 * and can be downloaded from the editor instead.
 *
 * Instances must be owned by a shared pointer.
 */
class SENTRYEDITOR_API FSentryDependencyDownloader : public TSharedFromThis<FSentryDependencyDownloader>
{
public:
	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnDownloadFinished, const TSharedRef<FSentryDependencyDownloader>&, ESentryDependencyDownloadResult);
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnDownloadProgress, const TSharedRef<FSentryDependencyDownloader>&);

	virtual ~FSentryDependencyDownloader();

	virtual FName GetId() const = 0;
	virtual FText GetDisplayName() const = 0;
	/** Names of the files this dependency consists of. */
	virtual FText GetDescription() const = 0;
	/** Consequence of the dependency being missing. */
	virtual FText GetMissingMessage() const = 0;
	/** Version of the files a download would fetch. Files that are already in place can be of any other version. */
	virtual FString GetVersion() const = 0;
	/** Whether the editor has to be restarted to pick up the downloaded files. */
	virtual bool IsRestartRequired() const { return false; }

	void Download();
	void Cancel();

	/** Removes files left by previous downloads: replaced executables which were in use at that time and unfinished downloads. */
	void RemoveStaleFiles() const;

	ESentryDependencyStatus GetStatus() const;

	/** Whether the files are in place regardless of the download state. */
	bool IsAvailable() const;

	/** Whether the files are in place but their version differs from the one a download would fetch. */
	bool HasVersionMismatch() const;

	/** Version of the files which are in place or an empty value if it's unknown. */
	FString GetInstalledVersion() const;

	/** Fraction of the total download size received so far or an unset value if the total size is unknown. */
	TOptional<float> GetProgress() const;
	int64 GetBytesReceived() const;

	const FString& GetLastError() const { return LastError; }

	FOnDownloadFinished& OnDownloadFinished() { return DownloadFinishedDelegate; }
	FOnDownloadProgress& OnDownloadProgress() { return DownloadProgressDelegate; }

protected:
	virtual TArray<FSentryDependencyArtifact> GetArtifacts() const = 0;
	virtual bool IsInstalled() const = 0;

	/** Reads the version of the files which are in place. Returns false if the dependency doesn't support that. */
	virtual bool ReadInstalledVersion(FString& OutVersion) const { return false; }

	/** Reads a property from the given file located in the plugin's root directory. */
	static FString ReadPluginProperty(const FString& FileName, const FString& Key);
	static FString GetPluginDir();

	static bool HasExecutePermission(const FString& FilePath);

	/** Reads the version an executable is marked with or an empty value if there is none. */
	static FString ReadFileVersion(const FString& FilePath);

private:
	struct FPendingRequest
	{
		TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> Request;
		int64 BytesReceived = 0;
		int64 BytesTotal = 0;
	};

	void HandleRequestProgress(int32 RequestIndex, int64 BytesReceived, int64 BytesTotal);
	void HandleRequestCompleted(int32 RequestIndex, const FSentryDependencyArtifact& Artifact, bool bSucceeded, int32 ResponseCode, const TArray<uint8>& Content);
	void Finish(ESentryDependencyDownloadResult Result);
	void Fail(const FString& Error);
	void AbortRequests();

	void RefreshInstalledState() const;

	static FString FindProperty(const TArray<FString>& Lines, const FString& Key);

	// Downloaded files are put in place only after all of them are received, so a failed download can't leave a mix of versions
	static bool StageFile(const TArray<uint8>& Data, const FString& FilePath, bool bExecutable);
	bool CommitStagedFiles();
	void DiscardStagedFiles();

	static bool ReplaceFile(const FString& FilePath, const FString& NewFilePath);

	TArray<FPendingRequest> Requests;
	TArray<FString> StagedFiles;
	int32 PendingCount = 0;
	bool bDownloading = false;
	bool bLastDownloadFailed = false;
	FString LastError;

	mutable bool bInstalledCache = false;
	mutable bool bVersionMismatchCache = false;
	mutable FString InstalledVersionCache;
	mutable double InstalledCacheTime = 0.0;

	FOnDownloadFinished DownloadFinishedDelegate;
	FOnDownloadProgress DownloadProgressDelegate;
};
