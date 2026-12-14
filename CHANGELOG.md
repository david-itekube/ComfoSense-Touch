# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [1.6.0-beta.2] - 2026-12-09

### Added
- **M5Stack NanoC6 (ESP32-C6) Headless Bridge** ([platformio.ini](platformio.ini)): added `[env:nanoc6]` (`HEADLESS_BRIDGE=1`) for an ESP32-C6 CAN-to-MQTT bridge using an external 3.3V CAN transceiver (GPIO2 TX / GPIO1 RX).
- **Home Assistant MQTT Auto-Discovery** (`src/mqtt/ha_discovery.cpp`, `src/mqtt/ha_discovery.h`): `publishHADiscovery()` publishes HA MQTT discovery payloads on MQTT connect in bridge mode.
- **Persistent Runtime Configuration** (`src/config/app_config.cpp`, `src/config/app_config.h`): `AppConfig` stores MQTT host, port, credentials, and CAN TX/RX GPIO overrides.
- **GitHub Actions CI** (`.github/workflows/ci.yml`): automated `pio test -e native` and firmware builds for `esp32s3` and `nanoc6`.
- **Unit Tests**: expanded `test/test_can_decode/test_main.cpp` and mocks (`test/mocks/WiFi.h`, `test/mocks/secrets.h`, `test/mocks/PubSubClient.h`).

## [1.6.0-beta.1] - 2026-12-07

### Added
- **UI Controls & Screens**:
  - `AUTO` ventilation button on the main screen synced with `operating_mode`.
  - `MIN 2H` (`LOW 2H`) button setting fan speed 1 for 2 hours and restoring the previous mode (`AUTO` or manual speed) on expiry or cancellation.
  - Away mode suitcase icon button (`24x24` scaled 2x, orange when active) opening a modal popup to configure away days (`1–30 d` or cancel) via CAN RMI (`0x84 15 01 0B`) and MQTT (`comfoair/commands/away_days`).
  - Clickable warning triangle opening an `ALERTES VMC` modal listing active `ErrorDataManager` errors and filter warnings.
  - Second screen (`REGLAGES`): manual Night Time Mode override, brightness slider, POSIX timezone selector, bypass status indicator, and bypass commands (`AUTO`, `OUVRIR 1H`, `FERMER 1H`).
  - Third screen (`CAPTEURS`): grouped view for temperatures, humidity, fans/airflow, and energy/filter/bypass status.
  - 24x24 stacked status icons (clock for NTP sync, bee for MQTT connection) to the right of the WiFi icon, plus `>` menu navigation button.
  - Localized filter display (`Filtre\nXX j`) with dynamic color thresholds (white >= 10d, orange < 10d, red <= 0d).
- **French & Multilingual Dates**:
  - Full French UI translation (`MIN 2H`, `NORMAL/FROID/CHAUD`, `REGLAGES`, `CAPTEURS`).
  - Configurable `DATE_LANG` in `secrets.h` (`fr`, `en`, `nl`, `de`, `es`, `it`) via `src/time/date_i18n.h`.
- **Auto CAN/MQTT Fallback**:
  - Automatic fallback to MQTT state subscriptions if no CAN frame is detected within 10s of boot.
- **Testing & Simulation**:
  - Native PlatformIO unit test suite (`pio test -e native`) with mocks in `test/mocks/`.
  - Native LVGL SDL2 UI simulator (`pio run -e sim_ui`) in `sim/main_sim.cpp`.

### Changed
- **OTA Web Server (`src/ota/ota.cpp`)**: added HTTP Basic Auth (`OTA_USER`/`OTA_PASS`), removed external jQuery CDN dependency, replaced `.html()` with `textContent` (XSS fix), streamed `/logs` to avoid heap fragmentation, and guarded `ESP.restart()` on failed flash updates.
- **CAN Protocol (`src/comfoair/message.cpp`, `message.h`)**: factorized 6 RTR request methods into `requestRTR()`, removed global `CAN_FRAME message`, added frame length checks to `LAZYSWITCH`, and expanded `DecodedMessage::val` to 20 bytes (fixes `unlimited_manual` truncation).

### Fixed
- Thread-safety: deferred `WiFi::updateWiFiIcon()` LVGL updates from FreeRTOS WiFi event task to `WiFi::loop()`.
- MQTT command validation on `ventilation_level` and `set_mode` payloads.
- `REMOTE_CLIENT_MODE`: initialized display-dependent data managers when `hasDisplay()` is true.
- V3 boot: continue without touch instead of hanging on GT911 init failure, and restart after 5s on PSRAM allocation failure.

## [1.5.2] - 2026-09-24

### Fixed
- The CAN bus initialization log always printed
  `Board: Waveshare ESP32-S3-Touch-LCD-4`, even on the headless
  ESP32-S3-RS485-CAN board. It now prints the board detected by
  `board_config.h` via a new `getBoardName()` helper. Log-only change; pins
  and behavior were already correct per board.
  Fixes [#21](https://github.com/vincentmakes/ComfoSense-Touch/issues/21).

## [1.5.1] - 2026-06-05

### Fixed
- `comfoair/commands/auto` had no effect when the unit was in `limited_manual`
  (the state produced by selecting a fan speed via touch or MQTT). The command
  only sent the operating-mode reset `85 15 08 01` (subunit `08`), but the
  firmware drives fan speed through `ventilation_level_X` = `84 15 01 01 …`
  (subunit `01`), so the active speed override was never cleared and the unit
  stayed in manual. `auto` now also sends the fan-speed reset `85 15 01 01`,
  returning the unit to auto from both `limited_manual` and `unlimited_manual`.
  Fixes [#13](https://github.com/vincentmakes/ComfoSense-Touch/issues/13).

## [1.5.0]

- Baseline release tracked from `main`.

[1.6.0-beta.2]: https://github.com/david-itekube/ComfoSense-Touch/compare/v1.6.0-beta.1...v1.6.0-beta.2
[1.6.0-beta.1]: https://github.com/david-itekube/ComfoSense-Touch/compare/v1.5.2...v1.6.0-beta.1
[1.5.2]: https://github.com/vincentmakes/ComfoSense-Touch/compare/v1.5.1...v1.5.2
[1.5.1]: https://github.com/vincentmakes/ComfoSense-Touch/compare/v1.5.0...v1.5.1
[1.5.0]: https://github.com/vincentmakes/ComfoSense-Touch/releases/tag/v1.5.0
