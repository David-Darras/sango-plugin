# Tutorial 4: Add a move

> **No code needed.** In [Sango Studio](https://github.com/David-Darras/sango-studio), the page **Move** makes a new move (button **+ New move**) and changes the moves of the game, with the data, the texts and the reactions in menus. See [Make the move with Sango Studio](#make-the-move-with-sango-studio-without-code). Write C++ only for an effect that the reactions cannot do.

In this tutorial, you add a new move: **Thunderclap**.

- Type: Electric. Category: Special.
- Power 70, accuracy 100, 5 PP, priority +1.
- When the Pokémon uses it, rain starts.
- It uses the animation of Thunder Shock.

**Time:** 20 minutes.
**You need:** [Tutorial 1](01-create-your-rom-hack.md) and [Tutorial 2](02-add-a-menu-page.md).
**Read first:** [The battle engine](../concepts/battle-engine.md).

## How a new move works

The game has 621 moves (ids 1 to 621). A new move has an id above 621.
`battle::GameExtension` makes the game accept this id:

- It gives the name and the description of the move to the menus.
- It loads the data of Pound (move 1), then your function changes this data.
- It gives the reactions of the move to the battle engine.
- It selects the animation of the move.

## Step 1: Choose an id

Choose an id above 621 that no other move uses.
The overlay uses 863 to 868. Use a different id, for example 900.

## Step 2: Write the move

Make the file `myhack/include/myhack/my_moves.h`. Other files include it to
know the id of the move:

```cpp
#pragma once

#include "common.h"
#include "pokemon/constant/move.h"

namespace myhack {
/// The id of Thunderclap.
constexpr MoveId kMoveThunderclap = static_cast<MoveId>(900);

/// Adds the new moves of my ROM hack to the game.
void RegisterMoves();
} // namespace myhack
```

Make the file `myhack/src/my_moves.cc`:

```cpp
/**
 * @file my_moves.cc
 * @brief The new moves of my ROM hack.
 */

#include "myhack/my_moves.h"

#include "battle/constant/moment_kind.h"
#include "battle/constant/weather.h"
#include "battle/native/controller.h"
#include "battle/patch/extension/game_extension.h"
#include "pokemon/constant/item.h"
#include "pokemon/constant/type.h"
#include "pokemon/native/move_data.h"

namespace myhack {
namespace {

// 1. The data of the move. The game starts from the data of Pound.
void PatchThunderclapData(pokemon::MoveData& move) {
  move.type = TypeId::kElectric;
  move.category = MoveCategory::kDamage;           // Damage only.
  move.damage_category = DamageCategory::kSpecial; // Or kPhysical, kStatus.
  move.power = 70;
  move.accuracy = 100;        // 101 = the move never misses.
  move.base_pp = 5;
  move.priority = 1;
}

// 2. The animation of the move: the animation of Thunder Shock.
void UseThunderShockAnimation(u32& id, bool& is_move) {
  id = static_cast<u32>(MoveId::kThunderShock);
  is_move = true;
}

// 3. The reaction: rain starts when the move starts.
void ThunderclapRainReaction(battle::Listener* self,
                             battle::Controller* controller,
                             battle::UID owner, s32* local_state) {
  // false: the rain stops after 5 turns (8 turns with a Damp Rock).
  controller->SetWeather(owner, battle::Weather::kRain, ItemId::kDampRock,
                         false);
}

const battle::ReactionTable kThunderclapReactions[] = {
    {battle::MomentKind::kMoveExecutionStart, ThunderclapRainReaction},
};

} // namespace

// 4. Register the move.
void RegisterMoves() {
  battle::GameExtension::AddMove(
      {kMoveThunderclap, u"Thunderclap",
       u"A fast electric attack.\nIt calls the rain.",
       PatchThunderclapData, UseThunderShockAnimation,
       kThunderclapReactions, SIZE(kThunderclapReactions)});
}

} // namespace myhack
```

The text `u"..."` is a UTF-16 text: the game uses this format.
`\n` starts a new line in the description.

## Step 3: Register the move at the start

In `myhack/src/entrypoint.cc`, include the header and call the function in `SetUpHack()`:

```cpp
#include "myhack/my_moves.h"

void SetUpHack() {
  pokemon::Shiny::GetInstance().is_enabled = true;
  pokemon::Shiny::GetInstance().percent = 100.0f;
  myhack::RegisterMoves();
}
```

## Step 4: Give the move to a Pokémon

The new move is not in any learnset. For a test, add a menu action that teaches
it to the first Pokémon of the party.

In `myhack/src/my_pages.cc` (from [Tutorial 2](02-add-a-menu-page.md)):

```cpp
#include "myhack/my_moves.h"

static void TeachThunderclap(void* args) {
  // The first Pokémon of the party, or null when the party is empty.
  savedata::PokemonParam* first = savedata::PokemonTeam::GetInstance().Get(0);
  if (first == nullptr) return;

  pokemon::EditPokemon edit(*first);
  edit->moves[0] = myhack::kMoveThunderclap;  // The first move slot.
  edit->pp[0] = 5;
  edit->pp_up_count[0] = 0;
}
```

The data of a Pokémon is encrypted in the game. `pokemon::EditPokemon`
decrypts it while the object lives: change the data with `->`. At the end of
the block, it encrypts the data again and calculates the stats again. Add
`#include "pokemon/edit_pokemon.h"` at the top of the file.

| Function of `EditPokemon` | What it does |
|---|---|
| `edit->...` | Reads or changes the data (`pokemon::CoreData`): moves, item, ability, EVs... |
| `edit.SetMoves(m1, m2, m3, m4)` | Sets the moves, with their PP. |
| `edit.SetSpecies(species, form)` | Changes the species. The nickname becomes the new name. |
| `edit.GetRuntimeData()` | The level, the HP and the stats. |

To read without a change, use `pokemon::ReadPokemon(*first->core)`: it gives a
decrypted copy.

Add it to `LoadPartyPage`:

```cpp
app.Add("Heal the party", HealParty)
   .Add("Teach Thunderclap", TeachThunderclap);
```

## Step 5: Build and test

```bash
make myhack
```

1. In the overworld, open the menu: **My options > Party > Teach Thunderclap**.
2. Open the summary of the first Pokémon: the first move is **Thunderclap**.
3. Start a battle and use Thunderclap. The animation of Thunder Shock plays and rain starts.

## The data of a move

These are the members of `pokemon::MoveData` that you change most:

| Member | Values |
|---|---|
| `type` | `TypeId::kNormal`, `TypeId::kFire`... |
| `damage_category` | `DamageCategory::kStatus`, `kPhysical`, `kSpecial`. |
| `category` | `MoveCategory::kDamage` (damage only), `kStatus` (status condition only), `kEffect` (stat change only), `kRecover`, `kDamageStatus` (damage + status condition), `kEffectStatus`, `kDamageEffect` (damage + stat change of the target), `kDamageEffectUser`, `kDrain`, `kOneHitKo`, `kFieldEffect`, `kSideEffect`. A move that lowers a stat with the category `kEffect` deals no damage, whatever its power is: set `kDamage` to make it hurt. |
| `power` | The power. 0 for a status move. |
| `accuracy` | 1 to 100. 101 = the move never misses. |
| `base_pp` | The PP. |
| `priority` | -7 to +5. 0 for most moves. |
| `effect_id` | The status condition (`StatusCondition::kBurn`...). |
| `effect_rate` | The chance of the status condition, in percent. |
| `flinch_rate` | The chance of a flinch, in percent. |
| `crit_stage` | The critical hit stage. |
| `recoil`, `drain` | The recoil or the HP drain, in percent. |
| `target` | `MoveTarget::kOtherSelect` (one other Pokémon), `kEnemySelect` (one opponent), `kOtherAll`, `kEnemyAll`, `kUser`... |
| `stat_id`, `stat_stages`, `stat_rate` | Up to three stat changes: the stat (`MoveStat::kAttack`...), the number of stages, the chance in percent. |

The values come from the data of the game. The page **Game Data > Move Data** of
the overlay shows the data of all the moves: use it to copy the values of a
similar move.

## Make the move with Sango Studio, without code

You can also make a new move in Sango Studio:

1. Open the page **Move** and click **+ New move**. The new move starts like the
   move that was open (the same data).
2. Change it like the other moves: the **General** tab for the data (type,
   damage kind, power, accuracy, PP, priority, target...), the **Text** tab for
   the name and the description in every language.
3. In the **Reactions** tab, build the reactions with the menus: **When** (a
   moment of the move), **If** (conditions), **Then** (actions).
4. Click **Save**. The studio writes `sdmc:/sango-studio/move/custom/<id>.bin`.

The plugin reads the file (see `studio/moves.h`) and registers the
move with `GameExtension::AddMove()`. The ids of the studio go from 900 to 931,
and the plugin keeps 32 moves of the studio at the same time. A move without
animation plays the animation of Tackle.

The changes that you make to a move of the game in the page **Move** go to
`move/data/<id>.bin`: the plugin gives this data to the game each time it loads
the move.

## Change the code of a move of the game with Sango Studio

Some moves of the game have code for their special effect (Hex, Weather Ball,
Sonic Boom...). The **Reactions** tab of such a move shows this code as rules
when the rules can do the same thing. Change a value and click **Save**:

- The studio writes `sdmc:/sango-studio/move/rules/<id>.bin` (the rules) and
  `sdmc:/sango-studio/move/rules/list.bin` (the moves that have a file).
- The plugin calls `GameExtension::ReplaceGameMove()`: in battle, the move runs
  the rules and not the code of the game. Its data, its name and its animation
  stay.
- **Back to the code of the game** deletes the file.

A move of the game without code can get rules too (**Add my own rules**). The
plugin keeps the rules of 16 moves of the game at the same time. Omega Ruby and
Alpha Sapphire only.

## What you learned

- A new move has an id above 621 and a `battle::MoveSpec`.
- `patch_data` changes the data of Pound into the data of your move.
- A reaction changes the battle at a moment.
- `GameExtension::AddMove` registers the move.
- `pokemon::EditPokemon` changes the data of a Pokémon.

**Next:** [Tutorial 5: Add an ability](05-add-an-ability.md)
