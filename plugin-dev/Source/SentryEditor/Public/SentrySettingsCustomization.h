// Copyright (c) 2025 Sentry. All Rights Reserved.

#pragma once

#include "IDetailCustomization.h"

class FSentryCrashHandlerDownloader;
class FSentryCrashReporterDownloader;
class FSentrySymToolsDownloader;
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

	void DrawGeneralNotice(IDetailLayoutBuilder& DetailBuilder);
	void DrawCrashHandlerNotice(IDetailLayoutBuilder& DetailBuilder);
	void DrawSentryCrashReporterSection(IDetailLayoutBuilder& DetailBuilder);
	void DrawUnrealCrashReporterNotice(IDetailLayoutBuilder& DetailBuilder);
	void DrawDebugSymbolsNotice(IDetailLayoutBuilder& DetailBuilder);

	void SetPropertiesUpdateHandler(IDetailLayoutBuilder& DetailBuilder);

	TSharedRef<SWidget> MakeGeneralSettingsStatusRow(FName IconName, FText Message, FText ButtonMessage);
	TSharedRef<SWidget> MakeLinuxBinariesStatusRow(FName IconName, FText Message, FText ButtonMessage);
	TSharedRef<SWidget> MakeSentryCliStatusRow(FName IconName, FText Message, FText ButtonMessage);
	TSharedRef<SWidget> MakeCrashReporterStatusRow(FName IconName, FText Message, FText ButtonMessage);
	TSharedRef<SWidget> MakeCrashHandlerStatusRow(FName IconName, FText Message, FText ButtonMessage);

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
	int32 GetSentryCliStatusAsInt() const;
	int32 GetCrashReporterStatusAsInt() const;
	int32 GetCrashHandlerStatusAsInt() const;

	TSharedPtr<IPropertyHandle> ProjectNameHandle;
	TSharedPtr<IPropertyHandle> OrganizationNameHandle;
	TSharedPtr<IPropertyHandle> AuthTokenHandle;

	TSharedPtr<FSentrySymToolsDownloader> CliDownloader;
	TSharedPtr<FSentryCrashReporterDownloader> CrashReporterDownloader;
	TSharedPtr<FSentryCrashHandlerDownloader> CrashHandlerDownloader;

	static const FString DefaultCrcEndpoint;

	bool IsCompilingLinuxBinaries;
};
