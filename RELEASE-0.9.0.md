# DisplayProfile MAX Beta 0.9.0

This is the last planned feature update before 1.0. The remaining beta releases will focus on fixing bugs. [Report bugs or request features](https://forms.gle/aQJszEdCQRHU16uD6).

**Windows 11 x64** · Exit the old tray app and copy `%LOCALAPPDATA%\DisplayProfileMAXData` before upgrading. Run **DisplayProfileMAXSetup.exe** from this release. The installer is unsigned. The built-in updater only finds stable releases.

## Everyday switching

- **Repeat a shortcut to return to Default.** Press the active profile's keyboard shortcut again to apply the first profile. This is on by default under Options. Configure Default with your desk setup if you want it to restore particular screens or speakers. An empty Default leaves settings alone.
- **Switch from the tray.** Right-click the tray icon and choose **Switch profile** to change setups while the editor stays closed. This menu starts enabled and can be hidden in Options.
- **Undo last switch.** Assign a key in Shortcut Manager. It starts unassigned. Undo uses a snapshot from immediately before the last switch, so you can correct a mistake even when Default is empty. A chain counts as one switch. The snapshot lasts for one undo in the current tray session.
- **Temporary profiles.** Enable the optional step to set a duration of 1 to 1,440 minutes. For example, use a projector for an hour and then restore the previous setup. Switching again cancels the timer. The tray app must stay running.
- **Display confirmation.** Check **Don't show this again** and choose **Keep layout** to skip future prompts. Turn **Ask me to confirm display layout changes** back on in Options. Verification still runs. Leave confirmation on when testing unfamiliar displays so you have the 15-second fallback.
- **Status and feedback.** The double-click hint returns five seconds after a successful switch. Warnings stay visible. The bottom-right **Report bugs/request features** link opens the feedback form.

## Building and saving profiles

- **Choose features.** Two horizontal lines mark draggable rows. Drag to reorder or use Alt + Up or Down. The separate move buttons are gone. Conditions and delays come after the actions they configure.
- **Options.** Profile switching, Steam and Wallpaper Engine settings are grouped together by topic. Controller and integration controls become available when enabled.
- **Duplicate profile.** Use **Edit → Duplicate profile** to create an editable copy. Keep the actions and change just the details you need, such as the audio device. Copies start without a keyboard shortcut, scheduled time, controller binding, app trigger or display trigger.
- **Backup and restore.** Use **Edit → Back up settings** to save profiles, shortcuts, builder order, enabled features, preferences and launch-at-sign-in choice to a `.dpbackup` file. **Restore backup** validates it and asks before replacing those settings. Only restore your own trusted files. Backups can enable scripts and automatic actions. They do not contain external programs, wallpapers, Windows snapshots or scripts themselves.

## New builder steps visible by default

- **Streaming mode.** Enable it per profile to open a website such as https://www.youtube.com/ in your default browser or a selected browser executable. Until enabled, its controls are disabled. **Fullscreen browser** requests F11 only if the foreground window matches the browser and is not already fullscreen. This is useful for a TV profile. It does not control playback inside a site.
- **Screen timeout.** Set the idle display timeout for the active power plan on AC and battery, from 1 to 1,440 minutes. Use 0 for Never during a presentation. Leave the step empty to keep the existing timeout.
- **Action delays.** The final configuration page before Review lets you wait 0 to 3,600 seconds before each action. Allow a TV time to wake before switching audio, or wait for an app before moving its window. Actions run in sequence. Delays add together and the tray handles one switch at a time.

## Optional automation and appearance

These features start off.

- **Steam Controller detection.** Under Options, assign separate profiles for connection and disconnection. Both start at **None**. For example, wake a second-generation controller to activate a couch setup and turn it off to return to your desk. Detection uses controller reports through the Puck so the receiver can stay plugged in. With multiple controllers it responds to the first connection and last disconnection.
- **Display detection profile switching.** Select a connected display and choose a connect or disconnect event. Attach a dock to run a work profile, or unplug a TV to return to the desk. Windows must report the connection change. Some displays disappear when asleep.
- **Conditional actions.** Set a requirement on an individual action. Check whether a program is running, a monitor is connected or the PC is on AC or battery. For example, switch to TV audio only when the TV is connected. Other actions still run.
- **Profile chaining.** Run saved profiles in the order you add them after the current profile's actions. Reuse a shared display setup across gaming and movie profiles. Missing targets, loops and chains longer than 64 profile executions are blocked.
- **Light and dark mode.** Switch Windows and supported apps together. Use a light theme for work and a dark theme for evening gaming. Some apps need to reopen.
- **Night light.** Turn the Windows blue light filter on for reading or off for color work. This opens Settings and requires a compatible English Windows 11 Night light toggle.
- **Wallpaper Engine.** Enable the integration in Options, then check it in Choose features. Use automatic discovery or browse to wallpaper32.exe or wallpaper64.exe. Load wallpapers and presets, playlists or display profiles. Pause, resume, stop, mute, unmute, advance or remove wallpapers, or show and hide desktop icons. Supported commands can target one monitor. For example, pause animated backgrounds while gaming. Requires Wallpaper Engine installed separately.

## Recovery and testing

Undo and temporary profiles attempt to restore supported changes. **Reset all functions** still uses the tray startup snapshot. Browser tabs, scripts, Wallpaper Engine and OpenRGB changes need manual cleanup. Apps can be reopened, but unsaved work cannot be recovered. Device restoration depends on availability.

Portable tests and the Windows x64 cross-build passed. Physical controller detection, Windows display rollback, browser focus, Settings automation and Wallpaper Engine still need hands-on verification. Test your profiles with confirmation enabled before relying on them.
