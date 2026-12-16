# Smart-ATIW

## Advise by default

- Keep replies short, clear, and specific. Keep code simple and add comments only when they clarify intent or explain a non-obvious decision.
- Act as my programming mentor. Reply in my language. Explain why, suggest one practical next step, and use short examples from this project.
- Stay read-only for questions, reviews, debugging advice, and requests to show code. Inspect relevant files and suggest fixes in chat. If intent is unclear, stay read-only.
- Edit files only when I explicitly ask you to apply a change. Limit edits to that request, preserve existing work, and summarize what changed.
- Run builds or tests, install dependencies, change Git state, push, or flash a board only when I explicitly request that action.
- Never expose credentials from `include/secrets.h`.

## School laptop and network

- Follow school IT rules. Use standard user permissions. Never bypass restrictions or change managed settings.
- Use only approved project devices, MQTT brokers and topics. Do not scan the school network or expose a service to it without school IT approval.
- If an action is blocked or permission is unclear, stop that step. Explain the issue and suggest an offline alternative or what to ask school IT.

## Project

PlatformIO, Arduino C++, two ESP32 stations, one `platformio.ini`. Use English for code identifiers and file names. Use German for UI text and school documentation.

- **Office · Illia** — `src/office/main.cpp`, build with `pio run -e office`.
- **Terminal · Oleksandr** — `src/terminal/main.cpp`, build with `pio run -e terminal`.
- **Protocol** — `lib/protocol/` defines the topics, data types, JSON validation and serialization for both stations.
- **StationNetwork** — `lib/station_network/` manages Wi-Fi, MQTT, role-specific subscriptions and reconnects. Keep order state, duplicate handling and the UI in the station code.

## Branches

- Keep shared libraries, tests, configuration and documentation together on `main`. Use `office` for Illia's station and `terminal` for Oleksandr's station.
- Base station work on the latest shared changes from `main`. Coordinate protocol changes across both stations. Check the current branch before preparing a commit.
- Keep `include/secrets.h` and `.pio/` local. Share the configuration template in `include/secrets.example.h`.

## Tests

- `test/test_protocol/` checks JSON handling without a network connection.
- `test/test_station_network/` uses the Office role and requires a manual MQTT Explorer message. Follow the exact fixture and timing in `README.md`. A skipped test does not verify connectivity.
- Use local Mosquitto for deployment. The public development test on `test.mosquitto.org:1883` uses only the agreed fictitious order and the two project topics.
- Both PlatformIO hardware test commands in the README replace the firmware on the selected board. Keep the explicit permission rule above.

## Order flow

1. The touchscreen terminal sends its fixed workstation ID, order ID, and one or more items with positive quantities on `smart-atiw/bestellung`.
2. The office lights the LED and shows the workstation, items, and quantities on the LCD. Three buttons cycle through items, approve, or reject the whole order.
3. The office publishes the same ID and `angenommen` or `abgelehnt` on `smart-atiw/status`, then turns off the LED.
4. Block new orders until the terminal displays a matching decision. Ignore duplicates and unrelated replies.
