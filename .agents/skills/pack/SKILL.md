---
name: pack
description: Packages the Sentry Unreal plugin for release and checks the file snapshot. Use after adding, renaming or removing files under plugin-dev, or to investigate package contents.
---

# Package the plugin

Start with a [fully initialized checkout](../../../CONTRIBUTING.md#first-setup). Run from the repo root. Package all engine versions, then compare the archives with the [snapshot](../../../scripts/packaging/package.snapshot) only if packaging succeeded.

```powershell
pwsh ./scripts/packaging/pack.ps1
if ($LASTEXITCODE -eq 0) { pwsh ./scripts/packaging/test-contents.ps1 }
```

- Exit 0 from the comparison means the contents match.
- Exit 3 shows the first mismatch. Review every entry against the intended changes. **Do not accept unexplained differences.**
- For unexpected entries or other failures, [diagnose the mismatch](reference.md) before proceeding.

If the snapshot needs updating and every difference is expected, accept the changes and rerun the comparison.

```powershell
pwsh ./scripts/packaging/test-contents.ps1 accept
git diff -- scripts/packaging/package.snapshot
pwsh ./scripts/packaging/test-contents.ps1
```

Verify that only intended paths changed and that the final comparison passes for every engine package. Report any remaining mismatch.
