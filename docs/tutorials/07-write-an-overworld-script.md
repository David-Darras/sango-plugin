# Tutorial 7: Write an overworld script

> **Less code needed.** In [Sango Studio](https://github.com/David-Darras/sango-studio), the page **World** places the characters, the signs and the warps on the map in 3D, and the page **Script** writes the field script with a built-in assembler. Use C++ scripts when the script needs a function that the script pages do not have.

In this tutorial, you add a new character to a map. When the player talks to
the character, the character asks a question and gives 5 Rare Candies.
The gift happens one time only.

**Time:** 25 minutes.
**You need:** [Tutorial 1](01-create-your-rom-hack.md) and the overlay
(`sango_plugin-release.3gx`) to find a position.
**Read first:** [Scripts](../concepts/scripts.md).

## Step 1: Find a position

You need the map id and the tile position of the new character.

1. Install the overlay (`sango_plugin-release.3gx`) and start the game. You
   can also use your ROM hack: the pages are in **All the pages** of your menu.
2. Walk to the place of the new character. Use an empty tile.
3. Open the menu: **Overworld > Location**. Write down **Map ID**.
4. Open the menu: **Overworld > Characters**. Write down **Tile X**, **Tile Z** and **Height** of the player.
   **Height** is the height (Tile Y in the script).
5. Find the name of the map id in `lib/include/overworld/constant/map.h`.

## Step 2: Write the script

Make the file `myhack/src/my_scripts.cc`. Replace the map and the position with
your values:

```cpp
/**
 * @file my_scripts.cc
 * @brief The C++ scripts of my ROM hack.
 */

#include "core/constant/event_flag.h"
#include "overworld/constant/facing.h"
#include "overworld/constant/map.h"
#include "overworld/constant/model.h"
#include "overworld/patch/map_character.h"
#include "pokemon/constant/item.h"
#include "script/patch/native_script.h"

namespace myhack {
namespace {

// The id of the script: HackScript(0) to HackScript(999) are free.
constexpr ScriptId kCandyGiver = script::HackScript(0);

// A flag of the ROM hack (0 to 4095). It remembers that the gift happened.
constexpr u16 kCandyReceived = 0;

// The script. The game runs it when the player talks to the character.
void CandyGiver(script::Context& s) {
  // The character turns to the player. At the end of the function, even
  // after a return, it goes back to normal.
  script::Conversation talk(s);

  if (s.GetHackFlag(kCandyReceived)) {
    s.Talk(u"Use the candies well!");
    return;
  }

  s.Talk(u"Hello, Trainer!\nDo you like candies?");
  if (!s.AskYesNo()) {
    s.Talk(u"Oh... Come back if you change your mind.");
    return;
  }

  if (!s.CanGiveItem(ItemId::kRareCandy, 5)) {
    s.Talk(u"Your Bag is full!");
    return;
  }

  s.GiveItem(ItemId::kRareCandy, 5);
  s.PlayJingle(script::kJingleItem);
  s.SetHackFlag(kCandyReceived);
  s.Talk(u"Here are 5 Rare Candies!");
}

} // namespace

void InstallScripts() {
  // 1. Link the script id to the C++ function.
  script::NativeScript::Register(kCandyGiver, CandyGiver);

  // 2. Put a character on the map, with this script: your map, the look of
  //    the character, then your Tile X, Tile Z and Height.
  overworld::MapCharacter::Add(
      overworld::Character(MapId::kLittlerootTown, ModelId::kResearcherMale)
          .At(47, 77, 6)
          .WithFacing(overworld::Facing::kDown)
          .WithScript(kCandyGiver));
}

} // namespace myhack
```

## Step 3: Install the script

In `myhack/src/entrypoint.cc`, declare `myhack::InstallScripts()` and call it
in `SetUpHack()`:

```cpp
namespace myhack {
void InstallScripts();
}

void SetUpHack() {
  pokemon::Shiny::GetInstance().rate = pokemon::ShinyRate::k1_1;
  myhack::InstallScripts();
}
```

## Step 4: Build and test

```bash
make myhack
```

1. Go to the map. The new character stands at your position.
2. Talk to the character. Answer **Yes**: you get 5 Rare Candies.
3. Talk to the character again: the character says "Use the candies well!".

> **Note:** The flag is in the save data. Save the game to keep it.

## The options of a character

| Function of `overworld::Character` | Meaning |
|---|---|
| `Character(map_id, model_id)` | The map and the model (`lib/include/overworld/constant/model.h`). |
| `Character(model_id)` | A character on all the maps. |
| `.At(tile_x, tile_z, height)` | The position. |
| `.WithFacing(facing)` | The direction: `kUp`, `kDown`, `kLeft`, `kRight`. |
| `.WithScript(script_id)` | The script that runs when the player talks to the character. |
| `.WithMovement(movement_id)` | The movement code of the character. 0 is the default value. |
| `.HiddenWhenFlagSet(flag)` | An event flag. When it is set, the character is not there. |
| `.EnabledBy(&switch)` | A pointer to a `bool` of your product. When the `bool` is `false`, the character is not there. |
| `.AsTrainer(trainer_id, sight)` | A trainer of the game, and the tiles that it sees. See `battle::TrainerTeams` in the API reference. |

The same values are in the members of `overworld::MapCharacterRequest`:
`MapCharacter::Add()` also takes this structure.

You can add 128 characters at most, on all the maps. A map shows 32
characters at most: the characters of the game first. Use 16 different
models at most for your characters.

## Remove the characters of a map

`overworld::MapCharacter::Empty(map_id)` removes the characters of the game
from a map (64 maps at most). Call it in `SetUpHack()`, before
`MapCharacter::Add()`. Then only your characters are on this map:

```cpp
overworld::MapCharacter::Empty(MapId::kLittlerootTown);
```

## Examples in the project

| File | Script |
|---|---|
| `overlay/src/scripts.cc` | A greeter, and a complete Battle Factory with team selection. |

## What you learned

- `NativeScript::Register` links a script id to a C++ function.
- `MapCharacter::Add` and `overworld::Character` put a character with a script
  on a map.
- `script::Context` has the functions of the script: messages, items, flags...
- `script::Conversation` starts the conversation and ends it at the end of the
  function.
- A flag of the ROM hack (`SetHackFlag`) makes a gift happen one time only.

**Next:** [Tutorial 8: Add an item](08-add-an-item.md)
