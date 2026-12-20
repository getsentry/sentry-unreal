---
name: build-deps
description: Rebuilds SDK dependencies or the Sentry Crash Reporter from local checkouts. Use to test unreleased changes or refresh the plugin's ThirdParty binaries.
---

# Build local dependencies

Select only the requested components. Use `-Native`, `-Cocoa`, `-Java` or `-CrashReporter`, or `-All` for everything supported on the host.

Verify that each selected checkout exists. Explicit paths override the [SDK checkout variables](../../../docs/agent-guides/plugin-implementation.md#local-sdk-checkouts). For custom paths, reporter builds or host limitations, see [component options](reference.md). Ask for missing paths before building. The script can warn and skip a component without failing.

Run [build-deps.ps1](../../../scripts/build-deps.ps1) from the repo root with the selected flags. This example refreshes sentry-native from its configured checkout.

```powershell
pwsh ./scripts/build-deps.ps1 -Native
```

Check the build output for skipped components and verify the requested artifacts under `plugin-dev/Source/ThirdParty/`. After a successful rebuild, clear only the generated `plugin-dev/Binaries/` and `plugin-dev/Intermediate/` directories to prevent stale linking. [Recompile the sample](../ue-build/SKILL.md) before testing against the new binaries.
