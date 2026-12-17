# Virus scanner hits on the Setup

The Setup is not code-signed, carries programs inside (the mod, the converter, the uninstaller), downloads from
GitHub and copies the player's saves into a backup. Machine-learning and "dropper" rules of a few engines react to
that mix. The VirusTotal workflow (`tools/virustotal_scan.sh`) lists each engine that reports a file and its
detection name under the table in the release notes; the name says which vendor to write to.

## What the Setup avoids on purpose

- No hidden `cmd /c ping ... & del` to delete the uninstaller's copy in `%TEMP%` after it exits (the next start of
  the Setup or uninstaller removes it).
- No hidden `powershell -Command`: VISE's zip is unpacked with Windows' own `tar.exe` only.
- No hidden command shell: VISE's own installer (`Install-VISE.cmd`) runs in a minimized window the player can see.
- No second program inside: the uninstaller is a copy of the Setup itself (it removes when its file name says
  Uninstall). The mod's files inside are stored with their SHA-256 and checked before they are written.
- A normal Windows app header: version info with InternalName and Comments, manifest (`asInvoker`), PE checksum,
  terminal-server aware, a debug directory.
- No packer, no compression of the payload, no obfuscation: every file inside stays readable for a scanner.

## Reporting a false positive

Submit the exact file of the release (download it from the release page, not a local build) and give the VirusTotal
link from the release notes. The vendor's answer usually comes in one to three days; a cleared file stays cleared,
but each new release is a new file and may be flagged again.

- Microsoft (`...!ml` names are its machine-learning verdicts): https://www.microsoft.com/en-us/wdsi/filesubmission,
  "Software developer", "Incorrectly detected as malware/malicious", with the detection name.
- Every other engine: its contact in VirusTotal's list https://docs.virustotal.com/docs/false-positive-contacts.

### Text for the form

Short version (fields with a length limit):

> ExtendedShops Setup is the installer of a source-available game mod (PolyForm Strict 1.0.0, source:
> https://github.com/iMex6K/ExtendedShops, file built by GitHub Actions from tag vX.Y.Z). It copies the mod's files
> into a game folder the user picks, backs up the game's saves first and can download the VISE loader from its
> official GitHub release (checked against SHA-256). It is not packed or obfuscated. Please review the detection.

Long version (mail or free text field):

> Hello,
>
> the file ExtendedShops-Setup-X.Y.Z.exe (SHA-256: <hash>) is detected as <detection name> by your engine
> (VirusTotal: <link>). We believe this is a false positive.
>
> The file is the installer of ExtendedShops, a source-available mod for GTA VI (PolyForm Strict 1.0.0). The complete source is public
> at https://github.com/iMex6K/ExtendedShops (installer: tools/installer/installer.cpp), and the file is built by
> GitHub Actions from the release tag (workflow .github/workflows/release.yml); the release page lists its SHA-256.
>
> What it does, all shown in its window and only after the user clicks Install:
> - finds the game runner folders on the PC (a list of known folder names, and the running game process),
> - copies the user's save files into %LOCALAPPDATA%\ExtendedShops\Save backups before it changes anything,
> - writes the mod's files (an .asi plugin, a converter .exe, pictures) and a copy of itself as uninstaller into the
>   chosen folder and registers that under HKCU "Apps & features",
> - optionally downloads the VISE loader from its official GitHub release, verifies every file against the
>   release's SHA256SUMS.txt and runs VISE's own installer script,
> - checks GitHub for a newer Setup and starts it only after the user agrees (SHA-256 checked).
>
> The file is not packed, encrypted or obfuscated; the embedded files are stored as plain resources. It needs no
> admin rights and sends no data anywhere except the GitHub API requests above.
>
> Thank you for taking a look.
