# Luxury home theatre (xluxury branch)

![The luxury home theatre](docs/vrx-luxury-theatre.jpg)

A movie room modelled on a photograph of a private home cinema: walnut panelling, arched bays
of red damask, a groined ceiling painted as a night sky with blue cove lights, opal globe
lamps on chains, a carved proscenium with swags, three rows of five red leather recliners and a
brown carpet with gold medallions.

In the desktop app: **Room > Environment > Luxury home theatre**. From the command line:
`--room-env=luxury` (or 10).

- **Seat** is the front, middle or back row: 4.6, 6.5 or 8.4 m from the screen.
- **Room light** is the lamps, the coves and the stars. Picking the theatre turns it up to 60%
  (the picture above) if it was at a new install's 15% or lower; a light set higher is kept.
  Turn it down for the film: at 0 only the picture, its glow and the world colour light the hall.
- **Room** is how strongly the whole hall shows; at 0 it stays, at its dimmest. **Light colour** tints the lamps.
- **Glass walls** and **Reflections** rest, as in every environment but the room.

The proscenium is built round the picture, so any width, shape or curve fits. With a tall
picture the rows are steeper, so that the recliners in front never hide its foot.

## How it is built

The plain room and the cinema with seats are materials on the room's six faces. This one is a mesh of
about 555,000 triangles, in three files (nineteen more halls are built the same way: [XHALLS.md](XHALLS.md)):

- **`room_luxury.h`** (CPU, no graphics API): `MakeHall` sizes the hall from the `Room`,
  `BuildMesh` models it, `Bvh` traces rays through it, and the bake works out for every vertex
  the light of the lamps and coves with their shadows, two bounces, how open it is, and how much
  of each half of the picture it sees. The five materials' textures are drawn by code: there are
  no image files.
- **`room_luxury_gpu.h`** (Direct3D 12): `LuxuryLoader` builds the hall on its own thread
  (about 5 s) and `LuxuryRenderer` draws it, 4 x MSAA. The picture lights the hall live through
  the same emitters as the room. The hall has a hole where the screen shows.
- **`xrapp5.cpp`**: the eye pass (`ROOM_LUXURY`) puts the picture behind the hole, untouched
  where nothing covers it. Creatures, music visuals and floating panels are composed by distance.

Until the hall is ready the plain room is shown; then the lights come up over 1.2 s. The hall is
built again when the screen's size, shape or curve, the seat or the recentre point changes.

## Cost

RTX 5060 Ti, both eyes, the nine test views:

| Eye buffer | GPU time | Video memory for its targets |
|---|---|---|
| 1470 x 981 | 0.9 to 1.8 ms | |
| 2592 x 2592 | 2.7 to 4.2 ms | 282 MB |
| 3172 x 3172 | 3.7 to 5.8 ms | 422 MB |

This is on top of the eye pass. If the hall takes more than about 5 ms, it alone is drawn at a
lower resolution (60% at least) until it fits; the picture always keeps its full resolution.

## Tests

- `test-room-luxury.bat`: 81 halls (each seat, three widths, three shapes, three curves) must be
  sound and leave the whole screen in view; then nine views are drawn and compared with rays
  through the same mesh. `--quick` leaves the 81 halls out. It writes `luxury-*.ppm` previews
  to `--out` (the folder must exist).
- `SelfTestLuxury` (`--selftest`): the engine's own passes, every hall, flat and curved. Every picture pixel
  must match the CPU reference, and none may fall on the wrong side of the hall's edge.
- `TestRoomLuxury` in `playback_test`: the rows and the room's bounds.
