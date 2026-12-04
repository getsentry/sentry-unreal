// Copyright (c) 2025 Sentry. All Rights Reserved.

#pragma once

#include "Framework/SlateDelegates.h"
#include "IDetailCustomization.h"
#include "Input/Reply.h"

class FSentryDependencyManager;
class IDetailCategoryBuilder;
class IPropertyHandle;
class FSlateHyperlinkRun;
class SWidget;

enum class ESentrySettingsStatus : uint8
{
	DsnMissing = 0,
	Modified,
	Configured
};

enum class ESentryLinuxBinariesStatus : uint8
{
	Missing = 0,
	Compiling,
	Configured
};

class FSentrySettingsCustomization : public IDetailCustomization
{
public:
	FSentrySettingsCustomization();
	virtual ~FSentrySettingsCustomization();

	static TSharedRef<IDetailCustomization> MakeInstance();

	/** IDetailCustomization implementation */
	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;

private:
	void SetCategoryOrder(IDetailLayoutBuilder& DetailBuilder);

	void DrawDependenciesSection(IDetailLayoutBuilder& DetailBuilder);
	void DrawMissingDependencyNotice(IDetailCategoryBuilder& Category, FName DependencyId);
	void DrawGeneralNotice(IDetailLayoutBuilder& DetailBuilder);
	void DrawCrashHandlerNotice(IDetailLayoutBuilder& DetailBuilder);
	void DrawSentryCrashReporterSection(IDetailLayoutBuilder& DetailBuilder);
	void DrawUnrealCrashReporterNotice(IDetailLayoutBuilder& DetailBuilder);
	void DrawDebugSymbolsNotice(IDetailLayoutBuilder& DetailBuilder);

	void SetPropertiesUpdateHandler(IDetailLayoutBuilder& DetailBuilder);

	TSharedRef<SWidget> MakeStatusRow(FName IconName, FText Message, FText ButtonMessage = FText(), FOnClicked OnButtonClicked = FOnClicked());

	FReply CompileLinuxBinaries();

	void UpdateProjectName();
	void UpdateOrganizationName();
	void UpdateAuthToken();

	void UpdatePropertiesFile(const FString& PropertyName, const FString& PropertyValue);
	void UpdateCrcConfig(const FString& Url);

	// Gets path to CRC's DefaultEngine.ini in engine directory
	FString GetCrcConfigPath() const;
	// Gets path to plugin's Linux pre-compiled binaries directory
	FString GetLinuxBinariesDirPath() const;

	int32 GetGeneralSettingsStatusAsInt() const;
	int32 GetLinuxBinariesStatusAsInt() const;

	TSharedPtr<FSentryDependencyManager> GetDependencyManager() const;

	TSharedPtr<IPropertyHandle> ProjectNameHandle;
	TSharedPtr<IPropertyHandle> OrganizationNameHandle;
	TSharedPtr<IPropertyHandle> AuthTokenHandle;

	static const FString DefaultCrcEndpoint;

	bool IsCompilingLinuxBinaries;
};
