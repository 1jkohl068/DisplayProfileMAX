## DisplayProfile MAX Beta 0.9.6

### Bring the editor back after updates

After a successful installation or update, setup opens the editor directly and grants it permission to request foreground focus. The editor restores its window, raises it once, then returns to normal window behavior. It starts the matching tray core in the background. Startup at sign-in still runs quietly. Portable updates still use the ZIP.

### Discord and Discord Phoenix

An update or a switch between Discord clients can change the folder containing Discord.exe. DisplayProfile MAX now checks the running client when opening or closing Discord. If the saved path is inactive, it can follow a single matching version under the same user's standard Discord installation, including app-* and phoenix-* folders. A different app named Discord.exe in another directory is excluded. An exact running path wins. If multiple alternatives are running, select the intended one again. Legacy force rules remain restricted to their exact path.

For a profile that should quit Discord, open **Edit profile → Open or close apps**, select Discord and choose **Fully close application**. If Discord stays in the tray, check **Force terminate if the application fails to close normally**. This requires confirmation because it can interrupt a call or lose work. **Close window** still permits tray behavior. Existing profiles keep their chosen permissions. The editor now explains both cases next to Discord rules.

### Bring Steam and other running apps forward

**Open app** now groups Steam web helpers under the Steam client when available. Select Steam and check **Bring this app to the foreground if already running**. The separate **Open Steam** action also activates the running client.

DisplayProfile MAX checks for the main Steam window, including windows owned by Steam helpers in the same installation. It asks Steam to open its main window if necessary, waits for delayed windows and requests the Library if the main window remains absent. It checks foreground ownership for up to about four seconds. Friends and Big Picture windows are excluded from main-window selection.

Other running apps can now restore eligible hidden or minimized main windows. If an app removes its window entirely or Windows denies focus, the tray reports a warning. DisplayProfile MAX skips a second executable launch. Local diagnostics include activation results and Discord path changes.

### Downloads

For Windows 11 x64. Exit the previous tray process before manually upgrading. Use **DisplayProfileMAXSetup.exe** or extract **DisplayProfileMAX-Beta-0.9.6-portable-win64.zip** into a writable directory. Keep both executables and Portable.txt together. This beta is unsigned.
