# AGENTS.md

## Project overview

Smart-ATIW is a school project for a digital materials ordering system built with two ESP32 boards. The current Arduino sketches are used to test the MQTT connection. The README describes the planned ordering workflow.

- `Publisher/Publisher.ino` runs on the order terminal.
- `Subscriber/Subscriber.ino` runs on the station in the school office.
- Both sketches use the Arduino ESP32 core and `PubSubClient`.

## Ordering rules

- An order can contain one or more items. The terminal blocks submission when the cart is empty.
- Only one order may be open at a time. After submitting an order, the terminal enables submission again once it receives an approval or rejection for the matching order ID.
- The school office can page through the items and approve or reject the order using buttons.
- Orders and status updates use separate MQTT topics. Keep both sketches in sync when changing topics, JSON fields, or status values.

## Changes and verification

- Keep changes focused on the task. Update the README when setup or usage changes.
- Keep Wi-Fi and broker credentials out of commits and serial output.
- When changing the MQTT interface, compile both sketches if the ESP32 toolchain is available.
- When changing the ordering workflow, check an empty cart, a single-item order, and a multi-item order. Also check that submission stays blocked while an order is open and is enabled after both approval and rejection.
- Report which checks you ran. Testing on two ESP32 boards is a separate verification step.
