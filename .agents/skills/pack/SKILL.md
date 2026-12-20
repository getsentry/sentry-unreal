---
name: pack
description: Packages the Sentry Unreal plugin for release and checks the file snapshot. Use after adding, renaming or removing files under plugin-dev, or to investigate package contents.
---

# Package the plugin

## 1. Build release packages

Run from the repository root without `-EngineVersion` to build all packages. Stop if packaging fails.

```powershell
pwsh ./scripts/packaging/pack.ps1
```

## 2. Compare package contents

```powershell
pwsh ./scripts/packaging/test-contents.ps1
```

If the comparison passes, no update is needed. Exit code 3 indicates a [snapshot](../../../scripts/packaging/package.snapshot) mismatch and prints the differences for the first mismatching archive. Investigate any other failure before proceeding.

## 3. Review differences

`<=` marks a path added to the archive and `=>` marks a missing path. Match each entry to an intended file change. **Do not accept unexplained differences.**

- Check [pack.ps1](../../../scripts/packaging/pack.ps1) for copy rules and exclusions. Missing downloads or local dependency builds can change paths under `Source/ThirdParty/`.
- Preserve intentional local builds. If they prevent a clean comparison, edit only the intended snapshot entries by hand and skip `accept`. After correcting any packaging inputs, repack and compare again.

## 4. Update and verify the snapshot

Run the following command only if every reported difference is expected and the task calls for a snapshot update. [The script](../../../scripts/packaging/test-contents.ps1) overwrites the snapshot for each archive, so `accept` can succeed even when the packages disagree.

```powershell
pwsh ./scripts/packaging/test-contents.ps1 accept
```

After either a manual edit or `accept`, verify that only intended paths changed and rerun the comparison without `accept`.

```powershell
git diff -- scripts/packaging/package.snapshot
pwsh ./scripts/packaging/test-contents.ps1
```

Report any unexpected changes or remaining mismatches. Only a passing final comparison verifies all engine packages.
