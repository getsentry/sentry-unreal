// Copyright (c) 2026 Sentry. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class FSentryDependencyDownloader;
class FSentryDependencyManager;
struct FSlateBrush;

/**
 * Settings row showing the state of a single plugin runtime dependency along with the action available for it.
 */
class SSentryDependencyRow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSentryDependencyRow) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FSentryDependencyManager>& InManager, const TSharedRef<FSentryDependencyDownloader>& InDependency);

private:
	const FSlateBrush* GetIcon() const;
	FText GetDetailsText() const;
	FText GetStatusText() const;
	FSlateColor GetStatusColor() const;
	EVisibility GetProgressVisibility() const;
	TOptional<float> GetProgress() const;
	EVisibility GetButtonVisibility() const;
	FText GetButtonText() const;
	FReply OnButtonClicked();

	TWeakPtr<FSentryDependencyManager> Manager;
	TSharedPtr<FSentryDependencyDownloader> Dependency;

	FText DownloadDetailsText;
};
