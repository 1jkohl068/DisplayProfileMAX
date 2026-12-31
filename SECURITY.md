# Security policy

## Report a vulnerability

Use [GitHub private reporting](https://github.com/1jkohl068/DisplayProfileMAX/security/advisories/new) if the repository offers it. Otherwise use the [maintainer's feedback form](https://forms.gle/aQJszEdCQRHU16uD6) to request a private conversation. Start the message with **Security report** and include a safe way to reply. If neither is available, open a [public issue](https://github.com/1jkohl068/DisplayProfileMAX/issues/new) requesting a private contact channel without disclosing the vulnerability.

In the first message, give the release tag, installed or portable edition, Windows build and a brief description of the impact. Send sensitive details and reproduction steps only after establishing a private channel. Do not post working exploits, credentials, private profiles, memory dumps or unredacted logs. The maintainer can request additional information and coordinate a fix and disclosure. There is no guaranteed response time.

The latest published build is the starting point for triage. Reports about older versions are welcome, especially if still reproducible on the latest build. Beta releases are test builds.

## Antivirus alerts and suspicious downloads

Keep protection enabled. Leave flagged files quarantined pending review. Compare the SHA-256 with [the release](https://github.com/1jkohl068/DisplayProfileMAX/releases) and follow [the verification instructions](BUILDING.md). A matching hash identifies a file. It cannot establish that the software is harmless.

Report the download URL, SHA-256, product and definition version, exact detection, time and whether the alert identified the installer or an embedded file. Redact personal details. The installer embeds the tray app as resource 101 and the editor as resource 102. The portable ZIP contains those same two programs. Do not use it to bypass a warning.

## Maintainer checklist

Investigate the release commit, build logs, dependencies, hashes, provenance and individual components. Pause distribution of a suspect build if integrity is in doubt. Contact the detecting vendor for review and report confirmed issues and fixed versions in the release notes. Never silently replace an existing executable. Publish corrections with a new version and update [the permissions guide](PERMISSIONS.md) whenever access changes.
