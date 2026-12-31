# Verify a download

Get the file and `SHA256SUMS` from the [same GitHub release](https://github.com/1jkohl068/DisplayProfileMAX/releases). The manifest covers the installer, the three project ZIPs and both programs inside the portable ZIP. GitHub also creates its own source archives, which are separate.

In PowerShell, run this in the download directory. Replace the filename to verify another file.

```powershell
$file = 'DisplayProfileMAXSetup.exe'
$hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $file).Hash.ToLowerInvariant()
if ((Get-Content -LiteralPath .\SHA256SUMS) -cnotcontains "$hash  $file") {
    throw 'Missing or mismatched checksum. Do not run this file.'
}
"Verified SHA-256 for $file"
```

For releases made by the [shared workflow](.github/workflows/release.yml), use a current GitHub CLI to verify the build identity as well. Replace TAG with the release tag, such as v0.9.7-beta. Run the commands in a clone that has fetched the release tag.

```sh
commit=$(git rev-parse 'TAG^{commit}')
gh attestation verify DisplayProfileMAXSetup.exe --repo 1jkohl068/DisplayProfileMAX \
  --signer-workflow 1jkohl068/DisplayProfileMAX/.github/workflows/release.yml \
  --source-digest "$commit"
```

Repeat for the downloaded ZIP, SHA256SUMS or an extracted program. A verified attestation links the file to the build and source commit. It is separate from Windows Authenticode signing and does not certify safety. **Beta 0.9.6 predates this workflow.** Its [original checksums](checksums/v0.9.6-beta.sha256) were verified separately. No retrospective build attestation is claimed.

# Rebuild from a release commit

Use a Linux x86-64 host with Git, Docker, tar and GNU coreutils. The container needs network access for Debian dependencies. In a clean clone, substitute the exact release tag for TAG.

```sh
git clone https://github.com/1jkohl068/DisplayProfileMAX.git
cd DisplayProfileMAX
git checkout --detach TAG
sh tools/rebuild.sh
(cd dist && sha256sum --strict -c SHA256SUMS)
```

The script builds committed HEAD only. Start with an empty or absent dist directory. It exports tracked sources, runs native tests, builds the three Windows executables twice in separate directories and compares every output. It fixes PE timestamps and ZIP metadata and checks that the installer embeds identical copies of the portable programs. Compare the rebuilt manifest with the one downloaded from the release using `diff -u /path/to/SHA256SUMS dist/SHA256SUMS`.

The Windows compiler, runtime, headers and binutils are pinned by package filename and SHA-256 in [tools/mingw.sha256](tools/mingw.sha256). The Debian trixie base and native utilities can receive updates. A double build detects variation in the current environment but does not guarantee identical results with every future host tool version. Investigate differences before trusting a rebuild. If a pinned package is retired, review the replacement and its Debian package index before updating the lock file. Never skip checksum validation.

# Publishing future versions

Use **Actions → Build and verify DisplayProfile MAX** on main. Leave Publish unchecked to test. For a release, check Publish or push a matching version tag from main. Tag pushes run the workflow regardless of file filters. Use one publishing method per version.

1. Update the numeric version in release.h, editor.cpp, diagnostics.h, updater.h, ui.rc, setup.rc, app.manifest, test output and README. Add RELEASE-X.Y.Z.md. Use Beta labels for 0.x and remove them for stable builds. Review the permissions guide and security policy.
2. Keep release.h and resource versions consistent. The workflow rejects mismatched versions and tags. It derives v0.x.y-beta for betas, v1.0.0-rc.1 for the first 1.0.0 candidate and v1.x.y or later for stable releases. RC builds use the candidate number as the fourth Windows version component.
3. Require both clean builds and the provenance checks to pass. The workflow publishes the same verified files with SHA256SUMS. Preserve the standalone installer name for existing updaters. A failed run must be investigated before release. Do not overwrite a published binary.
4. Check the public assets and verify the update path on Windows. If signing is introduced, update packaging to sign both internal programs before embedding them, then sign setup, and hash and attest the final distributed bytes. Compare reproducibility before timestamped signing.
