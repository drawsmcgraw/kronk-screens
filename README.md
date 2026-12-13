# ESPHome devices

## Note to Humans

This repo holds ESPHome config files for ESP32-based devices that act as screens for [kronk](https://github.com/drawsmcgraw/kronk). What follows in this README was written by, and inteneded for, AI assistants to quickly read and get up to speed on new tasking. 

## Overview


This is the ESPHome Device Builder's config folder on this workstation
(`esphome-device-builder ~/esphome`). It holds the configs for small
touch/display devices that show Home Assistant and Music Assistant
"now playing" information.

The Builder git-versions this folder (it commits on every save from its UI).
Other commits are made by the user, by hand.

## Rules

- **One folder per device, and each one stands alone.** A device folder holds
  everything that device needs: its config, includes, icons and its own
  `secrets.yaml`. No shared files, symlinks or values between folders. If two
  devices need the same value (e.g. Wi-Fi), each folder has its own copy.
- **One copy of each config.** Edit the files here. Don't keep copies elsewhere.
- **No Home Assistant-side setup.** Devices read state from HA through
  ESPHome's `homeassistant` sensors, and buttons call the Music Assistant
  JSON API directly. Don't add HA scripts, automations or integrations to
  make a device work.
- **Event-driven logic, not polling.** Use triggers (`on_value`, `on_time`,
  `on_release`, restart-mode scripts with a `delay`) instead of `interval`
  checks. (The 7"'s 1 s progress-bar tick is the one deliberate exception.)
- **Secrets stay secret.** `secrets.yaml` is gitignored in every folder.
  Never print it or paste its values anywhere.

## Devices

| Folder | Hardware | ESPHome name | IP | What it does |
|---|---|---|---|---|
| `s3-2in/` | Waveshare ESP32-S3-Touch-AMOLED-2.16 | `waveshare-esp32-kronk-ui` | 192.168.1.89 | Small "now playing": album art, title/artist, progress, music source, battery. Follows the kitchen Voice PE. |
| `kronk-7in/` | Waveshare ESP32-S3-Touch-LCD-7B (1024×600) | `waveshare-esp32-s3-7in-01` | 192.168.1.13 | Kitchen touch panel: now playing with transport, thumbs up/down, volume/mute, brightness pull-down, night sleep, and a "Kronk" text screen. See `kronk-7in/PLAN.md`. |

The 2" config's file name (`esphome-web-9072c0.yaml`) comes from its first
setup in ESPHome Web. Its device name is set inside the file.

### The 7" display

Rendered by the simulator (`kronk-7in/render-shots.sh`), from the same UI
config the device runs:

![Kronk 7" player screen](kronk-7in/shots/1-player.png)

![Kronk 7" Kronk-text screen](kronk-7in/shots/2-kronk.png)

How the 7" folder is split:

| File | Role |
|---|---|
| `kronk-7in.yaml` | The device. Flash this one. Sets which player it follows. |
| `kronk-7in-hardware.yaml` | Display, touch, backlight, IO expander, battery voltage |
| `kronk-7in-ui.yaml` | LVGL screens and all UI logic (incl. screen sleep) |
| `kronk-7in-data-ha.yaml` | Reads from HA, buttons call the Music Assistant API |
| `kronk-7in-helpers.h` | Small C++ helpers used by the UI |
| `kronk-7in-sim.yaml`, `kronk-7in-shots.yaml`, `kronk-7in-data-demo.yaml` | Desktop simulator / headless screenshots with fake data |

## Common commands

```bash
E=~/.local/share/uv/tools/esphome-device-builder/bin/esphome

# Check, then build and flash over Wi-Fi (`upload` alone pushes the OLD binary)
$E config kronk-7in/kronk-7in.yaml
$E run kronk-7in/kronk-7in.yaml --device 192.168.1.13 --no-logs
$E run s3-2in/esphome-web-9072c0.yaml --device 192.168.1.89 --no-logs

# Device logs
$E logs kronk-7in/kronk-7in.yaml --device 192.168.1.13

# 7" screenshots without hardware (PNG files in kronk-7in/shots/)
kronk-7in/render-shots.sh
```

## Things that look like bugs but aren't

- **The 2" goes dark on pause.** The Voice PE reports "idle" when paused.
  The user prefers it this way; don't "fix" it.
- **The 7" ignores music starting at night.** Between 22:00 and 06:00 it
  sleeps after 60 s with no music and no touches, and only a tap or 06:00
  wakes it.
- **The 7"'s thumbs down skips the track itself.** Music Assistant and the
  Pandora provider record the dislike but don't skip, so the panel sends one
  `next` after MA confirms the dislike.
- **`.esphome/` folders are huge (GBs).** They're build caches, gitignored
  and safe to delete (the next compile is slow).
