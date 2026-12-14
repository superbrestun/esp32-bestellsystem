# AGENTS.md

## Project overview

Smart-ATIW is a school project: a digital materials ordering system built
with two ESP32-S3 boards (PlatformIO, Arduino framework) communicating over
Wi-Fi and MQTT (local Mosquitto broker).

- `src/terminal/main.cpp` – order terminal (env `terminal`)
- `src/office/main.cpp` – school office station (env `office`)
- `lib/Protocol/` – shared MQTT topics, status values and JSON field names.
  Both devices include it; never duplicate these constants.
- Libraries: PubSubClient, ArduinoJson, Adafruit SSD1306 / GFX.

## Ordering rules

- An order contains one or more items. The terminal blocks submission when
  the cart is empty.
- Only one order may be open at a time. Submission is enabled again only
  after approval or rejection with the matching order ID.
- The office pages through items and approves/rejects with buttons.
- Orders (`smart-atiw/bestellung`) and statuses (`smart-atiw/status`) use
  separate topics.

## Changes and verification

- Keep changes focused. Update README.md when setup or usage changes.
- Never commit Wi-Fi or broker credentials. They live in
  `include/secrets.h` (gitignored); keep `secrets.example.h` up to date.
  Do not print credentials to serial.
- When changing the MQTT interface, change it in `lib/Protocol/` and build
  both: `pio run -e terminal` and `pio run -e office`.
- When changing the ordering workflow, check: empty cart, single-item
  order, multi-item order, submission blocked while an order is open,
  submission enabled after both approval and rejection.
- Report which checks were run. Testing on two real boards is a separate
  verification step.