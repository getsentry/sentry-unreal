// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "SSentryDependencyRow.h"
#include "SentryDependencyDownloader.h"
#include "SentryDependencyManager.h"

#include "Misc/EngineVersionComparison.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#if UE_VERSION_OLDER_THAN(5, 0, 0)
#include "EditorStyleSet.h"
#else
#include "Styling/AppStyle.h"
#endif

static const FLinearColor DependencyWarningColor(1.0f, 0.6f, 0.1f);
static const FLinearColor DependencyErrorColor(1.0f, 0.25f, 0.25f);

void SSentryDependencyRow::Construct(const FArguments& InArgs, const TSharedRef<FSentryDependencyManager>& InManager, const TSharedRef<FSentryDependencyDownloader>& InDependency)
{
	Manager = InManager;
	Dependency = InDependency;

	const FString Version = Dependency->GetVersion();

	DownloadDetailsText = Version.IsEmpty()
							  ? Dependency->GetDescription()
							  : FText::FromString(FString::Printf(TEXT("%s (%s)"), *Dependency->GetDescription().ToString(), *Version));

	// clang-format off
	ChildSlot
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(8.0f, 6.0f)
		[
			SNew(SImage)
			.Image(this, &SSentryDependencyRow::GetIcon)
		]
		+ SHorizontalBox::Slot()
		.FillWidth(0.45f)
		.VAlign(VAlign_Center)
		.Padding(8.0f, 6.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(Dependency->GetDisplayName())
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 2.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(this, &SSentryDependencyRow::GetDetailsText)
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			]
		]
		+ SHorizontalBox::Slot()
		.FillWidth(0.55f)
		.VAlign(VAlign_Center)
		.Padding(8.0f, 6.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(this, &SSentryDependencyRow::GetStatusText)
				.ColorAndOpacity(this, &SSentryDependencyRow::GetStatusColor)
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 4.0f, 0.0f, 0.0f)
			[
				SNew(SBox)
				.HeightOverride(4.0f)
				.Visibility(this, &SSentryDependencyRow::GetProgressVisibility)
				[
					SNew(SProgressBar)
					.Percent(this, &SSentryDependencyRow::GetProgress)
				]
			]
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(8.0f, 6.0f)
		[
			SNew(SBox)
			.WidthOverride(120.0f)
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.Text(this, &SSentryDependencyRow::GetButtonText)
				.OnClicked(this, &SSentryDependencyRow::OnButtonClicked)
			]
		]
	];
	// clang-format on
}

const FSlateBrush* SSentryDependencyRow::GetIcon() const
{
	const FName IconName = Dependency->IsAvailable() && !Dependency->HasVersionMismatch()
							   ? FName(TEXT("SettingsEditor.GoodIcon"))
							   : FName(TEXT("SettingsEditor.WarningIcon"));

#if UE_VERSION_OLDER_THAN(5, 0, 0)
	return FEditorStyle::Get().GetBrush(IconName);
#else
	return FAppStyle::Get().GetBrush(IconName);
#endif
}

FText SSentryDependencyRow::GetDetailsText() const
{
	// The version is the one a download would fetch, so it's shown only when a download is needed
	return Dependency->IsAvailable() && !Dependency->HasVersionMismatch() ? Dependency->GetDescription() : DownloadDetailsText;
}

FText SSentryDependencyRow::GetStatusText() const
{
	switch (Dependency->GetStatus())
	{
	case ESentryDependencyStatus::Downloading:
	{
		const TOptional<float> Progress = Dependency->GetProgress();
		const double ReceivedMb = static_cast<double>(Dependency->GetBytesReceived()) / (1024.0 * 1024.0);

		return FText::FromString(Progress.IsSet()
									 ? FString::Printf(TEXT("Downloading %d%% (%.1f MB)"), FMath::FloorToInt(Progress.GetValue() * 100.0f), ReceivedMb)
									 : FString::Printf(TEXT("Downloading (%.1f MB)"), ReceivedMb));
	}
	case ESentryDependencyStatus::Ready:
		return FText::FromString(TEXT("Ready"));
	case ESentryDependencyStatus::VersionMismatch:
	{
		const FString InstalledVersion = Dependency->GetInstalledVersion();

		return FText::FromString(FString::Printf(TEXT("Version mismatch: installed %s, expected %s."),
			InstalledVersion.IsEmpty() ? TEXT("unknown") : *InstalledVersion, *Dependency->GetVersion()));
	}
	case ESentryDependencyStatus::Failed:
		return FText::FromString(FString::Printf(TEXT("Download failed: %s. See Output Log for details."), *Dependency->GetLastError()));
	default:
		return Dependency->GetMissingMessage();
	}
}

FSlateColor SSentryDependencyRow::GetStatusColor() const
{
	switch (Dependency->GetStatus())
	{
	case ESentryDependencyStatus::Missing:
	case ESentryDependencyStatus::VersionMismatch:
		return DependencyWarningColor;
	case ESentryDependencyStatus::Failed:
		return DependencyErrorColor;
	default:
		return FSlateColor::UseForeground();
	}
}

EVisibility SSentryDependencyRow::GetProgressVisibility() const
{
	return Dependency->GetStatus() == ESentryDependencyStatus::Downloading ? EVisibility::Visible : EVisibility::Collapsed;
}

TOptional<float> SSentryDependencyRow::GetProgress() const
{
	// An unset value would turn the bar into a marquee which looks like a completed download
	return Dependency->GetProgress().Get(0.0f);
}

FText SSentryDependencyRow::GetButtonText() const
{
	switch (Dependency->GetStatus())
	{
	case ESentryDependencyStatus::Downloading:
		return FText::FromString(TEXT("Cancel"));
	case ESentryDependencyStatus::Ready:
		return FText::FromString(TEXT("Re-download"));
	case ESentryDependencyStatus::Failed:
		return FText::FromString(TEXT("Retry"));
	default:
		return FText::FromString(TEXT("Download"));
	}
}

FReply SSentryDependencyRow::OnButtonClicked()
{
	if (Dependency->GetStatus() == ESentryDependencyStatus::Downloading)
	{
		Dependency->Cancel();
	}
	else if (const TSharedPtr<FSentryDependencyManager> ManagerPtr = Manager.Pin())
	{
		ManagerPtr->Download(Dependency.ToSharedRef());
	}

	return FReply::Handled();
}
