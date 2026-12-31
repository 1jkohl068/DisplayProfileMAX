## Close apps that run in the background

In **Create new profile** or **Edit profile**, go to **Open or close apps → Close app**. Pick an app once, even if it has several processes. For example, you can select Discord without guessing which process owns its tray icon. The picker shows a process count. Select **Show processes** to inspect paths, process IDs and the main processes before choosing.

### Choose how each app closes

- **Close window** requests that visible windows close. The app can stay in the tray.
- **Fully close application** is the default for new close rules. It asks the app to exit normally and checks whether it stopped. If a tray app regularly stays open, you can enable **Force terminate if the application fails to close normally** for that rule. This is off by default.
- **Force terminate application** skips the normal exit attempt and stops verified processes, starting with the main processes. Both force options require confirmation when configured. **Forcing an exit can lose unsaved work or interrupt a recording.** Save your work before testing.

### Matching and recovery

DisplayProfile MAX checks full executable paths, the current user and session, and process creation times. A separate helper executable must also have a matching parent chain, installation directory, company and product metadata. Windows components, known shared hosts and processes that cannot be verified are skipped. Helpers installed separately may keep running. If an update moves the executable, select the app again.

A short follow-up check warns if the app is still running or has restarted. Newly started processes are left alone. Apps running with higher permissions may refuse to close. No administrator permission is requested for these actions.

Existing window-close rules keep their behavior. Legacy force rules stay limited to the selected executable. To use grouped closing, edit the rule and choose a new method. Importing a single profile converts force rules to **Close window**. Reset can reopen an eligible app once, regardless of its process count. It cannot recover documents or unsaved work.

### Downloads

For Windows 11 x64, exit the previous tray app before upgrading. Use **DisplayProfileMAXSetup.exe** to install or extract **DisplayProfileMAX-Beta-0.9.4-portable-win64.zip** into a writable folder and run **DisplayProfileMAX.exe**. Keep both executables and Portable.txt together. The build is unsigned.
