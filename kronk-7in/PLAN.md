# Kronk 7" display: bring-up plan

Board: **Waveshare ESP32-S3-Touch-LCD-7B**. 1024×600 RGB LCD, GT911 touch,
ESP32-S3-WROOM-1-N16R8 (16 MB flash, 8 MB PSRAM), 3.7 V battery connector, microSD.
ESPHome device name: **`waveshare-esp32-s3-7in-01`** (set in `kronk-7in.yaml`).
Confirmed from the order screenshot (`pai-workspace/kronk-7-inch-ui/waveshare-esp32-model-image.png`).

All files are in `~/esphome/kronk-7in/` (moved from pai-workspace/output on 2026-12-04; device configs live in ~/esphome).

---

## Where things stand (2026-11-27)

| Piece | File | Status |
|---|---|---|
| UI: player + Kronk screens, swipe, volume bar | `kronk-7in-ui.yaml`, `icons/`, `kronk-7in-helpers.h` | Done. Matches the Claude Design mockup in screenshots |
| Fake data for the simulator | `kronk-7in-data-demo.yaml` | Done |
| Real data: reads from HA, buttons call the Music Assistant API | `kronk-7in-data-ha.yaml` | Compiles. **Never run against HA or MA** |
| Simulator (window, mouse = touch) | `kronk-7in-sim.yaml` | Done |
| Headless screenshots | `kronk-7in-shots.yaml`, `render-shots.sh` → `shots/` | Done |
| Hardware (display, expander, backlight, touch, battery V) | `kronk-7in-hardware.yaml` | Written from Waveshare's 7B docs + demo code. Compiles. **Not yet run on the board** |
| Phase 1 test (colour bars, corners, touch crosshair) | `kronk-7in-test.yaml` (deleted 2026-12-07) | Passed on the board 2026-12-04. Deleted once the full UI was running |
| Full device: hardware + UI + HA/MA data | `kronk-7in.yaml` | Compiles. Needs `ma_player_id` + `ma_auth` for buttons |

How data flows:
- **Track info, art, position and volume** come from HA. ESPHome reads entity states without any HA setup.
- **Every button** calls Music Assistant's JSON API directly (`POST <ma_url>/api` with a Bearer token). HA needs no scripts and no "allow actions" setting.

| Button | MA command |
|---|---|
| prev / next | `players/cmd/previous`, `players/cmd/next` |
| play/pause | `players/cmd/play_pause` |
| volume bar | `players/cmd/volume_set` (0–100) |
| thumbs up | `players/add_currently_playing_to_favorites` |
| thumbs down | `music/favorites/set_item` `{favorite: false}`, then `players/cmd/next` |

Neither MA nor the Pandora provider skips a track on a dislike. They store it and forward
it as a thumbs-down, so the device sends `next` itself.

---

## Phase 0: before the board arrives (can do now)

- [ ] **MA token.** In Music Assistant: Settings → your profile → tokens. Create a long-lived token. Ratings are saved for this token's user.
- [ ] **MA player id** of the kitchen Voice PE. Look under MA Settings → Players, or run the curl test below. Goes in `ma_player_id`.
- [ ] **MA address.** Confirm it. Assumed `http://kronk.local:8095`.
- [ ] **Test the MA API from the PC** before involving the device (commands under **Reference**):
  - `players/all` lists players and shows the player id.
  - `players/cmd/next` with that player id should skip the track.
  - `music/favorites/set_item` with `favorite: false` on a playing Pandora track should show up as a thumbs-down in Pandora.
- [ ] **Check `media_content_id`.** In HA, Developer tools → States → the Voice PE player. Its `media_content_id` should be an MA URI (e.g. `pandora://track/...`). The thumbs-down depends on it.
- [x] **Claude: write the hardware file** (done 2026-12-04 as `kronk-7in-hardware.yaml`; expander = Waveshare CH32V003 at 0x24, ESPHome `waveshare_io_ch32v003`).
- [ ] **Keep iterating on the design** in the simulator (see **Reference**).

## Phase 1: first power-on (display only)

Goal: show that the screen, touch and backlight work before adding any UI.

1. Plug into the **UART1** port (6, CH343 bridge → `/dev/ttyACM0`), as Waveshare's flashing guide says. Same flashing path as the small board: you're already in `dialout`. If it won't connect, hold BOOT (17), tap RESET (18), release BOOT.
2. Flash a **minimal test config**: display, a few colored boxes, and a touch logger. Check:
   - [ ] **Image:** correct colors, not mirrored, not shifted, no flicker.
     - Wrong colors → color order or data pin order.
     - Shifted or "scrolled half a page" → sync timings or PCLK. This is a known issue on Waveshare 7" boards in the HA forums.
   - [ ] **Backlight** turns on, via the I/O expander.
   - [ ] **Touch** works and the coordinates match the screen. Tap the corners and check the logs.
3. Set up Wi-Fi in the config itself, not just through improv. Last time a reflash lost improv-saved Wi-Fi.

## Phase 2: real UI

1. Flash `kronk-7in.yaml` over Wi-Fi. It already uses live HA data; the buttons stay inert until Phase 3 values are set.
2. Check on real hardware:
   - [ ] Swiping is smooth. If not: smaller `buffer_size`, PSRAM settings, PCLK. The RGB panel and PSRAM share bandwidth.
   - [ ] Buttons respond on the first tap; the 80×80 tap areas feel right.
   - [ ] Fonts and pixel digits look right at the real size and viewing distance.
   - [ ] Anything that looks off compared with the simulator. Change it in `kronk-7in-ui.yaml` so the simulator stays in step.

## Phase 3: live data and buttons

1. Swap `data:` to `kronk-7in-data-ha.yaml`. Fill in `ma_player_id`, `ma_url`, and add `ma_auth: "Bearer <token>"` to the Builder's secrets.
2. Adopt the device into HA (Settings → Devices & services → ESPHome). Give HA the encryption key when it asks.
3. Check each item and watch the logs for `MA ... failed`:
   - [ ] Title, artist and album update on a track change.
   - [ ] Album art loads (big cover and the Kronk-header thumbnail). If not: `.local` name resolution (try the IP), or a PNG instead of JPEG.
   - [ ] Progress bar moves and stays in sync after pause, seek and track change.
   - [ ] Volume bar follows changes made elsewhere, and tapping a segment sets it.
   - [ ] prev / play-pause / next.
   - [ ] Thumbs up: the track shows up in MA favorites.
   - [ ] Thumbs down: a dislike in MA, a thumbs-down in Pandora, then a skip.

## Phase 4: Kronk text output

Open question: Kronk's text comes from a voice-to-text pipeline that isn't built yet.
The screen currently expects **one HA entity** (`kronk_entity`, default `sensor.kronk_output`)
with attributes `label` (e.g. `> KRONK · WEATHER`), `headline`, and `body`.
- [ ] Decide where the pipeline writes its output. A template sensor, or the device reading it some other way.
- [ ] Decide what the screen does when there's no Kronk output (empty screen vs. a default).
- [ ] Decide whether a new Kronk message should switch to the Kronk screen automatically and return after N seconds.

## Phase 5: later / nice to have

- [ ] Battery level indicator, like the small screen. The 7B has a battery connector; check how it reports charge.
- [ ] Idle behaviour: dim or turn off the backlight when nothing is playing.
- [ ] Brightness control exposed to HA.
- [ ] A real cover-art placeholder (the design's striped pattern was simplified to a plain panel).

---

## Reference

**Simulator (window):**
```
cd ~/esphome/kronk-7in
~/.local/share/uv/tools/esphome-device-builder/bin/esphome run kronk-7in-sim.yaml
```
Mouse = touch, drag = swipe, F12 = screenshot.

**Headless screenshots** (Claude can run and view these): `./render-shots.sh` → `shots/*.png`

**MA API test from the PC** (set `TOKEN` first; don't paste the token into chat):
```
MA=http://kronk.local:8095
curl -s -X POST $MA/api -H "Authorization: Bearer $TOKEN" -H 'Content-Type: application/json' \
  -d '{"command":"players/all","args":{}}' | python3 -m json.tool | grep -E '"(player_id|name)"'
curl -s -X POST $MA/api -H "Authorization: Bearer $TOKEN" -H 'Content-Type: application/json' \
  -d '{"command":"players/cmd/next","args":{"player_id":"<id>"}}'
```

**Flashing / permissions** (lessons from the small board):
- `Failed to open serial port` → user not in `dialout`, or another program (the Builder log window) holds the port.
- The board loses improv-saved Wi-Fi on reflash → always put Wi-Fi in the config.
- "WAITING FOR HOME ASSISTANT" / no route to host → the board isn't on Wi-Fi. Read the USB logs.
- Confirm the Builder is editing the **right file** before installing. The device logs show the compile time.

**Sources:**
- [Pandora provider (thumbs via `set_favorite`)](https://github.com/music-assistant/server/blob/dev/music_assistant/providers/pandora/provider.py)
- MA API commands: `music_assistant/controllers/music/controller.py` (`music/favorites/set_item`) and `controllers/players/playback.py`, `controllers/players/volume.py` on the `dev` branch
- [Waveshare ESP32-S3-LCD-7B](https://www.waveshare.com/esp32-s3-lcd-7b.htm)
- [HA forum: Waveshare 7" display shifted / flickering](https://community.home-assistant.io/t/waveshare-esp32-s3-7inch-capacitive-touch-display-flickering-and-starting-up-scrolled-half-a-page/975437)
