# DisplayProfile MAX Beta 0.10.0

**This beta supersedes RC1–RC3 and the RC4 update bridge.** Community testing turned up display recovery and usability issues that deserve more testing before 1.0. Beta 0.10.0 continues from RC3 despite the lower version number.

## Updating

Back up your settings first. Install DisplayProfileMAXSetup.exe directly, or check for updates twice from RC1–RC3, once for the RC4 bridge and again for the beta. Portable users can exit the tray and replace both executables in their existing folder. Keep Portable.txt and Data. Earlier builds may be unable to read newer profiles or backups.

## Displays

- **Restore previous displays** remembers the layout from before switching away from Default, even across a restart. A separate local file keeps startup capture from overwriting the restoration point. It cannot recover layouts already lost before this update.
- **Use selected displays** saves an explicit monitor selection and primary. **Leave unchanged** keeps the current layout. Default uses restoration when it has no saved selection. Other new profiles start with Leave unchanged.
- **App override** in Settings → General is off by default. Manual changes are allowed until you opt in. When enabled, the app responds to Windows display changes by reapplying the last verified profile layout. Emergency recovery takes priority.
- **Restore default displays on shutdown (Experimental)** is opt-in. It only requests a display layout during normal shutdown or restart. Windows can interrupt this. Enable start at sign-in for automatic fallback. No other actions run as part of shutdown restoration.
- A failed display lookup now retries twice. Missing restore points and unavailable displays produce warnings. Local diagnostics record switch sources, display counts, retry attempts and failure reasons.

## Editor and diagnostics

- Dark mode is the initial theme. Existing saved choices carry over. The inactive display list no longer turns white.
- Monitor names appear beneath the preview icons. The feature sidebar keeps its scroll position and search when switching settings.
- **Settings → Help & diagnostics → Show log in Explorer** selects diagnostics.log so you can attach it to a report. Review it before sharing. Nothing is sent automatically.

See PREVIEW.md for the Windows test checklist. Please report problems at https://forms.gle/aQJszEdCQRHU16uD6.
