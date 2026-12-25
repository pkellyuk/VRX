# The modelled halls (xluxury branch)

Nineteen rooms built the way the [luxury home theatre](XLUXURY.md) is: real geometry with its own
baked light, lit live by the picture. Each follows a reference picture. In the desktop app they
are in **Room > Environment**; `--room-env=` takes the name or the number, at any `--room`.

| Room | `--room-env` | What it is |
|---|---|---|
| **Gaming room** (the default) | `studio`, 22 | A light, quick room: LED lines in the ceiling, light blue neon, one gaming chair. No rows: the chair is where the Distance slider puts you. |
| **Lounge** | `lounge`, 3 | Brown velvet and timber round a starry ceiling with a violet cove: red-lit curtains over a low stage, a stone fireplace, a bookcase, plants and candles, and a big corner sofa with you on it, wherever the Distance slider puts it. It replaces the first lounge. |
| **Starship cinema** | `starship`, 8 | A ship's lounge under a great oval of lit segments: ribs with a line of amber down each, screens of controls, slanting windows over a planet. The ship, its name and its emblem are our own. It replaces the first starship. |
| **Barn cinema** | `barn`, `open-air`, 2 | A timber barn whose left side stands open to a golden meadow at sunset. It replaces the open air at night. |
| **Dungeon cinema** | `dungeon`, 5 | A Gothic stone hall: ribbed vaults, leaded windows with moonbeams, gargoyles, candle hoops, braziers and a dragon over the screen. It replaces the first dungeon. |
| **Hell** | `hell`, 6 | A cavern with lava falls, braziers, gargoyles, banners and a horned skull over the screen. It replaces the first Hell. |
| **Cyberpunk neon cinema** | `neon`, `cyberpunk`, 7 | A black timber room drawn in red and green neon: a stepped ceiling, a sign, paper lanterns, bamboo, and a wide window on clouds by starlight. It replaces the flat neon cinema. |
| **Future Room** | `future`, `future-room`, 9 | A lounge under a half-glass dome over a sea of clouds at sunset. It replaces the loft. |
| **Heaven** | `heaven`, 11 | A marble and gold basilica, open on both sides to a sea of cloud and a radiant sun. |
| **Moonbase cinema** | `moon`, `moonbase`, 12 | A gunmetal module with an eight-sided window on the Moon's plain and the Earth. |
| **Xeno cinema** | `xeno`, 13 | A hall that was grown, not built: bronze ribs that climb to a ring in the roof with a creature asleep above it, walls of cable, specimen jars, skeletal guardians, a floor of steel grating and recliners with a spine down their backs. |
| **Waifu cinema** | `waifu`, 14 | A black room lit in pink and violet: a tray of cherry branches in the ceiling, paper lanterns and screens, a figure in a kimono in her niche, swords and a neon cat. |
| **Art deco cinema** | `deco`, 15 | Black marble veined with gold, a stepped ceiling, a tiered glass chandelier, bronze figures holding globes, a skyline in gold and burgundy velvet recliners. |
| **Gothic cinema** | `gothic`, 16 | Dark ribbed vaults, windows and lanterns of red glass, gargoyles, candelabra, pierced tracery over the screen and red leather recliners with a cross. |
| **Knights Templar cinema** | `templar`, 17 | The same vaults in warm sandstone: knights in mail and white coats, banners and shields with the red cross, candle hoops, chests and maps. |
| **Patriot cinema** | `patriot`, 18 | Mahogany panels and blue fluted columns under a ceiling of stars, with a bronze eagle over the screen, Liberty, an old flag and "We the People". |
| **Chinese New Year cinema** | `lunar`, 19 | Dark lacquer and red silk: gold fretwork lit from behind, silk lanterns, dragons wound round the columns, plum blossom, a lion's head and a round window on a pagoda at dusk. |
| **Samurai cinema** | `samurai`, 20 | Dark timber, red walls and lit paper: a suit of armour, five swords, banners, a red maple in its tray, and a round window with bamboo before a red sun. |
| **Crystal cinema** | `crystal`, 21 | Violet marble under ribs of gold: clusters of quartz lit from their roots on gold stands, a crystal ball, and a chandelier of hanging points. |

![Gaming room](docs/vrx-gaming-room.jpg)
![Lounge](docs/vrx-lounge.jpg)
![Starship cinema](docs/vrx-starship-cinema.jpg)
![Barn cinema](docs/vrx-barn-cinema.jpg)
![Dungeon cinema](docs/vrx-dungeon-cinema.jpg)
![Hell](docs/vrx-hell.jpg)
![Cyberpunk neon cinema](docs/vrx-neon-cinema.jpg)
![Future Room](docs/vrx-future-room.jpg)
![Heaven](docs/vrx-heaven.jpg)
![Moonbase cinema](docs/vrx-moonbase-cinema.jpg)
![Xeno cinema](docs/vrx-xeno-cinema.jpg)
![Waifu cinema](docs/vrx-waifu-cinema.jpg)
![Art deco cinema](docs/vrx-deco-cinema.jpg)
![Gothic cinema](docs/vrx-gothic-cinema.jpg)
![Knights Templar cinema](docs/vrx-templar-cinema.jpg)
![Patriot cinema](docs/vrx-patriot-cinema.jpg)
![Chinese New Year cinema](docs/vrx-lunar-cinema.jpg)
![Samurai cinema](docs/vrx-samurai-cinema.jpg)
![Crystal cinema](docs/vrx-crystal-cinema.jpg)

(The pictures are renders of the halls' test with a drawn film on the screen, at Room 60% and
Room light 60%.)

## In use

Everything works as in the luxury theatre: three rows (4.6, 6.5 and 8.4 m).
The gaming room and the lounge have none (`RoomSitsFree`): the Distance slider places you.

- **Room light** sets the hall's own lamps and fires and the light they cast, from off to full;
  **Light colour** tints both. The sky, sun and moon outside stay as they are, so a hall with its
  lamps out is still lit from its windows. (In Hell the fires and lava are the only light.)
- **Room** is how strongly the whole hall shows. At 0 it stays, at its dimmest (as at 5%); to have
  no room at all, choose **Screen only** in the Environment list.
- **Glass walls** and **Reflections** rest. A profile saved with one of the seven replaced rooms
  opens in the new one.

The first time a hall is built, its room is plain and a panel asks to wait. After that it comes
from the room cache.

## The room cache

A finished hall is kept in `%LOCALAPPDATA%\VRX\room-cache` (`room_luxury_cache.h`): one file for
each hall, seat and screen shape with its mesh and light (30 to 85 MB), and one for each room with
its textures (55 MB, 120 MB with a cloudscape). It is back in about a tenth of a second when the
room is the same, and in about half a second from another room.

- Once a hall has stood for five seconds, its other two seats are built onto the disk as well, by
  two threads at the lowest priority, so changing seat is quick from the start. Anything the
  viewer asks for stops that at once.
- The files name the engine that made them (its SHA-256), so a new version builds its halls anew;
  another version's files go after a day. Changing the screen's size or curve makes a new hall.
- The cache takes 1.5 GB at the most (the files used longest ago go first), and leaves 4 GB of the
  disk free. A damaged file is not used. The folder may be deleted at any time.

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
| Neon | `room_neon.h` | `room_neon_shader.h` |
| Xeno | `room_xeno.h` | `room_xeno_shader.h` |
| Waifu | `room_waifu.h` | `room_waifu_shader.h` |
| Art deco | `room_deco.h` | the salons' |
| Gothic, Knights Templar | `room_vaulted.h` | the salons' |
| Patriot | `room_patriot.h` | the salons' |
| Chinese New Year, samurai | `room_orient.h` | the salons' |
| Crystal | `room_crystal.h` | the salons' |
| Gaming room | `room_studio.h` | `room_studio_shader.h` |
| Lounge | `room_lounge.h` | the salons' |
| Starship | `room_starship.h` | the salons' |

`room_sky_shader.h` holds what the skies share. There are no image or model files: all of it is
made by code. What the theatre did not need:

- **The outdoors** (`Outdoors(mat)` in C++, `OUTSIDE(m)` in HLSL: keep the two the same) stands at
  its true size and distance, casts no shadow into the hall and lights itself. A low sun and the
  sky come in through the openings (`Air`, a table per hall).
- **The cloudscapes** (`room_vista.h`): Heaven, the Future Room and the neon cinema look out on
  nothing but sky and a sea of cloud. It is marched once on the CPU through a volume of billows, lit by the hall's own
  sun, into a picture of the whole sphere (6144 x 2048, finest at the horizon). The shader's sky
  and sun stand behind it, let through by its alpha.
- **Lamps and sky apart**: the bake notes how much of each vertex's light comes from outside
  (`Vertex::sky`), and the shaders keep the two apart (`LAMPS`, `DAY`), so the sliders dim and
  tint only the lamps.
- **Glows** (`Glow`): fires, lamps and lava as small area lights in the bake.
- **What is only light** (`InLight`: flames, holograms, moonbeams, the halo beside a neon line, the fluid in a jar) is drawn last, added to the
  picture behind it, and stops no ray.
- **Borrowed light** (`Mesh::like`): a hair of a fur bakes its light at its root and its tip, and
  its other vertices take it from there.
- **Limbs** (`Limbed`, `room_xeno.h`): a round body swept along a smooth line, its radius free to
  swell along it and round it: the xeno cinema's bones and hoses.
- **The salons** (the seven from art deco to crystal, the lounge and the starship) share a kit, `room_salon.h`, and a shader, `room_salon_shader.h`.
  A room is a `Look` - a list of `Paint`s, each a colour with a finish: velvet, metal, wood, marble,
  lit paper, crystal and so on - with its layout, builders, seat work and lights, in one row of the
  table in `room_salons.h`. The shader's table of paints is written from the same `Look`, and every
  material of the older halls is given a paint, so their columns, candles, vaults and lanterns can be
  used again. A new room in this style is one header and one row.
- Each hall has a pixel shader of its own (`LuxuryShaders`), so none pays for another's materials.

## Cost

RTX 5060 Ti and a 16-thread CPU, nothing else running:

| Room | Triangles | GPU time | Time to build |
|---|---|---|---|
| Gaming room | 100,000 | 0.7 ms | 0.7 s |
| Lounge | 451,000 | 1.9 ms | 5 s |
| Starship cinema | 510,000 | 1.8 ms | 5 s |
| Luxury theatre | 557,000 | 1.8 ms | 6 s |
| Future Room | 551,000 | 2.0 ms | 10 s |
| Heaven | 822,000 | 2.1 ms | 12 s |
| Moonbase cinema | 1,080,000 | 2.5 ms | 13 s |
| Hell | 1,201,000 | 2.7 ms | 14 s |
| Barn cinema | 947,000 | 2.2 ms | 16 s |
| Dungeon cinema | 1,666,000 | 3.6 ms | 22 s |
| Cyberpunk neon cinema | 452,000 | 1.7 ms | 11 s |
| Xeno cinema | 2,116,000 | 3.1 ms | 23 s |
| Waifu cinema | 1,464,000 | 2.6 ms | 24 s |
| Art deco cinema | 658,000 | 2.5 ms | 7 s |
| Gothic cinema | 1,370,000 | 3.0 ms | 19 s |
| Knights Templar cinema | 1,769,000 | 3.3 ms | 18 s |
| Patriot cinema | 723,000 | 2.4 ms | 8 s |
| Chinese New Year cinema | 1,192,000 | 2.4 ms | 14 s |
| Samurai cinema | 952,000 | 2.6 ms | 9 s |
| Crystal cinema | 759,000 | 3.0 ms | 8 s |

The GPU time is the slowest of the ten test views, for both eyes at 1470 x 981. As with the
theatre, a hall that takes too long is drawn at a lower resolution until it fits; the picture
always keeps its own.

## Tests

- `test-room-luxury.bat --hell` (`--future`, `--heaven`, `--barn`, `--moon`, `--dungeon`, `--neon`, `--xeno`,
  `--waifu`, `--deco`, `--gothic`, `--templar`, `--patriot`, `--lunar`, `--samurai`, `--crystal`, `--studio`,
  `--lounge`, `--starship`; the
  theatre without one): 81 shapes of the hall must be sound and leave the whole screen in view,
  then ten views are drawn and compared with rays. `--halls` runs the 81 shapes alone, `--quick`
  the views alone. `--light`, `--room` and `--colour` set the sliders for the views.
- `--cache` and `--loader`: a hall comes back from the disk exactly as it was, a damaged or foreign
  file is refused, the other seats are built ahead and give way at once, and a change of seat
  takes under 1.5 s.
- `SelfTestLuxury` (`--selftest`): the engine's passes in every hall, flat and curved. The check on a new
  build's first start takes the luxury theatre only, so that it does not hold up the picture.
- `TestRoomLuxury` and `TestRoomEnvironments` in `playback_test`; the desktop's smoke test.
