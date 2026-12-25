# The modelled halls (xluxury branch)

Six rooms built the way the [luxury home theatre](XLUXURY.md) is: real geometry with its own
baked light, lit live by the picture. Each follows a reference picture. In the desktop app they
are in **Room > Environment**; `--room-env=` takes the name or the number, with `--room` above 0.

| Room | `--room-env` | What it is |
|---|---|---|
| **Barn cinema** | `barn`, `open-air`, 2 | A timber barn whose left side stands open to a golden meadow at sunset. It replaces the open air at night. |
| **Dungeon cinema** | `dungeon`, 5 | A Gothic stone hall: ribbed vaults, leaded windows with moonbeams, gargoyles, candle hoops, braziers and a dragon over the screen. It replaces the first dungeon. |
| **Hell** | `hell`, 6 | A cavern with lava falls, braziers, gargoyles, banners and a horned skull over the screen. It replaces the first Hell. |
| **Future Room** | `future`, `future-room`, 9 | A lounge under a half-glass dome over a sea of clouds with floating cities. It replaces the loft. |
| **Heaven** | `heaven`, 11 | A marble and gold basilica, open on both sides, on islands above the clouds. |
| **Moonbase cinema** | `moon`, `moonbase`, 12 | A gunmetal module with an eight-sided window on the Moon's plain and the Earth. |

![Barn cinema](docs/vrx-barn-cinema.jpg)
![Dungeon cinema](docs/vrx-dungeon-cinema.jpg)
![Hell](docs/vrx-hell.jpg)
![Future Room](docs/vrx-future-room.jpg)
![Heaven](docs/vrx-heaven.jpg)
![Moonbase cinema](docs/vrx-moonbase-cinema.jpg)

(The pictures are renders of the halls' test with a drawn film on the screen, at Room 60% and
Room light 60%.)

## In use

Everything works as in the luxury theatre: three rows (4.6, 6.5 and 8.4 m), **Room light** for
the hall's own lamps, fires and sky, **Room** for how strongly the hall shows, **Light colour** to
tint the lamps. **Glass walls** and **Reflections** rest. A profile saved with one of the four
replaced rooms opens in the new one.

While a hall is built, its room is plain and a panel asks to wait.

## How they are built

They share the theatre's code: `MakeHall`, the rows and recliners, the ray tracer, the bake, the
loader and the renderer (`room_luxury.h`, `room_luxury_gpu.h`; `Hall::theme` says which it is).
Each adds two files:

| Room | Shape | Materials and sky (HLSL) |
|---|---|---|
| Hell | `room_hell.h` | `room_hell_shader.h` |
| Future Room | `room_next.h` | `room_next_shader.h` |
| Heaven | `room_heaven.h` | `room_heaven_shader.h` |
| Barn | `room_barn.h` | `room_barn_shader.h` |
| Moonbase | `room_moon.h` | `room_moon_shader.h` |
| Dungeon | `room_dungeon.h` | `room_dungeon_shader.h` |

`room_sky_shader.h` holds what the skies share. There are no image or model files: all of it is
made by code. What the theatre did not need:

- **The outdoors** (`Outdoors(mat)` in C++, `OUTSIDE(m)` in HLSL: keep the two the same) stands at
  its true size and distance, casts no shadow into the hall and lights itself. A low sun and the
  sky come in through the openings (`Air`, a table per hall).
- **Glows** (`Glow`): fires, lamps and lava as small area lights in the bake.
- **What is only light** (`InLight`: flames, holograms, moonbeams) is drawn last, added to the
  picture behind it, and stops no ray.
- **Borrowed light** (`Mesh::like`): a hair of a fur bakes its light at its root and its tip, and
  its other vertices take it from there.
- Each hall has a pixel shader of its own (`LuxuryShaders`), so none pays for another's materials.

## Cost

RTX 5060 Ti and a 16-thread CPU, nothing else running:

| Room | Triangles | GPU time | Time to build |
|---|---|---|---|
| Luxury theatre | 557,000 | 1.8 ms | 6 s |
| Future Room | 551,000 | 2.0 ms | 10 s |
| Heaven | 822,000 | 2.1 ms | 12 s |
| Moonbase cinema | 1,080,000 | 2.5 ms | 13 s |
| Hell | 1,201,000 | 2.7 ms | 14 s |
| Barn cinema | 947,000 | 2.2 ms | 16 s |
| Dungeon cinema | 1,666,000 | 3.6 ms | 22 s |

The GPU time is the slowest of the nine test views, for both eyes at 1470 x 981. As with the
theatre, a hall that takes too long is drawn at a lower resolution until it fits; the picture
always keeps its own.

## Tests

- `test-room-luxury.bat --hell` (`--future`, `--heaven`, `--barn`, `--moon`, `--dungeon`; the
  theatre without one): 81 shapes of the hall must be sound and leave the whole screen in view,
  then nine views are drawn and compared with rays. `--halls` runs the 81 shapes alone, `--quick`
  the views alone.
- `SelfTestLuxury` (`--selftest`): the engine's passes in every hall, flat and curved.
- `TestRoomLuxury` and `TestRoomEnvironments` in `playback_test`; the desktop's smoke test.
