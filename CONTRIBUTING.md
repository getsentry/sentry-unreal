# Contributing

We love receiving PRs from the community with features and fixes.
For big feature it's advised to raise an issue to discuss it first.

## Getting Started

### Prerequisites

- Unreal Engine 4.27 or newer
- [GitHub CLI](https://cli.github.com/) authenticated for downloading CI artifacts
- PowerShell 7+ for the `.ps1` examples on all platforms

### First Setup

To get started, clone the source code and run the initialization script:

```pwsh
# Clone the repository
git clone https://github.com/getsentry/sentry-unreal.git
cd sentry-unreal

# Run initialization (macOS/Linux)
./scripts/init.sh

# Run initialization (Windows)
./scripts/init-win.ps1
```

This script links the checked out version of the plugin (the [plugin-dev](./plugin-dev/) directory) to the playground project (the [sample](./sample/) directory) and downloads pre-built SDK dependencies from a successful CI run on the current branch or, if none is found, on `main`. It also downloads the pinned Sentry CLI and crash reporter.

> [!TIP]
> When working with a `sentry-unreal` fork, run `gh repo set-default` to select the default remote repository used for GitHub API queries (required for pulling plugin dependencies from CI). If you don't plan to configure the CI pipeline for your fork, it's recommended to set `getsentry/sentry-unreal` as the default remote.

After that, you can generate project files for SentryPlayground.uproject to open it in your IDE and make changes to the SDK as you would with any other Unreal project.

### Building Plugin Dependencies Locally

By default, the initialization scripts download pre-built SDK dependencies from CI. If you need to build platform dependencies locally (e.g., for development or debugging) you can use the `build-deps.ps1` script.

The plugin uses the following platform-specific SDKs:
- **[sentry-native](https://github.com/getsentry/sentry-native.git)** - Windows, Linux and macOS support (built for the host platform)
- **[sentry-cocoa](https://github.com/getsentry/sentry-cocoa.git)** - Mac and iOS support (requires macOS)
- **[sentry-java](https://github.com/getsentry/sentry-java.git)** - Android support (any platform)

The build script also supports the optional [Sentry Crash Reporter](https://github.com/getsentry/sentry-desktop-crash-reporter) via `-CrashReporter`.

Clone the dependencies you want to build. Replace each placeholder with the absolute path to its local checkout. You can set environment variables or pass the paths directly to the script.

```pwsh
# Set environment variables for this PowerShell session
$env:SENTRY_NATIVE_PATH = "<path-to-sentry-native>"
$env:SENTRY_COCOA_PATH = "<path-to-sentry-cocoa>"  # macOS only
$env:SENTRY_JAVA_PATH = "<path-to-sentry-java>"
$env:SENTRY_CRASH_REPORTER_PATH = "<path-to-sentry-desktop-crash-reporter>"

# Option 1: Build all dependencies for the current platform (uses environment variables)
./scripts/build-deps.ps1 -All

# Option 2: Build specific SDKs
./scripts/build-deps.ps1 -Native -Java
./scripts/build-deps.ps1 -Cocoa

# Option 3: Build with custom paths (without setting environment variables)
./scripts/build-deps.ps1 -Native -NativePath "<path-to-sentry-native>"
./scripts/build-deps.ps1 -Cocoa -CocoaPath "<path-to-sentry-cocoa>"
```

The script pre-builds the SDK binaries and copies them to `plugin-dev/Source/ThirdParty` directory, replacing any existing binaries.

> [!NOTE]
> On Windows and Linux, `-All` builds Native, Java and the crash reporter. On macOS it also builds Cocoa. Dependencies with no configured source path are skipped with a warning.

### Modifying Plugin Content

The [package snapshot](scripts/packaging/package.snapshot) lists the files in the packaged plugin.

If you add, delete or move files under `plugin-dev`, build the packages and check for changes to their contents.

```pwsh
./scripts/packaging/pack.ps1
./scripts/packaging/test-contents.ps1
```

If the comparison reports differences (exit code 3), check that they match your changes before accepting the snapshot. Missing or locally rebuilt dependencies can cause unrelated differences.

```pwsh
./scripts/packaging/test-contents.ps1 accept
```

Review and commit the updated snapshot if it changed.

CI will run a separate check to compare the actual plugin package contents against the snapshot file.

### Building for Consoles

The Sentry Unreal SDK provides [consoles support](https://docs.sentry.io/platforms/unreal/game-consoles/) via platform extensions:

- [PlayStation](https://github.com/getsentry/sentry-playstation)
- [Xbox](https://github.com/getsentry/sentry-xbox)
- [Nintendo Switch](https://github.com/getsentry/sentry-switch)

Replace the placeholders with the absolute paths to your extension checkouts and choose one of the setup options.

```pwsh
# Set environment variables for this PowerShell session
$env:SENTRY_SWITCH_PATH = "<path-to-sentry-switch>"
$env:SENTRY_PLAYSTATION_PATH = "<path-to-sentry-playstation>"
$env:SENTRY_XBOX_PATH = "<path-to-sentry-xbox>"

# Option 1: Setup all platforms
./scripts/init-consoles.ps1 -All

# Option 2: Setup specific platforms
./scripts/init-consoles.ps1 -Switch -Switch2 -PS5 -XSX -XB1 -WinGDK

# Option 3: Setup individual platform without configuring environment variables
./scripts/init-console-ext.ps1 -Platform Switch -ExtensionPath "<path-to-sentry-switch>"
```

These scripts pre-build the binaries required for consoles and copy them to sample project dir accordingly. They also symlink extension source files so that changes made while working with `sentry-unreal` are automatically tracked in the corresponding extension repositories.

> [!TIP]
> For more details about the environment and Unreal Engine setup required for console development, refer to the corresponding plugin extension repositories' `unreal/CONTRIBUTING.md` files.

## Plugin Structure

Sentry Unreal SDK consists of two modules:

1. `Sentry` - it declares the plugin API and contains separate implementations for each platform that is supported.
2. `SentryEditor` - contains editor utilities like customizations for plugin settings menu, tools allowing to re-compile or download dependencies, etc.

Other Sentry libraries are provided along with the plugin source code and can be found in the `plugin-dev/Source/ThirdParty` directory.

## Sample Project

There is a demo level (`SentryDemo.umap`) in project's Content folder which presents a simple UI allowing to send some test events to Sentry. `W_SentryDemo` blueprint implementation shows how to call the plugin API and can be used as a reference.

In order to run the demo level navigate to `Content Browser -> Content -> Maps` and open `SentryDemo` map. Hit play to launch the demo.

Refer to sample project [README.md](sample/README.md) for more details.

> [!IMPORTANT]
> When modifying binary assets in the sample project (e.g., Blueprints), use the **oldest** supported Unreal Engine version to maintain their compatibility across **all** supported versions. Refer to the `EngineAssociation` property in `sample/SentryPlayground.uproject` on the `main` branch for the correct version.

## Automation Testing

The sample project already enables the testing plugins. Open the `Session Frontend` window in the editor. On the `Automation` tab, select `Sentry` and click `Start Tests`.

Test sources are in `plugin-dev/Source/Sentry/Private/Tests` and `plugin-dev/Source/SentryEditor/Private/Tests`.

## Documentation

Sentry Unreal SDK has the official [documentation](https://docs.sentry.io/platforms/unreal/). When introducing a new feature, make sure it's properly documented by opening a corresponding pull request in the [sentry-docs](https://github.com/getsentry/sentry-docs) repository and linking it to your PR here.
