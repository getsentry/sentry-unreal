// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "SentryDependencyManager.h"
#include "SentryCrashHandlerDownloader.h"
#include "SentryCrashReporterDownloader.h"
#include "SentrySymToolsDownloader.h"

#include "Framework/Notifications/NotificationManager.h"
#include "ISettingsEditorModule.h"
#include "Modules/ModuleManager.h"
#include "Widgets/Notifications/SNotificationList.h"

FSentryDependencyManager::FSentryDependencyManager()
{
#if PLATFORM_WINDOWS
	AddDependency(MakeShared<FSentryCrashHandlerDownloader>());
	AddDependency(MakeShared<FSentryCrashReporterDownloader>());
#endif
	AddDependency(MakeShared<FSentrySymToolsDownloader>());
}

FSentryDependencyManager::~FSentryDependencyManager()
{
	for (const TSharedRef<FSentryDependencyDownloader>& Dependency : Dependencies)
	{
		Dependency->OnDownloadFinished().RemoveAll(this);
		Dependency->OnDownloadProgress().RemoveAll(this);
		Dependency->Cancel();
	}

	if (Notification.IsValid())
	{
		Notification->SetCompletionState(SNotificationItem::CS_None);
		Notification->ExpireAndFadeout();
	}
}

TSharedPtr<FSentryDependencyDownloader> FSentryDependencyManager::FindDependency(FName Id) const
{
	for (const TSharedRef<FSentryDependencyDownloader>& Dependency : Dependencies)
	{
		if (Dependency->GetId() == Id)
		{
			return Dependency;
		}
	}

	return nullptr;
}

void FSentryDependencyManager::Download(const TSharedRef<FSentryDependencyDownloader>& Dependency)
{
	if (Dependency->GetStatus() == ESentryDependencyStatus::Downloading)
	{
		return;
	}

	if (!IsDownloading())
	{
		BatchFailed.Reset();
		BatchSucceeded.Reset();
		bBatchRestartRequired = false;
	}

	// Hold a reference since the dependency can finish synchronously
	const TSharedRef<FSentryDependencyDownloader> DependencyRef = Dependency;
	DependencyRef->Download();

	UpdateNotification();
}

void FSentryDependencyManager::DownloadMissing()
{
	for (const TSharedRef<FSentryDependencyDownloader>& Dependency : Dependencies)
	{
		const ESentryDependencyStatus Status = Dependency->GetStatus();
		if (Status == ESentryDependencyStatus::Missing || Status == ESentryDependencyStatus::Failed)
		{
			Download(Dependency);
		}
	}
}

void FSentryDependencyManager::CancelAll()
{
	for (const TSharedRef<FSentryDependencyDownloader>& Dependency : Dependencies)
	{
		Dependency->Cancel();
	}
}

int32 FSentryDependencyManager::GetReadyCount() const
{
	int32 Count = 0;

	for (const TSharedRef<FSentryDependencyDownloader>& Dependency : Dependencies)
	{
		if (Dependency->IsAvailable())
		{
			++Count;
		}
	}

	return Count;
}

bool FSentryDependencyManager::AreAllReady() const
{
	return GetReadyCount() == Dependencies.Num();
}

bool FSentryDependencyManager::IsDownloading() const
{
	for (const TSharedRef<FSentryDependencyDownloader>& Dependency : Dependencies)
	{
		if (Dependency->GetStatus() == ESentryDependencyStatus::Downloading)
		{
			return true;
		}
	}

	return false;
}

void FSentryDependencyManager::AddDependency(const TSharedRef<FSentryDependencyDownloader>& Dependency)
{
	Dependency->OnDownloadFinished().AddRaw(this, &FSentryDependencyManager::HandleDownloadFinished);
	Dependency->OnDownloadProgress().AddRaw(this, &FSentryDependencyManager::HandleDownloadProgress);

	Dependency->RemoveStaleFiles();

	Dependencies.Add(Dependency);
}

void FSentryDependencyManager::HandleDownloadFinished(const TSharedRef<FSentryDependencyDownloader>& Dependency, ESentryDependencyDownloadResult Result)
{
	if (Result == ESentryDependencyDownloadResult::Succeeded)
	{
		BatchSucceeded.Add(Dependency->GetDisplayName().ToString());
		bBatchRestartRequired |= Dependency->IsRestartRequired();
	}
	else if (Result == ESentryDependencyDownloadResult::Failed)
	{
		BatchFailed.Add(FString::Printf(TEXT("%s (%s)"), *Dependency->GetDisplayName().ToString(), *Dependency->GetLastError()));
	}

	if (IsDownloading())
	{
		UpdateNotification();
		return;
	}

	CompleteNotification();

	// The SDK resolves paths to its executables only during initialization, so the editor has to be restarted to pick up the downloaded ones
	if (bBatchRestartRequired)
	{
		if (ISettingsEditorModule* SettingsEditorModule = FModuleManager::GetModulePtr<ISettingsEditorModule>("SettingsEditor"))
		{
			SettingsEditorModule->OnApplicationRestartRequired();
		}
	}
}

void FSentryDependencyManager::HandleDownloadProgress(const TSharedRef<FSentryDependencyDownloader>& Dependency)
{
	UpdateNotification();
}

void FSentryDependencyManager::UpdateNotification()
{
	if (!IsDownloading())
	{
		return;
	}

	if (!Notification.IsValid())
	{
		FNotificationInfo Info(GetProgressText());
		Info.bFireAndForget = false;
		Info.bUseThrobber = true;
		Info.bUseSuccessFailIcons = true;
		Info.FadeOutDuration = 0.5f;
		Info.ExpireDuration = 4.0f;
		Info.ButtonDetails.Add(FNotificationButtonInfo(
			FText::FromString(TEXT("Cancel")),
			FText::FromString(TEXT("Cancel downloading Sentry plugin dependencies.")),
			FSimpleDelegate::CreateRaw(this, &FSentryDependencyManager::CancelAll),
			SNotificationItem::CS_Pending));

		Notification = FSlateNotificationManager::Get().AddNotification(Info);

		if (Notification.IsValid())
		{
			Notification->SetCompletionState(SNotificationItem::CS_Pending);
		}

		return;
	}

	Notification->SetText(GetProgressText());
}

void FSentryDependencyManager::CompleteNotification()
{
	if (!Notification.IsValid())
	{
		// A download can fail before any request is started
		FNotificationInfo Info(FText::GetEmpty());
		Info.bFireAndForget = false;
		Info.bUseSuccessFailIcons = true;
		Info.FadeOutDuration = 0.5f;
		Info.ExpireDuration = 4.0f;

		Notification = FSlateNotificationManager::Get().AddNotification(Info);

		if (!Notification.IsValid())
		{
			return;
		}
	}

	if (BatchFailed.Num() > 0)
	{
		Notification->SetText(FText::FromString(FString::Printf(TEXT("Sentry dependencies download failed: %s. See Output Log for details."), *FString::Join(BatchFailed, TEXT(", ")))));
		Notification->SetCompletionState(SNotificationItem::CS_Fail);
	}
	else if (BatchSucceeded.Num() > 0)
	{
		Notification->SetText(FText::FromString(FString::Printf(TEXT("Sentry dependencies downloaded: %s."), *FString::Join(BatchSucceeded, TEXT(", ")))));
		Notification->SetCompletionState(SNotificationItem::CS_Success);
	}
	else
	{
		Notification->SetText(FText::FromString(TEXT("Sentry dependencies download was cancelled.")));
		Notification->SetCompletionState(SNotificationItem::CS_None);
	}

	Notification->ExpireAndFadeout();
	Notification.Reset();
}

FText FSentryDependencyManager::GetProgressText() const
{
	TArray<FString> Items;

	for (const TSharedRef<FSentryDependencyDownloader>& Dependency : Dependencies)
	{
		if (Dependency->GetStatus() != ESentryDependencyStatus::Downloading)
		{
			continue;
		}

		const TOptional<float> Progress = Dependency->GetProgress();

		Items.Add(Progress.IsSet()
					  ? FString::Printf(TEXT("%s %d%%"), *Dependency->GetDisplayName().ToString(), FMath::FloorToInt(Progress.GetValue() * 100.0f))
					  : Dependency->GetDisplayName().ToString());
	}

	return FText::FromString(FString::Printf(TEXT("Downloading Sentry dependencies: %s"), *FString::Join(Items, TEXT(", "))));
}
