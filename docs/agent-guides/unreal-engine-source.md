# Unreal Engine Source

When researching how Unreal Engine implements specific features (subsystems, modules, plugins, build pipeline, etc.), check the `UNREAL_ENGINE_ROOT` environment variable for the path to a local UE source tree. Key source locations within the engine:

- `Engine/Source/Runtime/` - Core runtime modules (Core, CoreUObject, Engine, etc.)
- `Engine/Source/Editor/` - Editor modules
- `Engine/Source/Developer/` - Developer tools and utilities
- `Engine/Source/Programs/` - Standalone programs (UnrealBuildTool, AutomationTool, etc.)
- `Engine/Plugins/` - Built-in engine plugins

If the env var is not set, ask the user for the path before falling back to online documentation.
