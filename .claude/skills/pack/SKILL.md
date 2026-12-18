---
name: pack
description: Package plugin and update file snapshot
---

Package the Sentry plugin and update the file snapshot. Use this after adding or removing files under `plugin-dev/`.

1. Run the packaging script:

```bash
pwsh ./scripts/packaging/pack.ps1
```

2. Check the package contents against the current snapshot without accepting:

```bash
pwsh ./scripts/packaging/test-contents.ps1
```

It exits with code 3 and prints a diff table when the contents differ; this is expected after adding or removing files.

3. Review the reported differences. They must match only the files added or removed in the current change. Other differences come from the local `plugin-dev/Source/ThirdParty/` contents, not from the change: for example, a partial dependency download (such as a missing crash reporter) removes many lines, and locally built dependencies (`/build-deps`) add or rename files. In that case, do not accept. Report the unexpected entries to the user, and either fix the local ThirdParty contents (re-run the init script) or edit `scripts/packaging/package.snapshot` by hand to add or remove only the expected files.

4. If the differences are only the expected files, accept the new snapshot:

```bash
pwsh ./scripts/packaging/test-contents.ps1 accept
```

Then check `git diff scripts/packaging/package.snapshot` to confirm that only the expected lines changed.
