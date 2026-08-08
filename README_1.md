# Safety Device — Live Location Tracker

Backend + web dashboard for an ESP32-based personal safety device (GPS + SOS
button + SIM800L). The device posts its GPS fix over WiFi to this server,
and the dashboard shows it live on a map.

## What's in here

- `server.js` — Express backend. Stores the latest GPS fix (and a short
  history) and serves it to the dashboard.
- `public/index.html` — live-tracking dashboard (auto-refreshes every 5s,
  shows an SOS banner when triggered).
- `esp32_add_this.ino` — code to merge into your ESP32 sketch so it posts
  location updates to this server.
- `package.json` — dependencies (just Express).

## Setup

```bash
npm install
npm start
```

The server runs on port 3000 by default. Open `http://localhost:3000` to
see the dashboard.

### Configuration

Set a shared secret so only your device can post updates:

```bash
DEVICE_KEY=your-secret-here npm start
```

Use the **same** `DEVICE_KEY` value in `esp32_add_this.ino`.

### Pointing the ESP32 at this server

In `esp32_add_this.ino`, set `SERVER_URL` to this server's reachable
address, e.g.:

```cpp
const char* SERVER_URL = "http://192.168.1.42:3000/api/location";
```

If the server isn't on your local network (e.g. it's deployed to
Render/Railway/a VPS), use its public URL instead.

## API

- `POST /api/location` — body `{ key, lat, lon, sats, sos }`, called by the
  ESP32.
- `GET /api/location` — returns `{ latest, history }`, polled by the
  dashboard.

## Notes

- Location history is stored in `data/locations.json` (gitignored, created
  automatically on first run). On hosts with an ephemeral filesystem
  (e.g. some free-tier deploys), this won't persist across restarts — swap
  in a real database if you need durability.
