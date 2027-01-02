#pragma once
#include <shlwapi.h>
namespace profileRules {
inline constexpr const wchar_t* categories[]={L"Frequently used",L"All conditions",L"Applications",L"Gaming & controllers",L"Bluetooth",L"Displays",L"Audio",L"Time & date",L"Power",L"System"};
struct Description {int group;const wchar_t* help;};
inline constexpr Description descriptions[]={
 {2,L"Match the chosen executable, even if it runs in the background."},
 {2,L"Match when the app has no remaining process at the chosen path."},
 {7,L"Match during a specific minute of the day, using local time."},
 {7,L"Match a time range. The end is excluded. Overnight ranges are supported."},
 {4,L"Match one paired Bluetooth device, such as a headset or Xbox controller."},
 {4,L"Match when the paired device is no longer reported as connected."},
 {3,L"Any XInput gamepad, including Xbox controllers using USB, wireless or Bluetooth."},
 {3,L"Match when all XInput gamepads are disconnected."},
 {7,L"Monday through Friday, using the Windows calendar."},
 {7,L"Saturday or Sunday, using the Windows calendar."},
 {8,L"Match when Windows reports external power."},
 {8,L"Match when the computer is running on battery."},
 {5,L"Match when Windows is using this display in its current layout."},
 {5,L"Match when Windows is no longer using this display."},
 {7,L"Choose a single day of the week."},
 {2,L"Match while the selected app owns the foreground window."},
 {3,L"Match a foreground window covering a complete screen, including borderless games."},
 {9,L"Match after a number of minutes without keyboard or mouse input."},
 {8,L"Match below a chosen battery percentage on systems with a battery."},
 {5,L"Match an exact number of active displays."},
 {6,L"Match the Windows default playback device, such as speakers or headphones."},
 {6,L"Match the default input device. No audio is recorded."},
 {8,L"Match while Windows reports the battery is charging."}
};
static_assert(sizeof(descriptions)/sizeof(*descriptions)==Count);
}
