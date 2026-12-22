# Bench checks

Keep both outlets empty and the enclosures closed during the initial checks. Confirm the actual device and known-good recovery method before each write.

1. Boot both devices. The receiver starts OFF, then shows heartbeat activity. It may energize only after ten valid replies and a further 60 seconds without timeout.
2. Interrupt power to the transmitter only using its existing safe disconnect. The receiver should turn OFF about 3.5 seconds after its last valid response. Restore transmitter power and check the full delay. Repeat with a receiver restart and with an interruption during qualification.
3. After the maintenance window expires with no client, the AP should disappear. With the device powered, hold its button about 3 seconds. Check that the AP appears, a client can obtain an address, and the receiver relay stays in its expected state. A short press should have no effect. Release the button before restarting.
4. An AP client keeps the window open. Disconnect and check that the timeout resumes. During an authenticated app OTA, the AP stays open and the receiver relay is held OFF; successful completion restarts qualification.
5. Validate each receiver in the final location. Record observed times separately from configured timers. The LEDs and relay sound are useful bench indicators; they do not measure contact continuity.

Any load test, final installation, or connection to load circuits should follow a separate electrical assessment and appropriate protections.
