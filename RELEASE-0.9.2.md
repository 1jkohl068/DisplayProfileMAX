# DisplayProfile MAX Beta 0.9.2

Windows 11 x64. Exit the tray app and run **DisplayProfileMAXSetup.exe**. Back up your profiles under **Edit → Back up settings** before upgrading. The installer is unsigned.

**Coming from 0.9.0?** Download this installer manually once. The earlier updater only looks for stable releases.

## Profile editing

- Choose **Edit** to jump directly to a feature in a scrollable list. Open another section to collapse the previous one and retain edits. Each row summarizes its settings. A dot marks changed sections.
- **Hide unused features** narrows the list to configured sections. The profile name, shortcut, Cancel, Save and Save and apply controls stay visible. New profiles still use the step-by-step builder.
- Select an Open app command and check **Bring this app to the foreground if already running** to restore a minimized window or request focus. This is optional for each app and starts off. Steam uses its main-window command. If no window is available or Windows blocks focus, the tray reports it and avoids opening a duplicate.

## Wallpaper Engine

- Choose a monitor by its model and Windows display label. The list follows the displays selected in the profile, or currently active displays when no layout is specified. DisplayProfile MAX saves the monitor identity and resolves its index after switching. Check the result on multi-monitor setups where Wallpaper Engine orders screens differently.
- Choose **Apply wallpaper → Choose wallpaper** to browse installed Workshop, bundled and local projects. Search by title and click a thumbnail to add it. Projects without a usable preview are still selectable by title.
- **Apply wallpaper** and **Remove wallpaper** target the selected screen. **Pause**, **Resume**, **Mute**, **Unmute** and **Hide desktop icons** affect all screens. The selector is disabled for global actions.
- Existing saved commands remain readable. The simplified dropdown offers only the seven actions above. Enable the integration under Options and then Choose features.

## Switching fixes

- If Default has no explicit layout, returning to it restores the screens and primary display from before the first profile layout change in the current tray session. This also works across multiple profile switches. A saved Default layout takes precedence. Starting the app with a blank Default still leaves displays alone.
- Exit Big Picture now checks for a visible Steam-owned Big Picture window before sending the close command. This also protects automatic exits and recovery.

## Updates

**File → Check for updates** can now find newer 0.x betas and the stable 1.0 release. Starting with 1.0, the updater checks stable releases only. Downloads still require confirmation and a matching SHA-256 digest.

## Testing

Portable regression tests and the Windows x64 build passed. Physical monitor switching, Wallpaper Engine display order, focus behavior and Steam transitions still need testing on Windows. [Report bugs/request features](https://forms.gle/aQJszEdCQRHU16uD6).
