# Plants vs. Zombies sprite pack

Sprites from the original game (PopCap Games, 2009), prepared for the Advanced Programming project. For use in this course only.

## Files

| File | What it is |
|---|---|
| `pvz_atlas_0.png`, `pvz_atlas_1.png` | Texture pages (at most 4096×4096) with every sprite frame. Load each as one `sf::Texture`. |
| `pvz_atlas.json` | Where every frame is, and how to play each animation. |
| `background_day.png` | The lawn, 1400×600. |
| `sheets/` | The same animations as one horizontal strip per animation, handy for looking at them. You don't need these in your game. |
| `preview_scene.png` | A scene drawn from the atlas with the placement rules below, to check your own drawing against. |

You're free to use only part of this pack, or other sprites altogether.

## The JSON file

```json
{
  "pages": ["pvz_atlas_0.png", "pvz_atlas_1.png"],
  "animations": {
    "zombie_basic/walk": {
      "frames": [[0, 1234, 0, 100, 143], ...],
      "frame_size": [100, 143],
      "fps": 12,
      "loop": true,
      "origin": [7, 12],
      "ground_distance": 49.8
    },
    ...
  }
}
```

- `frames`: one entry per frame, `[page, x, y, width, height]`: the rectangle on that atlas page. Use it as the `sf::IntRect` of a sprite (`sf::Sprite(texture, rect)`).
- `frame_size`: all frames of one animation have the same size, so they line up when played.
- `fps`: frames per second. Most animations are made at 12 fps (the Cherry Bomb at 30 and the lawn mower at 20); play them faster or slower if that looks better.
- `loop`: whether the animation repeats (`false` for one-off animations such as `death`). `shoot` is marked as looping because a plant keeps shooting while a zombie is in its lane; restart it for every pea.
- `origin`: the animation's anchor point, in pixels inside the frame. Draw a frame at `entity position − origin` (in SFML: `sprite.setOrigin(origin)` and `sprite.setPosition(position)`). Different animations of the same entity have different frame sizes, but the same anchor, so switching from `walk` to `eat` doesn't make the zombie jump.
- `ground_distance` (walking animations only): how many pixels the zombie's feet move left during one play-through. Moving the zombie at `speed = ground_distance × fps / number of frames` pixels per second keeps its feet from sliding. At the given fps, the Pole Vaulter's `run` (about 10 px/s) comes out slower than a Basic Zombie's `walk` (about 13 px/s), and the Newspaper Zombie's `walk_angry` is as fast as its `walk`. To make them faster, as the assignment asks, raise the fps of those animations (for example ×2); the formula then still gives a speed without sliding.

Single images (UI, projectiles, effects) are animations with one frame. Their origin is their top-left corner `[0, 0]`, except the peas, whose origin is their centre.

## Placement

These positions are for an 800×600 window, and they are what `preview_scene.png` uses. You don't have to copy them: your game works in its own normalised coordinates and the Camera converts them to pixels.

- **Background:** draw `background_day.png` at x = −220, so the visible part is x 220–1020.
- **Lawn grid:** 5 rows × 9 columns of 80×100 pixels; the top-left corner of cell (row, column) is at `(40 + 80·column, 80 + 100·row)`. Everything in a row stands on the same ground line, 80 pixels below the top of the row: `y = 160 + 100·row`.
- **Plants:** anchor at the top-left corner of their cell. Their base then lands on the ground line.
- **Zombies and lawn mowers:** the anchor is where they touch the ground. Put it at `(x, 160 + 100·row)`, where `x` is the zombie's horizontal position; the drawn zombie spans roughly `x` to `x + 90` (the Pole Vaulter about 15 pixels further right). Use your own, smaller hitbox for collisions. Lawn mowers go at `x = −20`.
- **Projectiles:** the anchor is the centre of the pea. Peas fly about 30 pixels below the top of their row (`y = 110 + 100·row`).
- **Sun:** the anchor is the centre of the sun.
- **Draw order:** draw the lawn row by row, top row first, so that things in a lower row overlap things in the row above. Within a row: lawn mower, plants, zombies, then projectiles.

## Animations

| Entity | Animations |
|---|---|
| `sunflower` | `idle` |
| `peashooter`, `snowpea` | `idle`, `shoot` (play `shoot` once per pea; the pea leaves the mouth at about the middle of it) |
| `wallnut` | `idle`, `idle_cracked1`, `idle_cracked2` (switch at 2/3 and 1/3 of its health) |
| `potatomine` | `unarmed` (just planted), `arming` (once, when it becomes armed), `armed` |
| `cherrybomb` | `idle`, `fuse` (once, then explode) |
| `torchwood` | `idle` |
| `zombie_basic` | `walk`, `walk2` (a second walk cycle, for variety), `eat`, `death`, `idle` |
| `zombie_cone`, `zombie_bucket` | `walk`, `eat`, and `walk_damaged1/2`, `eat_damaged1/2` for a dented hat. When the hat is gone, switch to `zombie_basic`. |
| `zombie_newspaper` | `walk`, `eat`, `*_damaged1/2` (torn paper), `gasp` (once, when the paper is destroyed), `walk_angry`, `eat_angry`, `death` |
| `zombie_polevaulter` | `run` (with pole), `jump` (once), `walk`, `eat`, `death` |
| `lawnmower` | `idle` |
| `sun` | `idle` |
| `projectile` | `pea`, `snowpea`, `firepea` (animated), `pea_splats`, `snowpea_splats` |
| `effects` | `explosion_powie` and `explosion_cloud` (Cherry Bomb), `explosion_spudow` and `potatomine_mashed` (Potato Mine), `zombie_head`, `polevaulter_head`, `zombie_arm`, `cone`, `bucket`, `plant_shadow` |
| `ui` | `seedbank`, `packet_<plant>`, `sunbank`, `shovel`, `shovelbank`, `flagmeter`, `flagmeter_progress`, `flagmeter_parts` |

Things to know:

- **Zombie deaths have no head, on purpose.** In the original game a zombie's head pops off when its last hit lands, and then the headless body collapses. The `death` animations are that headless body. To show the head, create a short-lived object when the zombie dies that draws `effects/zombie_head` (or `effects/polevaulter_head` for the Pole Vaulter) at the top of the zombie and lets it drop to the ground line and disappear after a second or so. If you skip this, the zombie simply loses its head and falls over, which also works.
- **The Pole Vaulter's `jump` includes the vault itself.** The zombie moves 150 pixels to the left inside the jump frames. Don't move the zombie during the jump; when it ends, move it 150 pixels left in one go and continue with `walk`.
- **Seed packets have no price on them.** Draw the cost as text at the bottom of the packet, and darken the packet while it is recharging or unaffordable.
- **Splat images are strips.** `pea_splats` and `snowpea_splats` hold 4 splats of 24×24 next to each other; pick one at random when a pea hits.
- **The flag meter** image holds the empty bar (top half) and the full bar (bottom half); draw part of the full bar to show progress. `flagmeter_parts` holds the zombie head, the flag pole and the flag (25×25 each).
- No fonts are included: the game's fonts use a format SFML can't load. Use any TTF font.
