// Copyright (c) 2026 Sentry. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "SentryDependencyDownloader.h"

class SNotificationItem;

/**
 * Owns the downloaders of the plugin runtime dependencies and reports the download progress
 * via editor notifications, so downloads don't depend on the lifetime of any particular UI.
 */
class SENTRYEDITOR_API FSentryDependencyManager
{
public:
	FSentryDependencyManager();
	~FSentryDependencyManager();

	const TArray<TSharedRef<FSentryDependencyDownloader>>& GetDependencies() const { return Dependencies; }
	TSharedPtr<FSentryDependencyDownloader> FindDependency(FName Id) const;

	void Download(const TSharedRef<FSentryDependencyDownloader>& Dependency);
	void DownloadMissing();
	void CancelAll();

	int32 GetReadyCount() const;
	bool AreAllReady() const;
	bool IsDownloading() const;
	/** Whether any download was started since the editor was launched. */
	bool HasDownloadActivity() const { return bDownloadStarted; }

private:
	void AddDependency(const TSharedRef<FSentryDependencyDownloader>& Dependency);

	void HandleDownloadFinished(const TSharedRef<FSentryDependencyDownloader>& Dependency, ESentryDependencyDownloadResult Result);
	void HandleDownloadProgress(const TSharedRef<FSentryDependencyDownloader>& Dependency);

	void UpdateNotification();
	void CompleteNotification();
	FText GetProgressText() const;

	TArray<TSharedRef<FSentryDependencyDownloader>> Dependencies;

	// Results of the downloads started since the progress notification was shown
	TArray<FString> BatchFailed;
	int32 BatchSucceeded = 0;
	bool bBatchRestartRequired = false;

	bool bDownloadStarted = false;

	TSharedPtr<SNotificationItem> Notification;
};
