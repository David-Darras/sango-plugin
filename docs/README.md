# Sango Plugin documentation

This documentation helps you to make your own ROM hack of Pokémon Alpha Sapphire
with the Sango Plugin library. You do not need to know reverse engineering.

**Start with [Sango Studio](https://github.com/David-Darras/sango-studio).** It is a desktop editor for all the data of the game
(species, moves, abilities, items, types, trainers, maps, wild Pokémon, shops, texts, music, models, scripts)
and for the features of the plugin. It needs no code. You need some C++ only for a new mechanic that no page of
Studio can set. Each tutorial and each concept page says which page of Studio does the same work.

## Getting started

Do these steps in order.

1. [Install the tools](getting-started/01-install-the-tools.md): devkitPro, 3gxtool, Git.
2. [Build the plugin](getting-started/02-build-the-plugin.md): download the code and type `make`.
3. [Run the plugin](getting-started/03-run-the-plugin.md): on the Azahar emulator or on a 3DS console.
4. [Set up your editor](getting-started/04-set-up-your-editor.md): code completion and the API reference.
5. [Troubleshooting](getting-started/05-troubleshooting.md): the common problems and their solutions.
6. [Build without devkitPro](getting-started/06-build-without-devkitpro.md): build on GitHub or with Docker.

## Concepts

Read these pages to understand the code.

- [Architecture](concepts/architecture.md): the library, the products, the domains, the start of the plugin.
- [Hooks and addresses](concepts/hooks-and-addresses.md): how the plugin changes the game.
- [Game structures](concepts/game-structures.md): how the plugin reads the data of the game.
- [The battle engine](concepts/battle-engine.md): moments, reactions and mutations.
- [Scripts](concepts/scripts.md): the scripts of the game and the C++ scripts.
- [The menu](concepts/menu.md): pages and entries.
- [The 2D layouts](concepts/layouts.md): the panes of the menus of the game, and how to change them.
- [The 3D models](concepts/model-viewer.md): the parts and the materials of the models of the screen.
- [The texts of the game](concepts/game-text.md): change the dialogues and the names, add colors and pauses.
- [The signs and the triggers of the map](concepts/map-events.md): the zones that start a script, and how to add your own.
- [The world overlay](concepts/world-overlay.md): colors on the ground for the tiles, the events and the trainers.
- [The map editor](concepts/map-editor.md): paint the tiles, place events, set the music and the weather of a map.
- [The scripts without code](concepts/data-scripts.md): write scripts with steps in the menu.
- [Settings](concepts/settings.md): the values that change how a feature works.

## Tutorials

Short procedures with code that you can copy.
See [the list of the tutorials](tutorials/README.md).

| Tutorial | |
|---|---|
| [1. Create your ROM hack](tutorials/01-create-your-rom-hack.md) | [5. Add an ability](tutorials/05-add-an-ability.md) |
| [2. Add a menu page](tutorials/02-add-a-menu-page.md) | [6. Make a move choreography](tutorials/06-make-a-move-choreography.md) |
| [3. Add a hook](tutorials/03-add-a-hook.md) | [7. Write an overworld script](tutorials/07-write-an-overworld-script.md) |
| [4. Add a move](tutorials/04-add-a-move.md) | [8. Add an item](tutorials/08-add-an-item.md) |

## Reference

- [Glossary](reference/glossary.md): the meaning of each term.
- [Writing rules](reference/writing-rules.md): the style of the code, of the comments and of the documentation.
- [Tests](reference/tests.md): the tests on a computer and the check of the singletons.
- **API reference:** type `doxygen` in the project folder, then open `doxygen/html/index.html`.
