# Robot Arm Control Protocol (DRAFT)

This is going to be used to explain how the UI will communicate to make the arm move.

## Connection
- URL: `ws://<pi-ip>:18080/robot-control`
- Every message is one JSON object with a `"type"` field.
- UI closes with code `1000` (normal). Any other close = connection dropped.

## UI → Arm

- The home position still need to be double checked
```json
{ "type": "move", "x": 0.15, "y": 0.0, "z": 0.10 }
{ "type": "home" }
{ "type": "gripper", "open": true }
{ "type": "estop" }
{ "type": "heartbeat" }
```

| type | fields | arm should... |
|---|---|---|
| `move` | `x`, `y`, `z` (numbers) | move the end of the arm to that position |
| `home` | none | return to the safe home pose |
| `gripper` | `open` (true/false) | open or close the gripper |
| `estop` | none | stop all motion immediately |
| `heartbeat` | none | nothing, just proves the UI is still connected |

## Arm → UI

```json
{ "type": "status", "state": "idle", "pose": { "x": 0.15, "y": 0.0, "z": 0.10 }, "gripper": "open" }
{ "type": "error", "message": "target out of reach" }
```

| type | fields | when it's sent |
|---|---|---|
| `status` | `state` (`idle` / `moving` / `stopped` / `error`), `pose` (`x`, `y`, `z`), `gripper` (`open` / `closed`) | after every command, and every 500 ms while moving |
| `error` | `message` (text) | when a command can't be done (bad JSON, unknown type, out of reach) |

## Units & Frame
- Positions are in **idk**, relative to the **arm base**. *(need to check with the actual hardware)*

## Safety
- `estop` is handled immediately, before anything else.
- If no `heartbeat` arrives for 1 second, the arm stops.
- UI sends a `heartbeat` every 250 ms.
- Close code `1000` = normal disconnect. Anything else = dropped connection; the arm stops.

## Open Questions
- Does the arm take x/y/z coordinates or joint angles?
- Confirm units and reference frame (camera detections are in `camera_color_optical_frame`).
- What is the arm's reachable range (for UI input validation)?
- Is there an automatic sorting mode (start/stop)?
- Should a dropped connection stop immediately or slow down first?