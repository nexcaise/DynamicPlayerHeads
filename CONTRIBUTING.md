# Contributing

Thanks for helping out. Report bugs with the game version, platform (Android/Windows), mod version and log.

Before opening a pull request:

1. Build what you touched (see [docs/contributing/building.md](docs/contributing/building.md)); core changes must pass
   `xmake test`.
2. Run `python scripts/format_all.py` ([style guide](docs/contributing/cpp_style.md)).
3. Add user-visible changes to the `## [Unreleased]` section of [CHANGELOG.md](CHANGELOG.md).
4. Write commit messages as [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, `refactor:`, ...).

The repository layout and rules in short are in [AGENTS.md](AGENTS.md).
