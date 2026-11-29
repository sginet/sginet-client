# xsginet properties

The X11/Motif client `xsginet` stores its settings in `~/.sginet-properties`.
The file is created when xsginet first saves a setting. Some keys are written by xsginet itself; the others you add by hand. Restart `xsginet` after editing the file.

## Appearance

| Key | Default | Description |
|-----|---------|-------------|
| `xsginet_text_color` | `#0602d8` | Text color of the systems list, the hinv values and the screenshot dialog. Takes an X color name (e.g. `yellow`) or `#rrggbb`. Set a light color on dark desktop schemes. A matching resource in `~/.Xdefaults` still takes precedence. |

## Startup

| Key | Default | Description |
|-----|---------|-------------|
| `xsginet_disable_splashscreen` | `0` | `1` hides the splash screen on startup, same as `--nosplash`. |

## Main window sections

These are set from the *File* menu (*Show volume control*, *Show CPU load*).

| Key | Default | Description |
|-----|---------|-------------|
| `xsginet_show_volume_control` | `0` | `1` shows the volume control bar below the systems list. |
| `xsginet_show_cpu_load` | `0` | `1` shows the CPU load bar below the systems list. |

## Window geometry

xsginet saves the main window's position and size when it quits and restores them on the next start. A `-geometry` command line option overrides the saved values.

| Key | Default | Description |
|-----|---------|-------------|
| `xsginet_window_x` | – | Saved horizontal position of the window (written by xsginet). |
| `xsginet_window_y` | – | Saved vertical position of the window (written by xsginet). |
| `xsginet_window_width` | – | Saved window width (written by xsginet). |
| `xsginet_window_height` | – | Saved window height (written by xsginet). |
| `xsginet_restore_position` | `1` | `0` does not restore the saved position, same as `--norestore-position`. |
| `xsginet_restore_width` | `1` | `0` does not restore the saved width (the height is still restored), same as `--norestore-width`. |

## Example

```
xsginet_restore_position=1
xsginet_restore_width=1
xsginet_show_volume_control=1
xsginet_show_cpu_load=0
xsginet_text_color=#ffffff
```
