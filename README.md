# ReaKlik

Use your keyboard or MIDI controller to do mouse clicks, drags and scrolling in [REAPER](https://www.reaper.fm/).

Useful for:

- **Long editing sessions**: share the work between both hands, so the mouse hand only has to point. That can ease the strain of constant clicking and scrolling, speed up editing, and make it more accurate, since pressing a key doesn't nudge the mouse. This is a lesson from gaming, where some players click with keyboard keys to spare the mouse hand.
- **Editing on a laptop**: move the pointer on the trackpad with one hand, and click, drag and scroll with keys under the other. This can be helpful on lower-end laptop trackpads. You also get a middle button and a wheel, which most trackpads don't have.
- **Accessibility**: if pressing a mouse button or turning a wheel is difficult or painful, click, drag and scroll with a key, a pad or a MIDI foot pedal instead. `Toggle scroll with mouse movement` scrolls without holding anything down.

## Actions

Assign shortcuts to these in the Action List (`?`):

| Action | What it does |
| --- | --- |
| `ReaKlik: Left click`, `Middle click`, `Right click` | Presses the mouse button for as long as the key, pad or MIDI button is down, so you can also drag and double-click |
| `ReaKlik: Scroll with mouse movement (while shortcut held)` | Moving the mouse turns the mouse wheel, and the pointer stays in place |
| `ReaKlik: Toggle scroll with mouse movement` | The same, until you run it again |
| `ReaKlik: Toggle enabled` | Turns all clicks and scrolling of ReaKlik on or off; off until you turn it on |
| `ReaKlik: Toggle vertical scrolling`, `Toggle horizontal scrolling` | Which directions scroll; both can be on |
| `ReaKlik: Toggle invert vertical scrolling`, `Toggle invert horizontal scrolling` | Turns the direction around |
| `ReaKlik: Options...` | Opens a window with all of the above and the scroll speed |

The clicks and the wheel act like your real mouse: they go to whatever is under the pointer, also to plug-in windows and other programs. REAPER remembers the options.

## Good to know

- For a shortcut that also works in plug-in windows and the MIDI editor, set its scope to `Global` in the Action List.
- To use a MIDI controller, enable its input for control messages in REAPER's MIDI settings. Buttons that send notes or controllers (CC) can be held. A click from a toolbar, a script or OSC is released at once, and `Scroll with mouse movement (while shortcut held)` does nothing there.
- Modifier keys in a shortcut also apply to the click or the wheel: a click on `Ctrl+K` is a `Ctrl`+click.
- **macOS**: REAPER needs permission to control the mouse, in System Settings > Privacy & Security > Accessibility. ReaKlik asks for it the first time.
- **Linux**: the wheel moves in whole steps.
- **Linux with Wayland**: GNOME asks for permission at the first click: turn on `Allow Remote Interaction` and press `Share`. Clicks then reach every program, but scrolling and dragging with a key work only over programs that use X11, as REAPER does. The pointer moves along while you scroll. Desktops other than GNOME are not tested.

## Installation

Put the file for your system in the `UserPlugins` folder of REAPER's resource path (`Options > Show REAPER resource path`), and restart REAPER. Then run `ReaKlik: Toggle enabled` once to turn it on. Developed with REAPER 7.86.

## Build and test

Needs CMake 4.2 or later. The build system is in [reaper-common](https://github.com/ak5k/reaper-common), a submodule. The presets are `windows` (Visual Studio), `macos` (Xcode) and `linux`:

```sh
git clone --recurse-submodules https://github.com/ak5k/reaklik
cd reaklik
cmake --preset linux
cmake --build --preset linux
ctest --preset linux -j
```

The build installs the plug-in to your REAPER; add `-DCMAKE_INSTALL_PREFIX=<folder>` to the `cmake --preset` command to install it elsewhere. Quit REAPER before you build again on Windows.

## System requirements

See the [system requirements](https://github.com/ak5k/reaper-common/blob/main/docs/system-requirements.md) of the released files.
