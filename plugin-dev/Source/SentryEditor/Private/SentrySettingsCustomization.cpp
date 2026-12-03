// Copyright (c) 2025 Sentry. All Rights Reserved.

#include "SentrySettingsCustomization.h"
#include "SSentryDependencyRow.h"
#include "SentryCrashHandlerDownloader.h"
#include "SentryCrashReporterDownloader.h"
#include "SentryDependencyManager.h"
#include "SentryEditorSubsystem.h"
#include "SentryModule.h"
#include "SentrySettings.h"
#include "SentrySettingsLabels.h"
#include "SentrySubsystem.h"
#include "SentrySymToolsDownloader.h"

#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "Editor.h"
#include "IUATHelperModule.h"

#include "Engine/Engine.h"
#include "HAL/FileManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/EngineVersionComparison.h"
#include "Misc/Paths.h"
#include "PropertyHandle.h"

#include "Interfaces/IPluginManager.h"
#include "Runtime/Launch/Resources/Version.h"

#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/Text/STextBlock.h"

#if UE_VERSION_OLDER_THAN(5, 0, 0)
#include "EditorStyleSet.h"
#else
#include "Styling/AppStyle.h"
#endif

#if UE_VERSION_OLDER_THAN(5, 0, 0)
#include "HAL/PlatformFilemanager.h"
#else
#include "HAL/PlatformFileManager.h"
#endif

const FString FSentrySettingsCustomization::DefaultCrcEndpoint = TEXT("https://datarouter.ol.epicgames.com/datarouter/api/v1/public/data");

void OnDocumentationLinkClicked(const FSlateHyperlinkRun::FMetadata& Metadata);

FSentrySettingsCustomization::FSentrySettingsCustomization()
	: IsCompilingLinuxBinaries(false)
{
}

FSentrySettingsCustomization::~FSentrySettingsCustomization()
{
}

TSharedRef<IDetailCustomization> FSentrySettingsCustomization::MakeInstance()
{
	return MakeShareable(new FSentrySettingsCustomization);
}

void FSentrySettingsCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	SetCategoryOrder(DetailBuilder);

	DrawDependenciesSection(DetailBuilder);
	DrawGeneralNotice(DetailBuilder);
	DrawCrashHandlerNotice(DetailBuilder);
	DrawDebugSymbolsNotice(DetailBuilder);
	DrawSentryCrashReporterSection(DetailBuilder);
	DrawUnrealCrashReporterNotice(DetailBuilder);
	FSentrySettingsLabels::AddLabels(DetailBuilder);

	SetPropertiesUpdateHandler(DetailBuilder);
}

void FSentrySettingsCustomization::SetCategoryOrder(IDetailLayoutBuilder& DetailBuilder)
{
	static const TCHAR* Categories[] = {
		TEXT("Dependencies"),
		TEXT("Core"),
		TEXT("Crash Handling"),
		TEXT("Enriching Events"),
		TEXT("App Hangs"),
		TEXT("Release Health"),
		TEXT("Tracing"),
		TEXT("Logs"),
		TEXT("Metrics"),
		TEXT("Hooks"),
		TEXT("Privacy & PII"),
		TEXT("Transport"),
		TEXT("Offline Caching"),
		TEXT("Session Replay"),
		TEXT("Game State Capture"),
		TEXT("Debug Symbols"),
		TEXT("Sentry Crash Reporter"),
		TEXT("Unreal Crash Reporter")
	};

	for (const TCHAR* Category : Categories)
	{
		DetailBuilder.EditCategory(Category);
	}
}

void FSentrySettingsCustomization::DrawGeneralNotice(IDetailLayoutBuilder& DetailBuilder)
{
	IDetailCategoryBuilder& GeneralCategory = DetailBuilder.EditCategory(TEXT("Core"));

	TSharedRef<SWidget> GeneralMissingDsnWidget = MakeStatusRow(FName(TEXT("SettingsEditor.WarningIcon")),
		FText::FromString(TEXT("Sentry DSN is not configured.")));

	TSharedRef<SWidget> GeneralModifiedWidget = MakeStatusRow(FName(TEXT("SettingsEditor.WarningIcon")),
		FText::FromString(TEXT("Sentry settings were modified.")), FText::FromString(TEXT("Apply")),
		FOnClicked::CreateLambda([]() -> FReply
	{
		USentrySubsystem* SentrySubsystem = GEngine->GetEngineSubsystem<USentrySubsystem>();
		SentrySubsystem->Close();
		SentrySubsystem->Initialize();

		USentrySettings* Settings = FSentryModule::Get().GetSettings();
		Settings->ClearDirtyFlag();

		return FReply::Handled();
	}));

	TSharedRef<SWidget> GeneralConfiguredWidget = MakeStatusRow(FName(TEXT("SettingsEditor.GoodIcon")),
		FText::FromString(TEXT("Sentry is configured.")));

	// clang-format off
	GeneralCategory.AddCustomRow(FText::FromString(TEXT("Core")), false)
		.WholeRowWidget
		[
			SNew(SBorder)
			.Padding(8.0f)
			[
				SNew(SWidgetSwitcher)
				.WidgetIndex(this, &FSentrySettingsCustomization::GetGeneralSettingsStatusAsInt)
				+SWidgetSwitcher::Slot()
				[
					GeneralMissingDsnWidget
				]
				+SWidgetSwitcher::Slot()
				[
					GeneralModifiedWidget
				]
				+SWidgetSwitcher::Slot()
				[
					GeneralConfiguredWidget
				]
			]
		];
	// clang-format on

#if PLATFORM_WINDOWS
	if (FSentryModule::Get().IsMarketplaceVersion())
	{
		TSharedRef<SWidget> LinuxBinariesMissingWidget = MakeStatusRow(FName(TEXT("SettingsEditor.WarningIcon")),
			FText::FromString(TEXT("Sentry Linux pre-compiled binaries are missing.")), FText::FromString(TEXT("Compile")),
			FOnClicked::CreateSP(this, &FSentrySettingsCustomization::CompileLinuxBinaries));

		TSharedRef<SWidget> LinuxBinariesCompilingWidget = MakeStatusRow(FName(TEXT("SettingsEditor.WarningIcon")),
			FText::FromString(TEXT("Compiling Sentry for Linux...")));

		TSharedRef<SWidget> LinuxBinariesConfiguredWidget = MakeStatusRow(FName(TEXT("SettingsEditor.GoodIcon")),
			FText::FromString(TEXT("Sentry Linux pre-compiled binaries are ready.")));

		// clang-format off
		GeneralCategory.AddCustomRow(FText::FromString(TEXT("Core")), false)
			.WholeRowWidget
			[
				SNew(SBorder)
				.Padding(8.0f)
				[
					SNew(SWidgetSwitcher)
					.WidgetIndex(this, &FSentrySettingsCustomization::GetLinuxBinariesStatusAsInt)
					+SWidgetSwitcher::Slot()
					[
						LinuxBinariesMissingWidget
					]
					+SWidgetSwitcher::Slot()
					[
						LinuxBinariesCompilingWidget
					]
					+SWidgetSwitcher::Slot()
					[
						LinuxBinariesConfiguredWidget
					]
				]
			];
		// clang-format on
	}
#endif
}

void FSentrySettingsCustomization::DrawDependenciesSection(IDetailLayoutBuilder& DetailBuilder)
{
	const TSharedPtr<FSentryDependencyManager> Manager = GetDependencyManager();

	if (!Manager.IsValid())
	{
		return;
	}

	const TWeakPtr<FSentryDependencyManager> WeakManager = Manager;

	IDetailCategoryBuilder& DependenciesCategory = DetailBuilder.EditCategory(TEXT("Dependencies"));

	// The section is expanded only when something needs attention, regardless of the state it was left in.
	// It also stays expanded after a download since the details panel can be rebuilt once files are in place.
	DependenciesCategory.InitiallyCollapsed(Manager->AreAllReady() && !Manager->HasDownloadActivity());
	DependenciesCategory.RestoreExpansionState(false);

	// Without the saved state the initial one is re-applied on every details tree refresh, so it has to follow the actual one
	IDetailCategoryBuilder* DependenciesCategoryPtr = &DependenciesCategory;
	DependenciesCategory.OnExpansionChanged(FOnBooleanValueChanged::CreateLambda([DependenciesCategoryPtr](bool bIsExpanded)
	{
		DependenciesCategoryPtr->InitiallyCollapsed(!bIsExpanded);
	}));

	// clang-format off
	DependenciesCategory.HeaderContent(
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Center)
		.Padding(8.0f, 0.0f)
		[
			SNew(STextBlock)
			.Text_Lambda([WeakManager]() -> FText
			{
				const TSharedPtr<FSentryDependencyManager> ManagerPtr = WeakManager.Pin();
				if (!ManagerPtr.IsValid())
				{
					return FText::GetEmpty();
				}

				return ManagerPtr->AreAllReady()
					? FText::FromString(TEXT("All ready"))
					: FText::FromString(FString::Printf(TEXT("%d of %d ready"), ManagerPtr->GetReadyCount(), ManagerPtr->GetDependencies().Num()));
			})
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(0.0f, 0.0f, 8.0f, 0.0f)
		[
			SNew(SButton)
			.Text(FText::FromString(TEXT("Download missing")))
			.ToolTipText(FText::FromString(TEXT("Download all plugin dependencies which are missing.")))
			.Visibility_Lambda([WeakManager]() -> EVisibility
			{
				const TSharedPtr<FSentryDependencyManager> ManagerPtr = WeakManager.Pin();
				return ManagerPtr.IsValid() && !ManagerPtr->AreAllReady() ? EVisibility::Visible : EVisibility::Collapsed;
			})
			.OnClicked_Lambda([WeakManager]() -> FReply
			{
				if (const TSharedPtr<FSentryDependencyManager> ManagerPtr = WeakManager.Pin())
				{
					ManagerPtr->DownloadMissing();
				}

				return FReply::Handled();
			})
		]);
	// clang-format on

	for (const TSharedRef<FSentryDependencyDownloader>& Dependency : Manager->GetDependencies())
	{
		// clang-format off
		DependenciesCategory.AddCustomRow(Dependency->GetDisplayName(), false)
			.WholeRowWidget
			[
				SNew(SSentryDependencyRow, Manager.ToSharedRef(), Dependency)
			];
		// clang-format on
	}
}

void FSentrySettingsCustomization::DrawMissingDependencyNotice(IDetailCategoryBuilder& Category, FName DependencyId)
{
	const TSharedPtr<FSentryDependencyManager> Manager = GetDependencyManager();
	const TSharedPtr<FSentryDependencyDownloader> Dependency = Manager.IsValid() ? Manager->FindDependency(DependencyId) : nullptr;

	if (!Dependency.IsValid())
	{
		return;
	}

	const TWeakPtr<FSentryDependencyDownloader> WeakDependency = Dependency;

	const FText Message = FText::FromString(FString::Printf(TEXT("%s See the Dependencies section at the top of this page."), *Dependency->GetMissingMessage().ToString()));

	// clang-format off
	Category.AddCustomRow(Dependency->GetDisplayName(), false)
		.Visibility(TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateLambda([WeakDependency]() -> EVisibility
		{
			const TSharedPtr<FSentryDependencyDownloader> DependencyPtr = WeakDependency.Pin();
			return DependencyPtr.IsValid() && DependencyPtr->GetStatus() != ESentryDependencyStatus::Ready ? EVisibility::Visible : EVisibility::Collapsed;
		})))
		.WholeRowWidget
		[
			SNew(SBorder)
			.Padding(8.0f)
			[
				MakeStatusRow(FName(TEXT("SettingsEditor.WarningIcon")), Message)
			]
		];
	// clang-format on
}

void FSentrySettingsCustomization::DrawCrashHandlerNotice(IDetailLayoutBuilder& DetailBuilder)
{
	DrawMissingDependencyNotice(DetailBuilder.EditCategory(TEXT("Crash Handling")), FSentryCrashHandlerDownloader::Id);
}

void FSentrySettingsCustomization::DrawSentryCrashReporterSection(IDetailLayoutBuilder& DetailBuilder)
{
	IDetailCategoryBuilder& SentryCrashReporterCategory = DetailBuilder.EditCategory(TEXT("Sentry Crash Reporter"));

#if UE_VERSION_OLDER_THAN(5, 0, 0)
	const ISlateStyle& Style = FEditorStyle::Get();
#else
	const ISlateStyle& Style = FAppStyle::Get();
#endif

	DrawMissingDependencyNotice(SentryCrashReporterCategory, FSentryCrashReporterDownloader::Id);

	// clang-format off
	SentryCrashReporterCategory.AddCustomRow(FText::FromString(TEXT("SentryCrashReporter")), false)
		.WholeRowWidget
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.Padding(1)
			.AutoHeight()
			[
				SNew(SBorder)
				.Padding(1)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.Padding(FMargin(10, 10, 10, 10))
					.FillWidth(1.0f)
					[
						SNew(SRichTextBlock)
							.Text(FText::FromString(TEXT("Sentry Crash Reporter is a standalone application that can be used instead of the default Unreal Crash Reporter. "
								"It lets users review crash details (tags, context, stacktrace) and submit feedback before the report is sent to Sentry. "
								"Supported on all desktop platforms (on macOS the <RichTextBlock.TextHighlight>native crash backend</> must be enabled). "
								"For symbolicated stacktraces in Shipping builds, enable \"Include Debug Files in Shipping Builds\" in packaging settings.")))
							.TextStyle(Style, "MessageLog")
							.DecoratorStyleSet(&Style)
							.AutoWrapText(true)
					]
				]
			]
			+ SVerticalBox::Slot()
			.Padding(FMargin(0, 10, 0, 10))
			.VAlign(VAlign_Top)
			[
				SNew(SRichTextBlock)
				.Text(FText::FromString(TEXT("<a id=\"browser\" href=\"https://docs.sentry.io/platforms/unreal/configuration/crash-reporter/sentry-crash-reporter/#sentry-crash-reporter\">View the Sentry Crash Reporter setup documentation -></>")))
				.AutoWrapText(true)
				.DecoratorStyleSet(&FCoreStyle::Get())
				+ SRichTextBlock::HyperlinkDecorator(TEXT("browser"), FSlateHyperlinkRun::FOnClick::CreateStatic(&OnDocumentationLinkClicked))
			]
		];
	// clang-format on
}

void FSentrySettingsCustomization::DrawUnrealCrashReporterNotice(IDetailLayoutBuilder& DetailBuilder)
{
	IDetailCategoryBuilder& CrashReporterCategory = DetailBuilder.EditCategory(TEXT("Unreal Crash Reporter"));

	TSharedPtr<IPropertyHandle> CrashReporterUrlHandle = DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(USentrySettings, CrashReporterUrl));

#if UE_VERSION_OLDER_THAN(5, 0, 0)
	const ISlateStyle& Style = FEditorStyle::Get();
#else
	const ISlateStyle& Style = FAppStyle::Get();
#endif

	// clang-format off
	CrashReporterCategory.AddCustomRow(FText::FromString(TEXT("CrashReporter")), false)
		.WholeRowWidget
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.Padding(1)
			.AutoHeight()
			[
				SNew(SBorder)
				.Padding(1)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.Padding(FMargin(10, 10, 10, 10))
					.FillWidth(1.0f)
					[
						SNew(SRichTextBlock)
							.Text(FText::FromString(TEXT("In order to configure Unreal Crash Reporter use Sentry's Unreal Engine Endpoint from the Client Keys settings page. "
								"This will include which project within Sentry you want to see the crashes arriving in real time. "
								"Note that it's accomplished by modifying the `CrashReportClient` section in the global <RichTextBlock.TextHighlight>DefaultEngine.ini</> file. "
								"Changing the engine is necessary for this to work!")))
							.TextStyle(Style, "MessageLog")
							.DecoratorStyleSet(&Style)
							.AutoWrapText(true)
					]
				]
			]
			+ SVerticalBox::Slot()
			.Padding(FMargin(0, 10, 0, 10))
			.VAlign(VAlign_Top)
			[
				SNew(SRichTextBlock)
				.Text(FText::FromString(TEXT("<a id=\"browser\" href=\"https://docs.sentry.io/platforms/unreal/configuration/crash-reporter/crash-reporter-client/\">View the Unreal Crash Reporter setup documentation -></>")))
				.AutoWrapText(true)
				.DecoratorStyleSet(&FCoreStyle::Get())
				+ SRichTextBlock::HyperlinkDecorator(TEXT("browser"), FSlateHyperlinkRun::FOnClick::CreateStatic(&OnDocumentationLinkClicked))
			]
			+ SVerticalBox::Slot()
			.Padding(FMargin(0, 10, 0, 10))
			.AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(FMargin(0, 0, 5, 0))
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					.ContentPadding(FMargin(8, 2))
					.OnClicked_Lambda([this, CrashReporterUrlHandle]() -> FReply
					{
						FString CrcEndpoint;
						CrashReporterUrlHandle->GetValue(CrcEndpoint);
						UpdateCrcConfig(CrcEndpoint);
						return FReply::Handled();
					})
					.Text(FText::FromString(TEXT("Update global settings")))
					.ToolTipText(FText::FromString(TEXT("Update global crash reporter settings in DefaultEngine.ini configuration file.")))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(FMargin(5, 0, 5, 0))
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					.ContentPadding(FMargin(8, 2))
					.OnClicked_Lambda([this]() -> FReply
					{
						UpdateCrcConfig(DefaultCrcEndpoint);
						return FReply::Handled();
					})
					.Text(FText::FromString("Reset"))
					.ToolTipText(FText::FromString(TEXT("Reset crash reporter settings to defaults.")))
				]
			]
		];
	// clang-format on
}

void FSentrySettingsCustomization::DrawDebugSymbolsNotice(IDetailLayoutBuilder& DetailBuilder)
{
	IDetailCategoryBuilder& DebugSymbolsCategory = DetailBuilder.EditCategory(TEXT("Debug Symbols"));

	DrawMissingDependencyNotice(DebugSymbolsCategory, FSentrySymToolsDownloader::Id);

#if UE_VERSION_OLDER_THAN(5, 0, 0)
	const ISlateStyle& Style = FEditorStyle::Get();
#else
	const ISlateStyle& Style = FAppStyle::Get();
#endif

	// clang-format off
	DebugSymbolsCategory.AddCustomRow(FText::FromString(TEXT("DebugSymbols")), false)
		.WholeRowWidget
		[
			SNew(SBorder)
			.Padding(1)
			[
				SNew(SBorder)
				.Padding(1)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.Padding(FMargin(10, 10, 10, 10))
					.FillWidth(1.0f)
					[
						SNew(SRichTextBlock)
							.Text(FText::FromString(TEXT("Note that the Sentry SDK automatically creates a <RichTextBlock.TextHighlight>sentry.properties</> file at project root to store the configuration, "
								"that should <RichTextBlock.TextHighlight>NOT</> be made publicly available. Alternatively, set up the environment variables "
								"'SENTRY_PROJECT', 'SENTRY_ORG' and 'SENTRY_AUTH_TOKEN' with the necessary information to upload debug symbols on the build agent.")))
							.TextStyle(Style, "MessageLog")
							.DecoratorStyleSet(&Style)
							.AutoWrapText(true)
					]
				]
			]
		];
	// clang-format on
}

void FSentrySettingsCustomization::SetPropertiesUpdateHandler(IDetailLayoutBuilder& DetailBuilder)
{
	const FSimpleDelegate OnUpdateProjectName = FSimpleDelegate::CreateSP(this, &FSentrySettingsCustomization::UpdateProjectName);
	ProjectNameHandle = DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(USentrySettings, ProjectName));
	ProjectNameHandle->SetOnPropertyValueChanged(OnUpdateProjectName);

	const FSimpleDelegate OnUpdateOrganizationName = FSimpleDelegate::CreateSP(this, &FSentrySettingsCustomization::UpdateOrganizationName);
	OrganizationNameHandle = DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(USentrySettings, OrgName));
	OrganizationNameHandle->SetOnPropertyValueChanged(OnUpdateOrganizationName);

	const FSimpleDelegate OnUpdateAuthToken = FSimpleDelegate::CreateSP(this, &FSentrySettingsCustomization::UpdateAuthToken);
	AuthTokenHandle = DetailBuilder.GetProperty(GET_MEMBER_NAME_CHECKED(USentrySettings, AuthToken));
	AuthTokenHandle->SetOnPropertyValueChanged(OnUpdateAuthToken);
}

TSharedRef<SWidget> FSentrySettingsCustomization::MakeStatusRow(FName IconName, FText Message, FText ButtonMessage, FOnClicked OnButtonClicked)
{
	// clang-format off
	TSharedRef<SHorizontalBox> Result = SNew(SHorizontalBox)
		+SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SImage)
	#if UE_VERSION_OLDER_THAN(5, 0, 0)
			.Image(FEditorStyle::Get().GetBrush(IconName))
	#else
			.Image(FAppStyle::Get().GetBrush(IconName))
	#endif
		]

		+SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.Padding(16.0f, 0.0f)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.ColorAndOpacity(FLinearColor::White)
			.ShadowColorAndOpacity(FLinearColor::Black)
			.ShadowOffset(FVector2D::UnitVector)
			.Text(Message)
		];
	// clang-format on

	if (!ButtonMessage.IsEmpty())
	{
		// clang-format off
		Result->AddSlot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(SButton)
				.OnClicked(OnButtonClicked)
				.Text(ButtonMessage)
			];
		// clang-format on
	}

	return Result;
}

FReply FSentrySettingsCustomization::CompileLinuxBinaries()
{
	IsCompilingLinuxBinaries = true;

	// In case the plugin installed via Epic Games launcher it's supposed to be <EngineDir>/Plugins/Marketplace/Sentry
	const FString PluginPath = FPaths::ConvertRelativePathToFull(IPluginManager::Get().FindPlugin(TEXT("Sentry"))->GetBaseDir());

	const FString TempLinuxBinariesPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Intermediate"), TEXT("SentryLinuxBinaries")));

	FString CommandLine = FString::Printf(TEXT("BuildPlugin -Plugin=\"%s/Sentry.uplugin\" -Package=\"%s\" -CreateSubFolder -TargetPlatforms=Linux"), *PluginPath, *TempLinuxBinariesPath);

	IUATHelperModule::Get().CreateUatTask(CommandLine, FText::FromString("Windows"),
		FText::FromString("Compiling Sentry for Linux"),
		FText::FromString("Compile Sentry Linux"),
#if UE_VERSION_OLDER_THAN(5, 1, 0)
		FEditorStyle::GetBrush(TEXT("MainFrame.CookContent")),
#else
		FAppStyle::GetBrush(TEXT("MainFrame.CookContent")),
		nullptr,
#endif
		[this, TempLinuxBinariesPath](FString result, double X)
	{
		if (result.Equals(TEXT("Completed")))
		{
			FPlatformFileManager::Get().GetPlatformFile().CopyDirectoryTree(*GetLinuxBinariesDirPath(),
				*FPaths::Combine(TempLinuxBinariesPath, TEXT("Intermediate"), TEXT("Build"), TEXT("Linux")), true);
		}

		IsCompilingLinuxBinaries = false;
	});

	return FReply::Handled();
}

void FSentrySettingsCustomization::UpdateProjectName()
{
	FString Value;
	ProjectNameHandle->GetValue(Value);

	UpdatePropertiesFile(TEXT("defaults.project"), Value);
}

void FSentrySettingsCustomization::UpdateOrganizationName()
{
	FString Value;
	OrganizationNameHandle->GetValue(Value);

	UpdatePropertiesFile(TEXT("defaults.org"), Value);
}

void FSentrySettingsCustomization::UpdateAuthToken()
{
	FString Value;
	AuthTokenHandle->GetValue(Value);

	UpdatePropertiesFile(TEXT("auth.token"), Value);
}

void FSentrySettingsCustomization::UpdatePropertiesFile(const FString& PropertyName, const FString& PropertyValue)
{
	const FString PropertiesFilePath = FPaths::Combine(FPaths::ProjectDir(), TEXT("sentry.properties"));

	FConfigFile PropertiesFile;

	if (FPaths::FileExists(PropertiesFilePath))
	{
		PropertiesFile.Read(PropertiesFilePath);
	}

	PropertiesFile.SetString(TEXT("Sentry"), *PropertyName, *PropertyValue);
	PropertiesFile.Write(PropertiesFilePath);
}

void FSentrySettingsCustomization::UpdateCrcConfig(const FString& Url)
{
	if (Url.IsEmpty())
	{
		return;
	}

	const FString CrcConfigFilePath = GetCrcConfigPath();

	if (!FPaths::FileExists(CrcConfigFilePath))
	{
		return;
	}

	FConfigCacheIni CrcConfigFile(EConfigCacheType::DiskBacked);
	CrcConfigFile.LoadFile(CrcConfigFilePath);

	const FString CrcSectionName = FString(TEXT("CrashReportClient"));

	const FString DataRouterUrlKey = FString(TEXT("DataRouterUrl"));
	const FString DataRouterUrlValue = Url;

	CrcConfigFile.SetString(*CrcSectionName, *DataRouterUrlKey, *DataRouterUrlValue, CrcConfigFilePath);
}

FString FSentrySettingsCustomization::GetCrcConfigPath() const
{
	return FPaths::Combine(FPaths::EngineDir(), TEXT("Programs"), TEXT("CrashReportClient"), TEXT("Config"), TEXT("DefaultEngine.ini"));
}

FString FSentrySettingsCustomization::GetLinuxBinariesDirPath() const
{
	const FString PluginPath = IPluginManager::Get().FindPlugin(TEXT("Sentry"))->GetBaseDir();
	return FPaths::Combine(PluginPath, TEXT("Intermediate"), TEXT("Build"), TEXT("Linux"));
}

int32 FSentrySettingsCustomization::GetGeneralSettingsStatusAsInt() const
{
	USentrySettings* Settings = FSentryModule::Get().GetSettings();

	if (Settings->Dsn.IsEmpty())
	{
		return static_cast<int32>(ESentrySettingsStatus::DsnMissing);
	}

	if (Settings->IsDirty())
	{
		return static_cast<int32>(ESentrySettingsStatus::Modified);
	}

	return static_cast<int32>(ESentrySettingsStatus::Configured);
}

int32 FSentrySettingsCustomization::GetLinuxBinariesStatusAsInt() const
{
	if (IsCompilingLinuxBinaries)
	{
		return static_cast<int32>(ESentryLinuxBinariesStatus::Compiling);
	}

	if (IFileManager::Get().DirectoryExists(*GetLinuxBinariesDirPath()))
	{
		return static_cast<int32>(ESentryLinuxBinariesStatus::Configured);
	}

	return static_cast<int32>(ESentryLinuxBinariesStatus::Missing);
}

TSharedPtr<FSentryDependencyManager> FSentrySettingsCustomization::GetDependencyManager() const
{
	USentryEditorSubsystem* EditorSubsystem = GEditor ? GEditor->GetEditorSubsystem<USentryEditorSubsystem>() : nullptr;
	return EditorSubsystem ? EditorSubsystem->GetDependencyManager() : nullptr;
}

void OnDocumentationLinkClicked(const FSlateHyperlinkRun::FMetadata& Metadata)
{
	const FString* UrlPtr = Metadata.Find(TEXT("href"));
	if (UrlPtr)
	{
		FPlatformProcess::LaunchURL(**UrlPtr, nullptr, nullptr);
	}
}
