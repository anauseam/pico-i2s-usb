# CONTRIBUTING.md

Thank you for considering a contribution to `pico-i2s-usb`. This document
is intentionally short. The substance of the project lives in the README,
ARCHITECTURE.md, and the `docs/internals/` directory.

## How to build

See the **Building from Source** section of the [README](README.md).
Always verify your change with a clean build:

```bash
cmake --build build --clean-first
```

Incremental builds can mask dependency drift.

Before opening a PR, run the build matrix:

```bash
scripts/build-matrix.sh
```

It builds every supported configuration from scratch and confirms that each
bad configuration stops the build with its expected message. A compiler warning in the project's own code fails it too. CI runs the same
script on every push and pull request. The RISC-V case is skipped when no
RISC-V compiler is on your `PATH`, and CI always skips it.

The script also runs clang-tidy. It needs the exact version named in the script and says how to install it if yours differs; `--no-tidy` leaves it out. The rules and the reasons for them are in [`docs/internals/05-style.md`](docs/internals/05-style.md) §5.9.

## Code style

Formatting is governed by [`.clang-format`](.clang-format) at the repo
root. Before committing:

```bash
find src examples -name '*.[ch]' -exec clang-format -i {} +
```

The guidelines in [`docs/internals/05-style.md`](docs/internals/05-style.md)
elaborate on language constructs (C11, no VLAs, no `goto`, etc.); read
that file before making non-trivial style changes.

## The docs hierarchy

This project has three kinds of documentation. Knowing where to put a
change matters more than the change itself.

| File                                                                                   | Audience                | What goes here                                                  |
| -------------------------------------------------------------------------------------- | ----------------------- | --------------------------------------------------------------- |
| [README.md](README.md)                                                                 | End users               | How to wire, build, install, configure.                         |
| [ARCHITECTURE.md](ARCHITECTURE.md)                                                     | Maintainers, reviewers  | Design narrative: pipeline, decisions, open observations.       |
| [`docs/internals/`](docs/internals/)                                                   | Maintainers             | Internal architecture, constraints, and hardware contracts.     |

If you're documenting a fact a user needs, it goes in the README. If
you're documenting a rationale a maintainer needs to understand the
code, it goes in ARCHITECTURE.md. If you're imposing a constraint that
must hold in all future commits, it goes in `docs/internals/`. If you
suspect something is true but have not reproduced it, it goes in
ARCHITECTURE.md §4 (Open observations).

## Pull Request Process

- Open an issue first for non-trivial changes. The maintainer
  appreciates the opportunity to flag scope or alternative approaches
  before you write code.
- Make sure your change aligns with the guidelines in
  [`docs/internals/`](docs/internals/). The guidelines are not arbitrary;
  most are documented hazards. If you believe a constraint is wrong, propose
  changing it in the *same* PR with rationale (and ideally a
  reproduction of the case that motivates the change).
- Update the internal docs when the architecture changes. Adding a new
  module, a new peripheral, a new descriptor topology, or lifting a
  workaround all require touching the corresponding rule file. Sample
  rate / pin / debug toggle changes do not.

## License

By submitting a PR you agree your contribution is licensed under MIT
per [LICENSE](LICENSE).
