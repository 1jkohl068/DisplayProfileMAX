# Conditional profile preview 2

This is an unsigned Windows 11 x64 portable test build based on Beta 0.10.0.
Exit your regular tray copy, extract to a fresh writable folder and run DisplayProfileMAX.exe.
Keep the preview Data folder separate. Existing backups can be imported. Older versions cannot
read settings or full backups containing conditional rules. Windows changes are real, so start
with a harmless profile. The updater still tracks the public channel.

## Build a rule

Select a profile, open Conditional profile and click Add condition. Choose a sensor and its
value. Add another condition for AND or start an alternative with Add OR group. Each OR
starts a new group of AND conditions. The menu supports three rows per page and 32 per
profile. Test rule reads current conditions without applying the profile, even when disabled.
Save rule to begin monitoring. Delete rule keeps the profile. Import profile remains under
Settings > Backups & imports.

For example, choose Xbox / XInput connected AND Time is between 7 PM and 11 PM,
OR App is running with Steam.exe. Steam by itself will match. To require the time window
for either trigger, repeat the time condition in both groups.

## Behavior

- One rule per profile. A switch happens when the entire rule changes from false to true.
  It must become false before firing again. Automatic return is optional.
  Saving or reloading learns the current state without switching. Startup matching is opt-in.
- Monitoring runs approximately every 1.5 seconds. Brief processes can escape detection.
  At time covers one local minute. Ranges include the start, exclude the end and can cross
  midnight. App matching uses the executable path, including background processes.
  Display active means enabled in the Windows layout.
- Higher priority wins simultaneous matches. Ties favor the first profile in the list.
  Events during a rule’s cooldown are skipped. Avoid overlapping legacy triggers and rules that undo
  each other's actions. Existing single triggers run separately.
- Specific Bluetooth uses Windows paired device identifiers and connection reports.
  Xbox / XInput uses any compatible controller, including virtual controllers. It cannot
  identify a specific controller. Bluetooth reports can lag. A removed pairing can count as
  disconnected. Re-select a device after pairing again if its identifier changes.
- Rules live in local settings and full backups, not individual profile exports. Backups
  can contain local executable paths, device names and identifiers. Share carefully.

## Try the new picker

Add condition opens six common choices. Search across categories or click All conditions.
Hover over a result for help. Double-click to choose it. Click a condition name later to
replace it. A row shows Met, Unmet, Unknown or Set up. These indicate the raw condition,
even for a disabled rule. Test rule checks the whole expression without executing actions.
Saved rules continue to run in the tray during editing.

The 23 choices include foreground app, full-screen window, idle minutes, low battery,
charging, number of active displays and default audio output or microphone. Foreground
and full-screen checks reflect the current window, so clicking the editor can change the
result. The audio checks read device IDs only. They never capture audio.

## Advanced options

- Return to previous setup uses the existing Undo snapshot when the expression becomes false.
  A later successful switch or reloading rules cancels the pending return. Undo cannot
  reverse every action, such as scripts or lost application state.
- Evaluate on startup allows an already-matched rule to fire on tray launch. Off by default.
- Only switch from Default ignores matches while another non-default profile is applied.
- Match for requires continuous matching for 0–3600 seconds. Choose a time range instead
  of At time for durations approaching one minute or longer.
- Cooldown suppresses repeat activations of this rule for 0–86400 seconds (default 4).
- Priority is 1–10 (default 5). It resolves simultaneous new matches only.

## Windows checks still needed

1. Pair an Xbox controller in Windows. With it off, select Bluetooth connected and its
   device name. Test rule before and after turning it on. Allow Windows to finish connecting.
2. Save with the controller connected. Restart the preview and check for no switch.
   Turn it off, wait five seconds, then reconnect. Expect one application.
3. Repeat with Xbox / XInput connected and no other physical or virtual pads attached.
4. Try the example above with Steam closed. Test inside and outside the time window.
   Start Steam outside the window and verify the alternative group matches.
5. Disable the rule and repeat. Verify no automatic switch. Rename the profile, reopen the
   dialog and verify the disabled rule is preserved. Test backup and restore in the preview.
6. Try searching for headphones and idle. Verify the appropriate fields appear.
7. Try a 5-second duration and 15-second cooldown on an app rule using a harmless profile.
   Close the target app after 3 seconds, then reopen for 8 seconds. Only the latter should fire.
8. Enable automatic return. Check the previous setup returns after the app closes. Repeat
   with a manual profile switch before closing the app. The manual selection should stay.
9. Exit the preview from its tray menu before returning to your regular copy.

Source is included under source/. Build both desktop programs using the resource ui,
build core and build editor commands in build.sh with the project's MinGW toolchain.
