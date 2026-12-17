# Phone Finder

![Phone Finder showing three invented nearby devices](docs/screenshot.png)

A native Linux Bluetooth Low Energy scanner. It lists nearby broadcasts, sorts them by signal strength, and turns RSSI into a hot/cold bar for finding a phone or another device nearby. It uses BlueZ directly, so it does not depend on Chrome or Brave's unsupported Linux web scanning API.

## Use

Open **Phone Finder** in the app launcher and select **Start scanning**. Walk slowly nearby and watch the bars. Select a device to pin it, or filter by its name or Bluetooth address. Devices broadcasting Samsung's manufacturer ID (`0x0075`) get a **Likely Samsung** badge and match the filter word `samsung`, even when their name is hidden. This identifies the manufacturer, not the device type: it can also be a Samsung watch, earbuds or another product.

Devices broadcasting Samsung's Bluetooth company ID (`0x0075`) get a **Likely Samsung** badge, even when they have no name. The same ID can belong to a Samsung phone, watch, earbuds, or another Samsung product, so the badge narrows the manufacturer rather than proving the device is your phone.

- **About −40 dBm:** beside the device.
- **About −60 dBm:** same room.
- **About −80 dBm:** through walls.
- **About −95 dBm:** far away.

RSSI is an estimate, not an exact distance. Walls, interference and the device's radio change it. The phone must be on with Bluetooth enabled, and not every phone broadcasts a useful name. The app never pairs with devices and saves no scan history.

| Key | Action |
|---|---|
| Space | Start or stop scanning |
| Ctrl+F | Focus the filter |
| Escape | Clear the filter and pinned device |
| F1 or Ctrl+? | Show shortcuts |
| Ctrl+Q | Quit |

## Requirements

Linux with a Bluetooth Low Energy adapter, BlueZ running, and Bluetooth powered on. The app is built with Qt 6 and talks to BlueZ over the system D-Bus. Bluetooth or D-Bus permission errors are shown in the window.

## Build and test

```bash
bin/build
bin/test
cmake --install build --prefix ~/.local
```

The install command puts `phonefinder` in `~/.local/bin` and adds its launcher entry and icon under `~/.local/share`.

## Development

`src/bluezscanner.cpp` owns asynchronous BlueZ discovery and device events. `src/backend.cpp` owns sorting, filtering, pinning and expiry. `src/Main.qml` owns the window. Tests use a fake scanner and never start the real adapter. The Omarchy scaffold, theme and translator come from the Omarchy app templates; see `LICENSE` for attribution.
