# GazeDesk Local HTTP & SSE API Reference

When GazeDesk Studio is running, it hosts a lightweight loopback HTTP/1.1 server bound strictly to `127.0.0.1:<ephemeral_port>` (`native/gazedesk_studio.h`). External scripts, StreamDeck actions, or custom frontends can talk to this API while Studio is open.

---

## Endpoints Overview

### Pages & Static Metadata

| Method | Path | Response | Description |
| --- | --- | --- | --- |
| `GET` | `/` or `/studio.html` | `text/html` | Embedded GazeDesk Studio UI |
| `GET` | `/preview` or `/eye.html` | `text/html` | Embedded live companion renderer |
| `GET` | `/api/meta` | `application/json` | Built-in presets, color metadata, and version |

---

### Wallpaper & Configuration

| Method | Path | Body / Response | Description |
| --- | --- | --- | --- |
| `GET` | `/api/config` | `application/json` | Returns current `config.json` |
| `GET` | `/api/status` | `application/json` | `{"running":bool,"pid":int,"engine":"native","platform":str,"autostart":bool,"version":str,"repo":str}` |
| `POST` | `/api/apply` | JSON config payload | Writes `config.json`, starts or reloads the native wallpaper daemon, and returns `{ok, config, status}` |
| `POST` | `/api/stop` | *(empty)* | Stops the running wallpaper daemon and returns updated status |
| `POST` | `/api/autostart` | `{"enabled":true\|false}` | Enables or disables login autostart (Registry Run key on Windows; XDG `.desktop` on Linux) |
| `POST` | `/api/trigger` | `{"action":"purr"}` | Fires a live one-shot action on the running wallpaper daemon (`purr`, `wink`, `bounce`, `alert`, `sleepy`, `vibe`, `blink`, `dilate`, `ripple`, `beam`, `cloudy`) |

---

### Real-Time Audio Telemetry

| Method | Path | Response | Description |
| --- | --- | --- | --- |
| `GET` | `/api/audio` | `application/json` | Instant snapshot of live 3-band audio state |
| `GET` | `/api/audio/stream` | `text/event-stream` | Continuous Server-Sent Events stream (~75 ms interval) |

**Payload schema:**
```json
{
  "active": true,
  "level": 0.6820,
  "bass": 0.7200,
  "mid": 0.5410,
  "treble": 0.4830,
  "beat": 0.8500,
  "phase": 14.3200,
  "bpm": 124.0,
  "mood": "groove",
  "track": "Daft Punk - Instant Crush"
}
```
`mood` is one of `"quiet"`, `"chill"`, `"groove"`, `"hype"`, or `"drop"`.

---

### Custom Characters (`.vgch`)

| Method | Path | Body / Response | Description |
| --- | --- | --- | --- |
| `GET` | `/api/characters` | `application/json` | Array of saved custom character metadata entries |
| `GET` | `/api/characters/data?id=<id>` | `application/octet-stream` | Raw `.vgch` binary file (see [ARCHITECTURE.md](ARCHITECTURE.md#vgch--gazedesk-custom-character-format)) |
| `POST` | `/api/characters/save?id=<id>&name=<name>` | Raw `.vgch` bytes | Validates header, writes `<id>.vgch`, and updates `characters.json` |
| `POST` | `/api/characters/delete?id=<id>` | *(empty)* | Deletes `<id>.vgch` and removes entry from `characters.json` |

---

### Backdrop Photos

| Method | Path | Body / Response | Description |
| --- | --- | --- | --- |
| `GET` | `/api/bg-image` | `image/jpeg` (or `404`) | Returns current Studio backdrop preview JPEG |
| `POST` | `/api/bg-image` | Raw `VEBG` binary | Saves native wallpaper raw RGB24 backdrop (`bg_image.raw`) |
| `POST` | `/api/bg-image-jpg` | Raw JPEG bytes | Saves Studio preview thumbnail (`bg_image.jpg`) |
| `POST` | `/api/bg-image/clear` | *(empty)* | Removes saved backdrop photo files |

---

### Self-Updater

| Method | Path | Body / Response | Description |
| --- | --- | --- | --- |
| `GET` | `/api/update/check` | `application/json` | Queries GitHub Releases API (`latest`) and returns `{ok, current_version, latest_version, update_available, download_url, release_url, notes}` |
| `POST` | `/api/update/install` | `{"download_url":"...","version":"..."}` | Downloads platform binary, verifies `MZ`/`ELF` header, stages atomic swap, and relaunches GazeDesk |
