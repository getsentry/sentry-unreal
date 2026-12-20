# Diagnosing package mismatches

[The comparison script](../../../scripts/packaging/test-contents.ps1) compares the archive on the left with the baseline on the right. `<=` means a path appears only in the archive. `=>` means a path is missing from it.

- **Wrong package count** — Check the release ZIPs for the current plugin version against [engine-versions.txt](../../../scripts/packaging/engine-versions.txt). A single `-EngineVersion` build is insufficient. The generic archive is excluded from the comparison.
- **Unexpected plugin paths** — Check the copy rules and exclusions in [pack.ps1](../../../scripts/packaging/pack.ps1).
- **Unexpected ThirdParty paths** — Incomplete downloads can omit binaries. Local dependency builds can add or rename files. Check for intentional local builds before restoring prebuilt dependencies and repack after correcting the inputs.

The `accept` mode rewrites the baseline for each archive. If local differences must be kept, edit only the intended snapshot entries by hand and report any outstanding verification failures.
