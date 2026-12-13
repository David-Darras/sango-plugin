Sango Plugin {{VERSION}}
by ZettaD
https://github.com/David-Darras/sango-plugin

A plugin for Pokemon Alpha Sapphire v1.4. It changes the game while it runs:
you do not patch the game, and you share no game file.

You need
--------
- Pokemon Alpha Sapphire with the update 1.4 (title id 000400000011C500).
  Use your own copy of the game.
- Luma3DS v13.0 or later on a 3DS console, or the Azahar emulator.
- A program that opens .7z files, for the packs (for example 7-Zip).

What is in this zip
-------------------
  luma/plugins/000400000011C500/sango_plugin.3gx   The plugin.
  sango-studio/plugin/types/, sango-studio/plugin/items/                       The icons of the plugin.
  README.txt                                       This file.

Install the plugin
------------------
1. Unzip the zip at the root of the SD card.
   Azahar on Windows:  %APPDATA%/Azahar/sdmc/
   A 3DS console:      the root of the SD card.
   You get luma/plugins/000400000011C500/sango_plugin.3gx .
   Put only one .3gx file in this folder.
2. Azahar only: Emulation > Configure > System > Enable 3GX Plugin Loader.
   Console only: press L + Down + Select to open the Rosalina menu, select
   "Plugin Loader" to enable it, then press B.
3. Start Alpha Sapphire. The plugin starts with the game.
4. In the overworld, press Start to open the menu.

Install the packs
-----------------
The packs are big, so they are not in this zip. The .7z files of the packs
have NO folder inside: they hold the files directly. So you must make the
folder yourself, then unzip the pack INSIDE this folder.

The folders go in the "sango" folder of the SD card:
  Azahar on Windows:  %APPDATA%/Azahar/sdmc/sango-studio/plugin/
  A 3DS console:      sango/ at the root of the SD card.
Make the "sango" folder if it does not exist.

1. Pokemon models (the 3D models of the Pokemon, needed for the new Pokemon):
     {{POKEMON_MODELS_URL}}
   Make the folder  sango/pokemodel/  and unzip the pack in it.
   You must get files like sango/pokemodel/index.bin and sango/pokemodel/0.raw .

2. Overworld models (the 3D models of the characters, needed for the new
   characters):
     {{OVERWORLD_MODELS_URL}}
   Make the folder  sango/overworld_model/  and unzip the pack in it.
   You must get files like sango/overworld_model/index.bin .

3. Music (the music of Pokemon X and Y, optional):
     {{MUSIC_URL}}
   Make the folder  sango-studio/music/  and unzip the pack in it.
   You must get sango-studio/music/list.txt and the music files next to it.

4. Trainer models (the battle models of the trainers of Pokemon X and Y,
   optional):
     {{TRAINER_MODELS_URL}}
   Make the folder  sango/trainer_model/  and unzip the pack in it.
   You must get files like sango/trainer_model/index.bin and 75.bin, and
   the folders sango/trainer_model/sequence and sango/trainer_model/layout .

5. Tall grass (the 5 kinds of grass of Pokemon X and Y, optional):
     {{GRASS_URL}}
   This is one file, not an archive. Make the folder  sango-studio/plugin/grass/  and copy
   the file in it. You must get sango-studio/plugin/grass/grass.pc .

6. Battle backgrounds (the backgrounds of the battles of Pokemon X and Y,
   optional):
     {{BACKGROUNDS_URL}}
   Unzip the pack in  sango/ . The pack has its own folders:
   sango-studio/plugin/battle_background/ and sango-studio/plugin/names/ . You must get files like
   sango-studio/plugin/battle_background/index.bin and sango-studio/plugin/names/bgground.bin .

If a file is in sango/ and not in its folder, the plugin does not find it.
Without the packs the plugin works, but the new Pokemon, the new characters,
the extra music, the trainer models, the tall grass and the battle
backgrounds of X and Y are missing.

First steps
-----------
- Sound > Lock Music keeps the music that plays now.
- Overworld > World Overlay draws the walls, the water, the warps and the
  hidden items on the ground, in 3D.
- Save Data > Team edits the Pokemon of your team.
- Cheats > Followers > Following Pokemon: your first Pokemon walks near
  you. L plays a battle animation and R a Pokemon-Amie animation, with its
  cry.
- Do not save the game with a new Pokemon in your team: this can corrupt
  your save file.

Problems
--------
- The game stops at the start: the game version must be 1.4.
- Nothing happens: check that the plugin loader is on and that the .3gx
  file is the only one in the folder.
- Report a bug: https://github.com/David-Darras/sango-plugin/issues

=====================================================================

The plugin is free software (GPL-3.0). The models and the music of the packs
come from other games: they are not part of the plugin.
