# PokéSurvivor 3DS

[Español](README.md) · English · [Français](README.fr.md)

A native Nintendo 3DS port by **Dan Franza**, based on the original game by JPTER78 and its contributors. Playable solo or in co-op.

[Download the launcher-updater](https://github.com/DanFranza/PokeSurvivor3DSUpdaterLauncher/releases/latest) to start the game and install updates.

## v0.5.1 — Boss et traductions

Chase final boss: targeted Body Slam, volleys, gifts, bouncing ice balls, Yawn, Delibird raids, three Rollout charges and interruptible Rest. Achievement, mission and announcement templates are translated before formatting. Missing UI translations completed. Native graphics and Old 3DS limits preserved; no physical-hardware test claimed.

## v0.5.0 — HOME Menu and progression

- New navy-and-gold [HOME icon](assets/cia/icon.png) and [CIA banner](assets/cia/banner.png), with Dan Franza credited in the application metadata. The title ID is unchanged.
- Pokémon → Details → Mastery → View: a photo at 10,000 points, title at 25,000, type-colored gold frame at 50,000 and switchable aura at 100,000. Available mastery photos are free; regional forms use their base species photo. The wardrobe has a Titles tab and achievement frames unlock at their progression thresholds. Existing achievement currency rewards are preserved. New detailed counters start from this update where older saves contain no recoverable history.
- Kecleon offers eight replacement TMs for 50,000 coins, up to three times a day, with confirmation and rollback if saving fails.
- Weekly selection, seed and conditions match 265 fixtures evaluated with the official code. Official challenge rarity eligibility does not change the port’s custom rarities. Borrowed weekly Pokémon earn no mastery or individual prestige progress. Ranking, attempts and rewards remain local to the 3DS.
- The chase adds stage-specific obstacle schedules, walls with gaps, ice patches, avalanches, reflected Voltorb, crystal hiding, lake inertia, conveyor belts and gusts. Sack damage follows the web game’s seven-second normalization window. The final boss has three phases, pauses and transition waves. Obstacle graphics and final attacks remain native adaptations, rather than a complete reproduction of the web mode.

Old 3DS standard memory and clock settings remain unchanged, with 24 simultaneous obstacles. Save fields are append-only. Official four-player co-op, friends and tournament services remain pending; existing native co-op is preserved. This update has not been tested on physical hardware.

The [launcher](https://github.com/DanFranza/PokeSurvivor3DSUpdaterLauncher/releases/latest) reads CIA and 3DSX files from `3ds/distribution` on `port-3ds-danfranza`; these download paths remain unchanged.

## v0.4.0 — cosmetics and online services

- Paged wardrobe with 126 outfits, 111 frames and 63 trails, purchases and saved equipment. Available evolution and Mega outfit variants are retained; trails use bounded native particles.
- Profile photos: search by Pokédex number, available expressions and shiny variants. Images download from the official website over Wi-Fi and remain cached on the SD card for later offline use.
- Web account: import owned cosmetics and photos. **Options → PokéSurvivor account → Online services** provides the inbox, gift claims and gift codes. The official server grants rewards to the web account; importing them to 3DS still requires confirmation. Native runs are not submitted to official rankings; native community co-op remains two-player, separate from web rooms.
- Local reward boxes, 2026 Advent calendar, solo seasonal chase, local weekly challenge, Primal Reversions and Mega abilities/weather. Local rewards and attempts remain separate from the website. Bulk purchases support 1–99 items/TMs and a quoted maximum-upgrade purchase.

The Old 3DS Legacy/standard-memory target is preserved. Automated tests and compilation pass; this release has not been tested on physical hardware.

## Gameplay update v0.3.0

- 24 ordinary held items, two Mega Stones, consumables and a rare fourth slot. Buy starting items from Kecleon for 500 coins (experience items excluded), then choose one in Pokémon → Details → Appearance → Starting item after unlocking the upgrade.
- Type hordes, golden hour, Munchlax, altars, springs and Delibird’s gift recovery during the original game’s Christmas period. Event rewards support both co-op players.
- Solo Rocket Casino on every third Judgment visit: slots, hidden Voltorb, a race and three Pikachu-catching challenges. The run timer pauses; bets use the native 3DS save’s coins. Obsidian Mewtwo can be equipped under Appearance after unlocking it.
- Extended ability effects, updated combat/experience curves, rebalanced permanent upgrades and five banned-move slots. Evolution remains at levels 20 and 40.
- 32 Gigantamax sprites, Ash-Greninja, partner-accessible fusions and Z/Tera type choices. All 442 move names and their evolved names are available in French, English and Italian.

Old 3DS settings remain in place: standard memory, bounded effect/enemy pools and no mandatory New 3DS mode. Attacks, placement and mini-games are adapted to the native engine and dual screens; browser animations are not all reproduced. Older saves remain readable, with new fields appended. Both consoles need this version for co-op. Automated tests and successful builds do not replace testing on physical hardware.

## Build

Requirements: devkitPro (`3ds-dev`), Node.js, and Python with Pillow.

```sh
cd 3ds
node tools/export_game.js      # web game data → include/gamedata.h
node tools/export_music.js     # scores → include/music.h
python3 tools/make_sprites.py  # sprites → romfs/gfx/ and include/spritemeta.h
python3 tools/make_modern_sprites.py # new forms and Mega Evolutions
python3 tools/make_forms.py
python3 tools/make_power_sprites.py
python3 tools/make_primal_sprites.py
python3 tools/make_seasonal_sprites.py
python3 tools/make_cosmetics.py
python3 tools/export_cosmetics.py
python3 tools/make_reward_boxes.py
python3 tools/make_icons.py
python3 tools/make_vfx.py
python3 tools/make_tiles.py    # terrain → romfs/gfx/ and include/tiles.h
make                           # produces pokesurvivor3ds.3dsx
```

`romfs/gfx/` is generated and is not stored in Git. Test using Azahar or send the file to a console with `3dslink pokesurvivor3ds.3dsx`. On real hardware, music requires `sdmc:/3ds/dspfirm.cdc` (DSP1); without it, the game runs without sound.

To build the CIA after `make`, from `3ds`, run:

```sh
makerom -f cia -o distribution/pokesurvivor3ds.cia -elf pokesurvivor3ds.elf -rsf tools/cia.rsf -icon pokesurvivor3ds.smdh -banner assets/cia/banner.bnr -target t
```

## Features

The console's 3D slider enables glasses-free stereoscopic 3D by default. The second **Options** page and pause menu can disable or re-enable it. The effect requires a compatible console.

- All 18 types, weaknesses, and effectiveness messages from the web game.
- 176 moves across 37 behavior types, each with four upgrades. This includes 73 newer moves supported by the 3DS engine; Pokémon-specific moves can appear as cards from level 10. A max-level move can evolve after its required upgrade has been selected, in solo or co-op.
- 1,082 Pokédex entries, including regional forms, and 91 possible Mega Evolutions. A compatible Pokémon can find a Mega Stone in a chest and press SELECT during a run to transform temporarily. Some species have two forms, selected by the held stone.
- Enemies with varied behaviors, bosses, waves, wild shiny Pokémon, and additional maps that rotate every four minutes. Liquids can damage or slow; large chests open after standing nearby for 3.5 seconds. A bomb may drop after a defeat and damage nearby enemies.
- Permanent progression, Pokémon collection, nine-generation gacha with a guarantee, starting move selection and move bans. Upgrades are specific to each Pokémon.
- Kecleon's shop offers mints, ability capsules, and eight daily TMs from a catalogue of 92. Each Pokémon has a nature and ability. Only some ability effects are implemented; the others give +8% damage to moves of the Pokémon's type.
- Software-synthesized music and sound effects. Languages: Spanish, English, French, Italian, and Brazilian Portuguese. French Pokémon names are available.
- Events: coin-stealing Meowth, ticket-carrying Gholdengo, legendary rifts, and lost Pokémon to escort to a green marker.
- Three lower-screen pages show moves and status bars, held item and orbs, and a local map. In solo, orbs can be assigned to L and R. Move with the Circle Pad or D-pad; X/Y/B/A select the active move; START pauses and lets you reorder moves.
- After defeating a legendary in a rift, bonds can fuse moves so they fire together.
- Sun, rain, sandstorms, snow, and fog affect types and biomes.
- **Black market, exclusive to the 3DS version:** epic Pokémon cost 50,000 coins, legendary Pokémon 100,000, and Mewtwo and Mew 500,000; the game displays the shiny chance. Meowth reacts to a shiny.
- Daily and weekly missions, trophies and rewards. Completing a region's Pokédex, including legendaries, doubles that banner's shiny rate from 1% to 2%.
- Eternamax Eternatus appears at 20 minutes with three phases, four shield cores, Eternamax Beam and a victory power choice (Mega Evolution, Dynamax, Z-Ring or Terastallization). Arceus's Judgment starts at 30 minutes; Arceus can be hit but is invincible, and a random Plate determines its type.

## Co-op and community server

Local co-op connects two nearby consoles wirelessly without a server. Both must run the same game version. They run the same simulation and exchange inputs at 30 steps per second. Upgrade cards can be selected without stopping play; bond choices pause the game. A fallen partner revives when the other levels up. Entering a rift brings both players into it.

**Co-op → Community servers** accepts a nickname, `host:port` address, and up to six favorites. Servers offer leaderboards and two-player online co-op: create a private room with a six-character code, join using a code, or search publicly for a compatible game version.

To host the server, from `3ds/`:

```sh
node server/server.js [port]
```

The default TCP port is `25570` and must be reachable by players. The server saves leaderboards in `server/ranking.json` and relays game data. Co-op still needs testing on real consoles.

## Limitations and save file

Cloud saves, friends, titles and profiles, and group/item/arena achievements are not included. The Eternatus fight takes place on the current map rather than in a separate arena. All eleven held items from the web game and two Mega Stones are present, with one held item per run.

The save file is `sdmc:/3ds/pokesurvivor3ds.sav`.

## Effects, options, and animations

- Projectiles and orbits use the web game's shapes and palettes. After changing `js/entities/vfx.js` or moves, run `tools/make_vfx.py` to regenerate `romfs/gfx/vfx.t3x` and `include/vfxmeta.h`.
- The **Options** menu shows language selection on its first page, then display modes and the **Music** button on its second page. Enhanced readability shows two larger items per page in the relevant menus.
- Attack animations use Attack, Shoot, or Charge according to the move. `tools/make_acts.py` generates `romfs/gfx/pNNNN{a,h,c}[s].t3x` and `include/actmeta.h`. If an animation is missing, the game uses Walk.

## Initial quiz and Halloween

Without a save file, a personality quiz suggests a starting Pokémon. From October 30 through November 2, based on the console clock, Halloween adds night maps, pumpkins, ghosts, candy, themed music, and a Ghost Pokémon banner. A solo run started during the event keeps it until the run ends; it is disabled in co-op.

Witch Gengar replaces Arceus at the end of a run. Kecleon sells three costumes — Gengar, Pikachu, and Umbreon — for 300 candies each; purchased costumes remain available. Their resources are generated by `tools/make_sprites.py`; costumed attacks use the walking animation.

## Additional music

Open **Options**, switch to its second page, and select **Music** to preview and choose a track for both menus and gameplay. The six additional tracks come from Pixabay and were converted for 3DS playback. See [credits, sources and terms](MUSIC-LICENSE.md).

## Copyright claims

For DMCA claims concerning the 3DS port, contact Dan Franza at [danfranza@proton.me](mailto:danfranza@proton.me).
