# Editor automation troubleshooting

## Editor variants

Look for `UE4Editor-Cmd` in UE 4.27 installations. If the command-line executable is absent, use the matching `UnrealEditor` or `UE4Editor` executable. Check inside the editor's `.app/Contents/MacOS/` on macOS.

## Diagnostics

- **Missing or stale report** — Read the latest log in `sample/Saved/Logs/`. Check for plugin load errors, an editor crash or a timeout before report export.
- **No matching tests** — Check the registered name in `BEGIN_DEFINE_SPEC` and confirm the module was rebuilt with automation enabled. For a new spec, check the [module and compile guards](../../../docs/agent-guides/testing.md#unit-tests).
- **Only fails in CI** — Compare the failing job with the editor run. Desktop workflows run automation in a packaged game, which omits editor-only specs. Inspect the [Windows](../../../.github/workflows/test-windows.yml), [Linux](../../../.github/workflows/test-linux.yml) or [macOS](../../../.github/workflows/test-macos.yml) invocation and its exported report.
