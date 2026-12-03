// Copyright (c) 2026 Sentry. All Rights Reserved.

#include "SentryDependencyDownloader.h"

#include "Misc/AutomationTest.h"
#include "Misc/EngineVersionComparison.h"

#if WITH_AUTOMATION_TESTS

#if UE_VERSION_OLDER_THAN(5, 5, 0)
static constexpr EAutomationTestFlags::Type SentryDependencyDownloaderApplicationContextMask = EAutomationTestFlags::ApplicationContextMask;
#else
static constexpr EAutomationTestFlags SentryDependencyDownloaderApplicationContextMask = EAutomationTestFlags_ApplicationContextMask;
#endif

class FSentryTestDependencyDownloader : public FSentryDependencyDownloader
{
public:
	virtual FName GetId() const override { return TEXT("Test"); }
	virtual FText GetDisplayName() const override { return FText::FromString(TEXT("Test")); }
	virtual FText GetDescription() const override { return FText::GetEmpty(); }
	virtual FText GetMissingMessage() const override { return FText::GetEmpty(); }
	virtual FString GetVersion() const override { return FString(); }

	bool bInstalled = false;

protected:
	virtual TArray<FSentryDependencyArtifact> GetArtifacts() const override { return TArray<FSentryDependencyArtifact>(); }
	virtual bool IsInstalled() const override { return bInstalled; }
};

BEGIN_DEFINE_SPEC(SentryDependencyDownloaderSpec, "Sentry.SentryDependencyDownloader", EAutomationTestFlags::ProductFilter | SentryDependencyDownloaderApplicationContextMask)
END_DEFINE_SPEC(SentryDependencyDownloaderSpec)

void SentryDependencyDownloaderSpec::Define()
{
	Describe("FindProperty", [this]()
	{
		It("should return the value of the given key", [this]()
		{
			const TArray<FString> Lines = { TEXT("version=1.2.3"), TEXT("repo=https://github.com/getsentry/sentry-unreal") };

			TestEqual("Version", FSentryDependencyDownloader::FindProperty(Lines, TEXT("version")), FString(TEXT("1.2.3")));
			TestEqual("Repo", FSentryDependencyDownloader::FindProperty(Lines, TEXT("repo")), FString(TEXT("https://github.com/getsentry/sentry-unreal")));
		});

		It("should trim whitespace around lines and values", [this]()
		{
			const TArray<FString> Lines = { TEXT("  version= 1.2.3 \r") };

			TestEqual("Version", FSentryDependencyDownloader::FindProperty(Lines, TEXT("version")), FString(TEXT("1.2.3")));
		});

		It("should return an empty string for unknown keys", [this]()
		{
			const TArray<FString> Lines = { TEXT("version=1.2.3") };

			TestTrue("Unknown key", FSentryDependencyDownloader::FindProperty(Lines, TEXT("repo")).IsEmpty());
		});
	});

	Describe("GetStatus", [this]()
	{
		It("should be missing when files aren't in place", [this]()
		{
			const TSharedRef<FSentryTestDependencyDownloader> Downloader = MakeShared<FSentryTestDependencyDownloader>();

			TestTrue("Status", Downloader->GetStatus() == ESentryDependencyStatus::Missing);
		});

		It("should be ready when files are in place", [this]()
		{
			const TSharedRef<FSentryTestDependencyDownloader> Downloader = MakeShared<FSentryTestDependencyDownloader>();
			Downloader->bInstalled = true;

			TestTrue("Status", Downloader->GetStatus() == ESentryDependencyStatus::Ready);
		});

		It("should be failed when there is nothing to download", [this]()
		{
			AddExpectedError(TEXT("download failed"), EAutomationExpectedErrorFlags::Contains, 1);

			const TSharedRef<FSentryTestDependencyDownloader> Downloader = MakeShared<FSentryTestDependencyDownloader>();

			ESentryDependencyDownloadResult Result = ESentryDependencyDownloadResult::Succeeded;
			Downloader->OnDownloadFinished().AddLambda([&Result](const TSharedRef<FSentryDependencyDownloader>&, ESentryDependencyDownloadResult InResult)
			{
				Result = InResult;
			});

			Downloader->Download();

			TestTrue("Result", Result == ESentryDependencyDownloadResult::Failed);
			TestTrue("Status", Downloader->GetStatus() == ESentryDependencyStatus::Failed);
			TestFalse("Error", Downloader->GetLastError().IsEmpty());
		});
	});
}

#endif
