# Mouse, Joy-Con 2 pointer and touch

The graphics diagnostic uses the official libounce
[PadPointer API](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/runtime/pad.h)
for Joy-Con 2 mouse mode, standard
[HID mouse and touch APIs](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/services/hid.h)
for USB mouse and touchscreen, and normal controller buttons.

- Hover selects a visible tile; a single click selects and a second click on
  the same tile within 450 ms requests Open. Right-click opens the selected
  tile's context tools. Wheel scroll changes page.
- Touch uses a single-finger tap to select, double-tap to open, and horizontal
  swipe to change page. Multiple touches cancel the tap. No click outside the
  aspect-fit library is treated as an application launch.
- Supported original quick-action targets and settings/context rows respond to
  pointer clicks. Mouse wheel adjusts audio/layout/color controls; right-click
  backs out of modal screens. Controller navigation is always retained.
- The active Joy-Con mouse route masks its duplicate shoulder/directional
  controller actions. Pointer click tracking resets on library refresh or
  physical controller input. A user must choose the existing ordinary launch
  route; the pointer never performs a background launch.
- The cursor is an original contrast marker. Touch coordinate range is set
  through the documented application output-range API. If it is unavailable,
  touch stays disabled rather than guessed. Joy-Con pointer initialization
  failure is nonfatal. The pinned standard HID activation wrappers can abort
  on unsupported service contexts, so USB/touch activation must pass the
  separate diagnostic test before any hbmenu replacement is claimed safe.

Host tests verified letterbox mapping, same-source double activation, wheel and
context actions, and actual native adapter recording traces for USB mouse,
Joy-Con mouse (including duplicate controller buttons), and touchscreen launch
requests. These stubs are not actual sensor or console measurements. Drag
rearrangement, some advanced pointer actions and physical USB/Joy-Con/touch
behavior remain to be verified.
