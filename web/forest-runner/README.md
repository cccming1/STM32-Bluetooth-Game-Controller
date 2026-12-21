# Forest Runner

Double-click `launch_forest_runner.command` in this directory. The local entry
point is http://localhost:8765/game.html. Controller and keyboard input are supported.

| Action | Controller | Keyboard |
|---|---|---|
| Move sideways | Tilt left/right; 4-degree dead zone | Left / Right arrows |
| Jump | A / JUMP | Space / Up arrow |
| Fire | B / FIRE; hold to repeat | F; hold to repeat |
| Pause | PAUSE | P |

The player automatically runs forward and gradually accelerates. Each meter earns
1 point and each monster defeated by a shot earns 50 points. Jumping over a monster
avoids it without earning a kill bonus. Shots cannot clear logs. Short logs can be
avoided sideways or jumped; full-width logs must be jumped. One collision ends a run.

Disconnection, 0.5 seconds without valid input, or invalid attitude pauses the game.
Recovery starts a countdown before resuming. After disconnection, reconnect the
same controller to continue or switch to the keyboard.

- `game_core.js`: rules and tuning constants; independent of drawing and devices.
- `game_art.js`: rendering. `game.js`: controller, keyboard, UI, and audio.
- Choose tilt sensitivity on the start panel; other constants are at the top of `game_core.js`.
- Test from the repository root: `python3 tests/test_game_host.py`. It uses headless
  Chrome and a simulated controller, without real Bluetooth.
- `concepts/`: three visual directions; B, Cartoon Forest, was selected.
- Shared controller client: `../shared/controller.js`. Keep the three web
  directories together so relative links continue to work.
