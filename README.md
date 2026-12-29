# cub3D

A Wolfenstein-style 3D maze in C. Every frame is drawn pixel by pixel from a 2D text map with raycasting: no engine, no GPU, only [MiniLibX](https://github.com/42Paris/minilibx-linux) for the window and the image buffer.

A 42 project by [@msgenan](https://github.com/msgenan) and [@halifecik](https://github.com/halifecik).

<p align="center">
  <img src="docs/cub3d.gif" width="640" alt="Walking up to a purple portal door, opening it, collecting a coin and looking at the full map">
</p>

## What is in it

- Textured walls, with a different texture for each side: north, south, east and west
- Portal doors that dissolve when they open, and block you until they are open enough
- Floating coins that are hidden correctly behind walls, with a counter
- A minimap around the player, and the whole map while you hold Tab
- Mouse look, and wall collision that lets you slide along a wall

## Run it

**Linux**

```sh
sudo apt install gcc make libx11-dev libxext-dev libbsd-dev
git clone https://github.com/msgenan/42Cursus-cub3d.git
cd 42Cursus-cub3d
make
./cub3d maps/bonus/map.cub
```

**macOS:** the `macos` branch replaces the MiniLibX calls with a small SDL3 layer, so no X server is needed.

```sh
brew install sdl3 pkgconf
git switch macos
make
./cub3d maps/bonus/map.cub
```

Start it from the repository folder: the door and coin textures are loaded from `./textures`.

## Controls

| Key | Action |
|---|---|
| `W` `A` `S` `D` | Move |
| Mouse, `←` `→` | Look around |
| `E` | Open or close the nearest door |
| `Tab` | Hold to see the full map |
| `L` | Release or catch the mouse |
| `Esc` | Quit |

## Maps

A `.cub` file names four wall textures and two colors, then draws the map:

```
NO ./textures/wall/front.xpm
SO ./textures/wall/front.xpm
WE ./textures/wall/side.xpm
EA ./textures/wall/side.xpm

F 42,42,42
C 20,20,30

1111111111
1000D000X1
10N0100001
1111111111
```

| Character | Meaning |
|---|---|
| `1` | Wall |
| `0` | Floor |
| `N` `S` `E` `W` | Player start and the direction they face |
| `D` | Door |
| `X` | Coin |

The parser refuses a map that is open anywhere, has no player or more than one, has separate islands, or uses a color outside 0 to 255. Examples of each are in `maps/invalid`.

## How a frame is made

1. For each of the 1280 screen columns, a ray leaves the player and walks the grid cell by cell with DDA until it hits a wall or a closed door.
2. The distance is measured perpendicular to the camera plane, not from the player's eye. This removes the fisheye effect. Wall height is the screen height divided by that distance.
3. The hit point picks a column of the texture, which is stretched to the wall height.
4. The distances are kept as a depth buffer. Coins are sorted from far to near and drawn column by column, only where they are closer than the wall.

An opening door lets a growing random share of the rays through, which is where the dissolve effect comes from.

## Code

```
src/parse     reading and checking the .cub file
src/init      player, textures, window
src/raycast   DDA, distances, wall drawing
src/game      loop, keys, mouse, movement
src/bonus     doors, minimap, coins
maps          valid, invalid and bonus maps
```

`test_maps.sh` runs every map under Valgrind.
