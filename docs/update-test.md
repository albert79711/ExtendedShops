# Testing the update without a public release

A developer tool, not part of a release: it works only with `developer=1`.

The update check normally asks GitHub for the latest release (`api.github.com/.../releases/latest`) and downloads its
Setup from the release page. To test that flow without publishing anything, a folder on the disk can stand in for
GitHub: it holds `release.json`, an answer in the form of GitHub's, and the Setup it names. Everything after that is
the normal flow: the popup at game start, "Start update", the size and SHA-256 check, the backup in
`update\backup-<version>\`, the Setup, the hot reload or the install when the game closes, and the message at the next
start. Only where the two files come from differs. A test package may be a test build (`1.1.0-dev.163.1`), which the
mod never offers from GitHub itself.

## Making a test package

1. Build the mod with a `kVersion` just above the one being tested (`1.1.0-dev.163` -> `1.1.0-dev.163.1`), assemble the
   release folder and build the Setup from it: `tools/installer/build.sh <folder>`.
2. `python3 tools/make_update_test.py build/ExtendedShops-Setup-1.1.0-dev.163.1.exe <test folder>` copies the Setup and
   writes `release.json` (tag, notes, size, SHA-256). `--restart yes` writes `Restart needed: yes` in the notes (the
   update then waits for the game to close); `--bad-hash` writes a wrong SHA-256 (the download must be deleted,
   `UPD-E01`).
3. Put the test folder on the player's disk, for example into `plugins\ExtendedShops\update_test\`.

## Switching it on

In `plugins\ExtendedShops\ExtendedShops.ini`:

```ini
[ExtendedShops]
developer=1

[Developer]
update_test_folder=update_test
```

The path is absolute or relative to `plugins\ExtendedShops\`. At game start a small message says "Update test:
releases are read from ...", and `logs\update.log` says `TEST SOURCE`. Without `developer=1` the key is ignored and the
mod asks GitHub as always. Empty the key after the test.

The check asks once per game session (a hot reload does not ask again); "Check for updates now" on the mod window's
About page asks at once.

The popup comes once per game start. To see it again without a restart (after a hot reload or "Later"), use "Show the
update popup now" in the Developer part of the About page (developer=1 only): it opens the popup at once, and checks
first when no newer version is known yet.
