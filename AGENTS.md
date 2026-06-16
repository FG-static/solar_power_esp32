# Repository Guidelines

## Project Structure & Module Organization

This repository contains an ESP32 solar data collector and WeChat miniprogram dashboard.

- `firmware/`: PlatformIO ESP-IDF firmware project.
- `firmware/src/`: C files such as `main.c`, `frame_parser.c`, `solar_data.c`, `wifi_manager.c`, and `uploader.c`.
- `firmware/include/`: shared firmware headers and configuration, including `app_config.h`.
- `miniprogram/`: WeChat miniprogram source.
- `miniprogram/pages/`: page modules with matching `.js`, `.json`, `.wxml`, and `.wxss` files.
- `miniprogram/utils/`: shared JavaScript helpers such as API access.
- `project.config.json`: root WeChat project configuration using `miniprogram/` as the app root.

## Build, Test, and Development Commands

Run firmware commands from `firmware/`:

- `pio run`: build the ESP32 firmware using `platformio.ini`.
- `pio run -t upload`: flash the configured board. The current config targets `COM4`.
- `pio device monitor -b 115200`: open the serial monitor.
- `pio test`: run PlatformIO tests when test cases are added.

Open the miniprogram with WeChat Developer Tools by importing the repository root or `miniprogram/`. Use preview, simulator, and upload actions for validation.

## Coding Style & Naming Conventions

Firmware is C on ESP-IDF. Use 4-space indentation, `snake_case` for functions and variables, `UPPER_SNAKE_CASE` for macros, and `_t` suffixes for typedefs such as `solar_data_t`. Keep APIs in `firmware/include/*.h` and implementations in `firmware/src/*.c`.

Miniprogram code uses JavaScript, WXML, WXSS, and JSON. Keep page filenames aligned with the page directory name, for example `pages/dashboard/dashboard.js`. Use camelCase for JavaScript variables and functions.

## Testing Guidelines

No dedicated tests are currently committed. For firmware changes, add PlatformIO tests under `firmware/test/` when logic can be isolated, especially parser and payload conversion behavior. Name tests by module, for example `test_frame_parser.c`.

For miniprogram changes, verify affected pages in WeChat Developer Tools and check cloud/API flows with realistic `deviceId` values.

## Commit & Pull Request Guidelines

This checkout has no Git history available, so use concise imperative commit subjects, optionally scoped: `firmware: parse voltage payload` or `miniprogram: add history filter`.

Pull requests should include a short summary, changed areas, validation steps, and screenshots for UI changes. Link issues when available and call out required configuration updates such as Wi-Fi credentials, cloud environment IDs, upload endpoints, or AppID changes.

## Security & Configuration Tips

Do not commit real Wi-Fi credentials, campus authentication secrets, API tokens, or private cloud environment details. Keep placeholders in `firmware/include/app_config.h`, `miniprogram/app.js`, and private project configuration files unless the value is safe for the whole team.
