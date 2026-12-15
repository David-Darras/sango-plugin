<div align="center">

# Sango Plugin

### Make your own Pokémon Alpha Sapphire ROM hack, in C++, without changing a single game file.

![Version](https://img.shields.io/badge/version-8.0.0-4f46e5.svg)
![License](https://img.shields.io/badge/license-GPL--3.0-blue.svg)
![Language](https://img.shields.io/badge/language-C%2B%2B11-orange.svg)
![Platform](https://img.shields.io/badge/platform-3DS%20%7C%20Azahar-red.svg)
![Game](https://img.shields.io/badge/game-Alpha%20Sapphire%20v1.4-9cf.svg)

<img src="assets/readme/live-painting.png" width="235" alt="Painting the texture of a Pokémon live in battle">
<img src="assets/readme/menu.png" width="235" alt="The Sango Plugin menu over the overworld of Alpha Sapphire">
<img src="assets/readme/world-overlay.png" width="235" alt="The tiles of the overworld drawn in 3D on the ground">

**[Documentation](docs/README.md)** ·
**[Install the tools](docs/getting-started/01-install-the-tools.md)** ·
**[Tutorials](docs/tutorials/README.md)** ·
**[Glossary](docs/reference/glossary.md)**

</div>

---

## Use of AI

I did all the reverse engineering of the game myself, with IDA Pro: the addresses, the structures, the formats of the files and how the game works. I also wrote the base of this project by myself, before I used AI: most of the code, the architecture in layers and the domains.

Today I use an AI coding assistant (Claude, by Anthropic) for three jobs:

- to write the documentation and the Doxygen comments;
- to make the large refactors much easier;
- to add new features faster, on top of the code and the architecture that already exist.

I read and review the changes, and I test them in the game. I can debug and reverse the game alone, and I do not need the AI for that.

---

## What is Sango Plugin?

Sango Plugin is a C++ library for **Pokémon Alpha Sapphire v1.4**.
It runs inside the game as a `.3gx` plugin (with Luma3DS on a 3DS, or with the Azahar emulator).

It changes the game **in memory**, while the game runs:

- No ROM to patch, no `romfs` to rebuild, no game file to share.
- Your ROM hack is one small `.3gx` file. The player keeps their own legal copy of the game.
- You write normal C++: the library already knows the structures, the functions and the addresses of the game.

```cpp
// A new move, with its data, its effect and its animation.
battle::GameExtension::AddMove(
    {kMoveThunderclap, u"Thunderclap", u"A fast electric attack.\nIt calls the rain.",
     PatchThunderclapData, UseThunderShockAnimation,
     kThunderclapReactions, SIZE(kThunderclapReactions)});

// New wild Pokémon on Route 101.
overworld::WildEncounter::GetInstance().on_wild_pokemon = OnWildPokemon;

// A new character with a C++ script.
script::NativeScript::Register(kCandyGiver, CandyGiver);
```

---

## Make a ROM hack without code: Sango Studio

Most of a ROM hack is data: the species, the moves, the items, the trainers, the maps, the texts, the music. You do not need C++
for this. **[Sango Studio](https://github.com/David-Darras/sango-studio)** is a desktop editor.
You change the data in Studio, and the plugin reads your changes from the SD card, while the game runs.

| You want to... | Use |
|---|---|
| Change or add a species, a move, an ability, an item, a type or a trainer | **Sango Studio** |
| Edit the maps, the wild Pokémon, the shops, the scripts, the texts, the music, the title screen | **Sango Studio** |
| Turn the features of the plugin on or off, write the credits of your ROM, hide menu entries | **Sango Studio** (pages Features and Menu) |
| Add a new mechanic that no page can set (a new hook, a new battle rule, a new menu page) | **C++**, with this library |

The plugin is vanilla by default: every feature is off until you turn it on in Studio. See the
[Studio README](https://github.com/David-Darras/sango-studio#readme) for the list of the pages.

---

## Features

<table>
<tr>
<td width="50%" valign="top">

### ⚔️ Battle
- **New moves and new abilities** with their own effects
- **Move choreographies**: change, recolor or build the animation of a move (editor in Sango Studio)
- Trainer teams with EVs, natures, items and AI
- Double, triple, rotation and horde battles anywhere
- Type chart editor, inverse battles, Metronome-only battles
- Unlimited Mega Evolutions
- A bigger star effect when a shiny Pokémon comes out of its Poké Ball

</td>
<td width="50%" valign="top">

<img src="assets/readme/move-animation.png" alt="A custom move animation">

</td>
</tr>
<tr>
<td width="50%" valign="top">

<img src="assets/readme/new-pokemon.png" alt="A generation VIII Pokémon in battle">

</td>
<td width="50%" valign="top">

### 🐉 Pokémon
- **Generation VII, VIII and IX Pokémon** in the game
- Alolan forms, **Legends: Z-A Mega Evolutions**, Gigantamax forms
- Shiny rate, evolutions, Mega Evolution table
- Species and move data (editors in Sango Studio)
- Poké Marts that sell Pokémon
- **Texture painting** on the Pokémon models, live in battle

</td>
</tr>
<tr>
<td width="50%" valign="top">

### 🗺️ Overworld
- **C++ scripts**: new characters, dialogues, gifts and events
- **Free camera**, first-person view, top view
- **Multiplayer**: see other players walk in your world
- 3D tall grass, hidden items, Secret Base decorations everywhere
- **World overlay**: walls, water, script tiles, warps, hidden items and the sight of the trainers, drawn in 3D on the ground
- Weather, time of day, wild Pokémon, gift Pokémon, in-game trades
- Field moves from the menu, auto-Surf

</td>
<td width="50%" valign="top">

<img src="assets/readme/cpp-script.png" alt="A new character with a C++ script">

</td>
</tr>
<tr>
<td width="50%" valign="top">

<img src="assets/readme/team-editor.png" alt="The team editor of the in-game menu">

</td>
<td width="50%" valign="top">

### 🛠️ For ROM hack makers
- **Step-by-step tutorials** for beginners
- An in-game menu to explore and edit everything while the game runs
- Typed game structures, documented with Doxygen
- One library, as many ROM hacks as you want
- Experimental support of Pokémon X v1.5

</td>
</tr>
<tr>
<td width="50%" valign="top">

### 🌌 New types
- **Add a type**, or change the name and the icon of a type of the game
- Its own **type chart**, with a **table editor** on the bottom screen
- Icons with the style of the game (a tool draws them)
- Add types without code in **Sango Studio** (Type page)

</td>
<td width="50%" valign="top">

<img src="assets/readme/new-types.png" alt="A Celebi with two new types and four moves of four other new types">

</td>
</tr>
<tr>
<td width="50%" valign="top">

<img src="assets/readme/new-items.png" alt="The Bag with the Devolution Stone, and the list of the Pokémon that can use it">

</td>
<td width="50%" valign="top">

### 🎒 New items
- **Add an item**, or change an item of the game: its name, its description, its icon, its data and its reactions in battle
- **Items that the player uses in the Bag**: a function of your product runs on the Pokémon (shiny, hidden ability, species...)
- **Evolution stones** that make any Pokémon evolve, with the animation of the game
- Examples with their own icons: Plasma Core, Dream Pillow, Shiny Switch, Ability Switch, Evolution Prism, Devolution Stone, Knife and Philosopher Stone
- [Tutorial 8](docs/tutorials/08-add-an-item.md)

</td>
</tr>
</table>

---

## ROM hacks made with Sango Plugin

|                                                        | Product | Description |
|--------------------------------------------------------|---|---|
| <img src="assets/readme/menu.png" width="200"> | **The overlay** (`overlay/`) | Every page of the library in one menu. Explore and test the game. |
| <img src="assets/kaizo/battle-triple.jpg" width="200"> | **[Pokémon Sango Kaizo](kaizo.md)** (`kaizo/`) | A difficult version of Alpha Sapphire: Nuzlocke rules, level caps, competitive trainers, custom moves and abilities, quality-of-life features. |

Your ROM hack is the next line of this table. **[Start here.](docs/tutorials/01-create-your-rom-hack.md)**

---

## Quick start

You need [devkitPro](https://devkitpro.org) and [3gxtool](https://gitlab.com/thepixellizeross/3gxtool).
The plugin does not use libctrpf: it has its own small start-up code (`lib/src/boot`).
The [installation guide](docs/getting-started/01-install-the-tools.md) explains each step for Windows and Linux.
You can also build without these tools, on GitHub or with Docker:
see [Build without devkitPro](docs/getting-started/06-build-without-devkitpro.md).

```bash
git clone https://github.com/David-Darras/sango-plugin.git
cd sango-plugin
make
```

Copy `sango_plugin-release.3gx` to `luma/plugins/000400000011C500/` on the SD card,
enable the plugin loader and start Alpha Sapphire v1.4. Press **Start** to open the menu.
See [Run the plugin](docs/getting-started/03-run-the-plugin.md).

---

## Documentation

| | |
|---|---|
| **[Getting started](docs/README.md#getting-started)** | Install the tools, build, run, set up your editor. |
| **[Concepts](docs/README.md#concepts)** | Architecture, hooks, game structures, battle engine, scripts, menu. |
| **[Tutorials](docs/tutorials/README.md)** | Your ROM hack, menu pages, hooks, moves, abilities, animations, wild Pokémon, trainers, scripts, models, items. |
| **[Sango Studio](https://github.com/David-Darras/sango-studio)** | The editor for all the data, without code. |
| **[Glossary](docs/reference/glossary.md)** | The meaning of each term. |
| **API reference** | Type `doxygen` in the project folder. |

## Project layout

```
lib/          the library: all the features and the game structures
  include/    the headers, one folder for each domain (battle, overworld, pokemon...)
  src/        the sources
overlay/      the overlay: all the pages in one menu
kaizo/        Pokémon Sango Kaizo
docs/         the documentation and the tutorials
tools/        helper scripts
```

## Supported games

| Game | Version | Status |
|---|---|---|
| Pokémon Alpha Sapphire | 1.4 | Supported |
| Pokémon X | 1.5 | Experimental (overlay only, `make GAME=XY`) |

---

## Credits

- **David Darras (ZettaD)**: author.
- [3gxtool](https://gitlab.com/thepixellizeross/3gxtool) by ThePixellizerOSS, and the
  start-up code of the plugin (`lib/src/boot`), which comes from
  [CTRPluginFramework](https://gitlab.com/thepixellizeross/ctrpluginframework) by the same team.
- [Luma3DS](https://github.com/LumaTeam/Luma3DS), [devkitPro](https://devkitpro.org) and [Azahar](https://azahar-emu.org).

## License

Sango Plugin is free software under the [GNU General Public License v3.0](LICENSE).

Pokémon and all the related names are trademarks of Nintendo, Game Freak and
The Pokémon Company. This project is not affiliated with them.
It does not contain the game: use your own copy of the game.
