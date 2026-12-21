# Controller Test Page

Double-click `launch_controller_test.command`. It starts a local server at
http://localhost:8765 and opens the page in Chrome. Keep its terminal window open.

- `../shared/controller.js`: shared Web Bluetooth client, line parser, disconnect
  handling, and stale-data watchdog.
- `test.html`: connection progress, tilt, buttons, status, and traffic log.
- `../shared/serve_web.py`: loopback-only static server with caching disabled.
- `../shared/open_page.sh`: common startup helper for both web pages.

Connection sequence: select device -> connect -> subscribe to Notify -> send HI
and wait for PONG -> send STREAM. See `Core/Src/Link/README.md` for the wire format.

After 500ms without a valid STREAM state line, the client releases all inputs and
emits `stale`. A disconnect emits `disconnected`. Silence is normal in EVENT mode
and does not trigger that watchdog.

Use a browser with Web Bluetooth support, such as Chrome; Safari is unsupported.
On first use, allow Chrome Bluetooth access in System Settings > Privacy & Security
> Bluetooth. Close LightBlue and the BLE terminal: only one client can connect at
a time. Initial device selection requires a user click and the browser picker;
a previously selected device can be reused for reconnection.

Keep `forest-runner/`, `controller-test/`, and `shared/` together.
