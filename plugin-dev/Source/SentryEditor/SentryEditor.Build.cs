// Copyright (c) 2025 Sentry. All Rights Reserved.

using UnrealBuildTool;

public class SentryEditor : ModuleRules
{
    public SentryEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "EditorSubsystem",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "CoreUObject",
                "Engine",
                "UnrealEd",
                "Slate",
                "SlateCore",
                "EditorStyle",
                "Sentry",
                "PropertyEditor",
                "Projects",
                "HTTP",
                "UATHelper",
                "SharedSettingsWidgets",
                "SettingsEditor",
                "TargetPlatform"
            }
        );

        if (Target.Platform.IsInGroup(UnrealPlatformGroup.Windows))
        {
            AddEngineThirdPartyPrivateStaticDependencies(Target, "NVAftermath");
        }
    }
}
