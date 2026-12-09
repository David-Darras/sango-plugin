# Tutorial 5: Add an ability

> **No code needed.** In [Sango Studio](https://github.com/David-Darras/sango-studio), the page **Ability** makes a new ability and changes the abilities of the game with *When / If / Then* rules. See [Make the ability with Sango Studio](#make-the-ability-with-sango-studio-without-code). Write C++ only for an effect that the rules cannot do.

In this tutorial, you add a new ability: **Quick Start**.
When the Pokémon enters a battle, its Speed increases by one stage.

**Time:** 15 minutes.
**You need:** [Tutorial 4](04-add-a-move.md).
**Read first:** [The battle engine](../concepts/battle-engine.md).

## How a new ability works

Alpha Sapphire has 191 abilities (ids 1 to 191). An ability id is one byte,
so a new ability has an id from 192 to 255.

A new ability has:

- a name and a description,
- reactions: the functions that the battle engine calls at some moments.

## Step 1: Choose an id

The overlay uses the ids 248 to 255. Use a different id, for example 230.

## Step 2: Write the ability

Make the file `myhack/src/my_abilities.cc`:

```cpp
/**
 * @file my_abilities.cc
 * @brief The new abilities of my ROM hack.
 */

#include "battle/constant/moment_kind.h"
#include "battle/constant/mutation_kind.h"
#include "battle/constant/situation_key.h"
#include "battle/constant/stat_stage_effect_kind.h"
#include "battle/native/controller.h"
#include "battle/native/mutation.h"
#include "battle/native/situation.h"
#include "battle/patch/game_extension.h"

namespace myhack {

/// The id of Quick Start.
constexpr AbilityId kAbilityQuickStart = static_cast<AbilityId>(230);

namespace {

// The reaction: the battle engine calls it when a Pokemon enters the battle.
void QuickStartReaction(battle::Listener* self, battle::Controller* controller,
                        battle::UID owner, s32* local_state) {
  // The moment is for all the Pokemon. Continue only for the owner.
  if (battle::Situation::Get(battle::SituationKey::kPokemonId) !=
      owner.value) {
    return;
  }

  // Ask for a stat change: +1 Speed for the owner.
  auto* mutation = static_cast<battle::AdjustStatStageMutation*>(
      controller->Create(battle::MutationKind::kAdjustStatStage, owner));
  mutation->show_ability_banner = true;  // Shows "Quick Start" on screen.
  mutation->target_count = 1;
  mutation->target_ids[0] = owner;
  mutation->stage_kind = battle::StatStageEffectKind::kSpeed;
  mutation->stage_delta = 1;
  controller->Apply(mutation);
}

const battle::ReactionTable kQuickStartReactions[] = {
    {battle::MomentKind::kPokemonEntered, QuickStartReaction},
};

} // namespace

void RegisterAbilities() {
  battle::GameExtension::AddAbility(
      {kAbilityQuickStart, u"Quick Start",
       u"Raises the Speed of the Pokémon\nwhen it enters a battle.",
       kQuickStartReactions, SIZE(kQuickStartReactions)});
}

} // namespace myhack
```

## Step 3: Register the ability at the start

In `myhack/src/entrypoint.cc`:

```cpp
#include "myhack/my_moves.h"

namespace myhack {
void RegisterAbilities();
}

void SetUpHack() {
  pokemon::Shiny::GetInstance().rate = pokemon::ShinyRate::k1_1;
  myhack::RegisterMoves();
  myhack::RegisterAbilities();
}
```

## Step 4: Give the ability to a Pokémon

Add this action to `myhack/src/my_pages.cc`, like in [Tutorial 4](04-add-a-move.md):

```cpp
static void GiveQuickStart(void* args) {
  savedata::PokemonParam* first = savedata::PokemonTeam::GetInstance().Get(0);
  if (first == nullptr) return;

  pokemon::EditPokemon edit(*first);
  edit->ability = static_cast<AbilityId>(230);
}
```

```cpp
app.Add("Heal the party", HealParty)
   .Add("Teach Thunderclap", TeachThunderclap)
   .Add("Give Quick Start", GiveQuickStart);
```

## Step 5: Build and test

```bash
make myhack
```

1. In the overworld, open the menu: **My options > Party > Give Quick Start**.
2. Open the summary of the first Pokémon: the ability is **Quick Start**.
3. Start a battle. The banner "Quick Start" shows, and the Speed increases.

## Make the ability with Sango Studio, without code

You can also make a new ability in Sango Studio. You write no code.

1. Open the page **Ability** and click **+ New ability**.
2. In the **Text** tab, write the name and the description in each language.
3. In the **Reactions** tab, build the reactions with the menus: **When** (a
   moment), **If** (conditions), **Then** (actions).
4. Click **Save**. The studio writes `sdmc:/sango-studio/ability/<id>.bin`.

The plugin reads the file (see `battle/patch/studio_abilities.h`) and registers
the ability, like `GameExtension::AddAbility()` does. It works in the overlay
and in each product that calls `core::StudioFiles::Load()`. While the game
runs, the plugin reads the file again when you save it, and the battle uses the
new reactions at the next battle.

Rules to know:

- The ids of the studio go from 192 to 255. The overlay uses 248 to 255 for its
  examples: do not use these ids in the studio.
- The studio makes 32 new abilities at most.
- When you delete an ability in the studio, its reactions stop at once, but its
  name stays in the lists until the game restarts.
- The plugin shows the text of the language of the game. When the player changes
  the language, the plugin reads the texts again.

## Change an ability of the game with Sango Studio

The **Reactions** tab of an ability of the game (1 to 191) shows what the game
does, written as rules, for the abilities that the rules can express
(Intimidate, Volt Absorb, Technician...). Change a value and click **Save**:

- The studio writes `sdmc:/sango-studio/ability/<id>.bin` with empty texts (the
  ability keeps the name and the description of the game) and
  `sdmc:/sango-studio/ability/game.bin`, the list of the abilities of the game
  that have a file.
- The plugin calls `GameExtension::ReplaceGameAbility()`: the battle runs the
  rules of the file and not the code of the game for this ability.
- **Back to the code of the game** deletes the file: the game runs its code
  again at the next battle.

The plugin keeps 48 abilities of the studio at the same time: the new ones and
the abilities of the game that have a file. The rules of the abilities of the
game work in Omega Ruby and Alpha Sapphire only.

## Useful moments

The moments are in `lib/include/battle/constant/moment_kind.h`.

| Moment | When |
|---|---|
| `kPokemonEntered` | A Pokémon enters the battle. |
| `kAfterAbilityChange` | A Pokémon gets a new ability (for example with Skill Swap). |
| `kMoveExecutionStart` | A move starts. |
| `kDamageSequenceEndRealHit` | A move did damage. |

> **Tip:** An ability that acts on entry usually reacts to `kPokemonEntered`
> **and** `kAfterAbilityChange`. See the Surge abilities in
> `overlay/src/custom_abilities.cc`.

## Examples in the project

`overlay/src/custom_abilities.cc` contains complete examples:

| Ability | What it shows |
|---|---|
| Toxic Drizzle | Weather + status condition. |
| Radioactive Drizzle | HP change, form change, type change. |
| Reality Warp | The Pokémon uses several moves. |
| Electric Surge, Grassy Surge, Misty Surge | Terrain. |
| Beast Boost | A stat change after a knock out, with the situation values. |

## What you learned

- A new ability has an id from 192 to 255 and a `battle::AbilitySpec`.
- A reaction checks the situation, then asks for a mutation.
- `GameExtension::AddAbility` registers the ability.

**Next:** [Tutorial 6: Make a move choreography](06-make-a-move-choreography.md)
