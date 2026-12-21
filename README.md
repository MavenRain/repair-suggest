# repair-suggest

Propose bounded edits for failing Errand and Payoff laws and recheck them with the native compiler.

Start from a named native law failure. The tool only edits selected implementation bodies on private copies. It never runs your program.

## Build and test

Use a C99 compiler, GNU Make, Git and built
[repair-lang](https://github.com/MavenRain/repair-lang) and
[Errand](https://github.com/MavenRain/errand-lang) compilers.
See [tested versions and prerequisites](core/README.md#build-and-replay).
The defaults use `../repair-lang/build/langc` and `$HOME/.local/bin/langc`.

```text
make check
make check-sanitize
make check-payoff PAYOFF="$PAYOFF"  # optional
build/repair-suggest --help
```

Set `REPAIR=/absolute/path/to/repair/langc` and
`ERRAND=/absolute/path/to/errand/langc` on make commands for other layouts.
Optional `make install` creates a new symlink in `$HOME/.local/bin`.
Choose another directory with `BINDIR`. Keep the checkout and build in place.

## Repair an Errand or Payoff definition

Write the law first. Use the language's own `build/langc check --json`
and confirm the expected named `PATH_END` before searching. Keep the law
fixed. These deliberately failing [Errand](test/workflows/errand/commit.lang)
and [Payoff](test/workflows/payoff/window.lang) inputs model that state.
Errand is enough for the main suite. For Payoff examples, use the absolute
path of a compatible Payoff executable in `$PAYOFF`. Supply trusted compilers.

```text
"$HOME/.local/bin/langc" check --json test/workflows/errand/commit.lang > build/red.json
build/repair-suggest --from-check build/red.json --errand "$HOME/.local/bin/langc" --file test/workflows/errand/commit.lang --def canCommit --output build/commit.lang
"$HOME/.local/bin/langc" check --json build/commit.lang
"$PAYOFF" check --json test/workflows/payoff/window.lang
build/repair-suggest --payoff "$PAYOFF" --file test/workflows/payoff/window.lang --def clipWindow --law requestedWindow --pair --output build/window.lang
"$PAYOFF" check --json build/window.lang
```

The first check is expected to exit 1. Put `--from-check` first to use the
single `PATH_END` from its JSON output instead of `--law commitLaw`.
This selects a declaration and line. A saved report cannot certify the
current source. A fresh check must reproduce the failure. Use explicit
`--law` arguments for multiple expected claims.

The Errand proposal changes `boolOr` to `boolAnd`. The Payoff proposal moves the frame
endpoints from 11 and 39 to 10 and 40 while preserving the quantified
`Path` over `Prod (Frame v) (Frame v)`. Both adapters use only
`check --json`. They never run an entry or render a video.
Use `--at BYTE --with ATOM` to name a single exact token and up to six
distinct alternative identifiers or unsigned decimal literals. Repeat
`--with` for each alternative. Keep this selection separate from `--pair`.

An Errand caller can own the law while an imported module owns the bug.

```text
build/repair-suggest --errand "$HOME/.local/bin/langc" --project test/workflows/errand/project --entry client/request.lang --file rules/limits.lang --def fitsCapacity --law requiredCapacity --output build/limits.lang
```

The output contains only the repaired dependency. Here `intLe` satisfies
the caller and `intEq` fails its below-limit case. Check the unchanged
entry again with the new dependency in a separate project copy. For
staged code use `--staged REPO` instead of `--project DIR`. Both file
names are relative to the root. The entry defaults to the target. Only
reachable literal imports within the root are supported. Relative `..`
segments in imports must stay inside the root. Cycles, symlink members
and untracked staged dependencies are refused. The tool freezes up to 64
files totaling 1 MiB and rechecks their digests at the end.

The adapters require the expected compiler schema, exit status, typed
declarations and diagnostics. The current Errand checker counts ordinary
program paths as typed definitions. Its `counts.laws` can remain zero.
The adapter checks the named declaration and its diagnostic location
directly. For Payoff and repair-lang, a successful check must also
discharge at least as many laws as were selected.

## Interpreting a run

For proposals, exit 0 means a unique match, 1 means ambiguous or no match and 2 means incomplete or refused.
Each control and trial runs twice. An unrelated failure or disagreement
leaves the trial unresolved. The result covers only the specified checks
and edit set. Read the [report and scope notes](core/README.md#reading-the-result)
before using it to make a decision.

Save JSON stdout separately from stderr. Use fresh, private paths for
`--evidence` and `--output`. Replay evidence with `build/langc check --json FILE`.
Replay checks the decision given the recorded observations. Rerun the
original checks to verify those observations. No input file is rewritten
or staged.

## Related tools

[repair-mutate](https://github.com/MavenRain/repair-mutate), [repair-review](https://github.com/MavenRain/repair-review), [repair-library](https://github.com/MavenRain/repair-library).

Available under [MIT](LICENSE-MIT) or [Apache-2.0](LICENSE-APACHE).
[Sponsor MavenRain](https://github.com/sponsors/MavenRain).
