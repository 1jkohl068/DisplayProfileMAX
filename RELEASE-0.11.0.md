# DisplayProfile MAX Beta 0.11.0

## Conditions

Automatically switch profiles when your setup changes. For example, apply Console when an Xbox controller is connected **and** it’s after 7 PM. Add an **OR** group to use a different trigger, such as starting a game.

1. Open **Conditions** between Profiles and Shortcuts. Name the configuration and choose an existing profile.
2. Search the sidebar or expand a category. Drag a condition into the editor or click to add it. Drag the handles to reorder conditions. AND and OR connectors keep their positions.
3. Check the live indicators and use **Test rule** to evaluate the expression without applying it. **Save configuration** enables a new rule. Pause or resume it using the switch beside its name.

### What you can automate

- **Apps and games** — watch for a particular executable running, closing or entering the foreground, or a full-screen window.
- **Devices** — track a particular paired Bluetooth device, any Xbox-compatible XInput controller or the last controller disconnecting. XInput can include wired and virtual controllers.
- **Displays and audio** — match an active or inactive screen, the active display count, or the default speakers or microphone.
- **Time, power and inactivity** — pick a local time, overnight range, day of the week, weekday or weekend. Match AC power, battery operation, charging, low battery or idle time.

### More control

- Save up to 64 named configurations with up to 32 conditions each. Multiple configurations can apply the same profile.
- Drag the sidebar divider to resize the condition library and saved list. Each scrolls independently. The divider and expanded categories are remembered.
- Advanced options include automatic return using Undo, minimum match duration, cooldown, priority, startup evaluation and switching only from Default. Higher priority wins simultaneous matches, with profile order breaking ties.
- By default, a rule fires once when it changes from false to true. An already-connected controller won’t trigger a switch just because the app starts. A later manual switch cancels pending automatic return.

### Before updating

Back up settings under **Settings → Backups & imports**. Import profile is also available there. Full backups include rules, individual profile exports do not. Older builds may not read settings with newer rules. Preview rules without names inherit the profile name.

Condition checks run locally while the tray app is open. Very short events may be missed. Avoid rules that trigger each other. Undo cannot reverse every action, including scripts. The portable ZIP runs without installation. Extract it to a writable folder and exit any installed tray copy first.
