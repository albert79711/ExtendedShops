# Contributing to ExtendedShops

Thanks for helping. This page is the short version; how the mod works is in [docs/guide.md](../docs/guide.md) and what
we learned about the game in [docs/modding-notes.md](../docs/modding-notes.md).

The rules are written down once, for people and tools alike:

- [CLAUDE.md](../CLAUDE.md): build, tests, format, where code goes, names and the rules of the code.
- [docs/maintaining.md](../docs/maintaining.md): versions, changelog, releases, installer, converter version,
  README, guide, wiki, the mod's page, pictures and the licence notices, and the long form of the code rules.

## In short

- Build: `./build.sh` (MinGW-w64, posix threads) writes `build/ExtendedShops.asi`; it must stay free of warnings.
- Tests: `tests/run.sh` (Wine on Linux; the CI runs them on Windows). What touches the game can only be tested in the
  game: say in the pull request what you tried there.
- Format: `tools/format.sh` (clang-format 18); the CI checks it.
- Pull requests go to the `dev` branch; `main` gets only tested states of `dev`. Leave `kVersion` as it is.
- Translations: one file per language in `languages/`, see [docs/translating.md](../docs/translating.md).
- One topic per pull request, with what changed and how it was checked. Anything a player notices gets a line in
  `docs/CHANGELOG.md`. Releases are made by the maintainer only.

## Licence of contributions

ExtendedShops is under the [PolyForm Strict License 1.0.0](../LICENSE) ([terms of use](../docs/TERMS.md)). By opening
a pull request you agree that the maintainer may use, change and publish your contribution as part of ExtendedShops
under its licence, now and in later versions. Please add no code or data under GPL or another licence that would
make the whole mod take that licence, and nothing copied from a mod whose licence forbids reuse.

Every source file starts with the licence notice. `tools/licence_headers.py` writes it into new files and into
tables a generator wrote again; the CI checks it (`--check`).
