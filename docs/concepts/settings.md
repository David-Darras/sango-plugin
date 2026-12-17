# Settings

> In [Sango Studio](https://github.com/David-Darras/sango-studio), the page **Features** turns each feature on or off and sets its values. The studio writes them in `sdmc:/sango-studio/features.ini`, and the plugin reads this file. The plugin is vanilla by default: a feature that you do not turn on does nothing.

A **setting** is a variable of a feature that changes how the feature works.
Your product sets it in its entry point. The player can also change it in the
menu.

A value that the player changes in the menu is not saved: it returns to its
default value at each start of the game. The values of the file `features.ini`
(written by Sango Studio) are read at each start. The look of the menu is the
only thing that the menu saves (`menu.ini`).

## Where the settings are

Each feature with settings has a `...Settings` structure. The feature inherits it:

```cpp
// lib/include/pokemon/patch/shiny.h
struct ShinySettings {
  bool is_enabled = false;
  f32 percent = 100.0f / 4096.0f;
};

struct Shiny : public ShinySettings {
  MAKE_SINGLETON(Shiny)
  // The rest of the feature: hooks, callbacks...
};
```

The `...Settings` structure contains only the values. The callbacks and the
work data of the feature are in the feature itself.

## Use a setting

In your product, set a setting like a normal variable:

```cpp
pokemon::Shiny::GetInstance().is_enabled = true;
pokemon::Shiny::GetInstance().percent = 6.25f;
```

In a menu page, give the setting to `app.Add`:

```cpp
app.Add("Shiny Chance (%)", pokemon::Shiny::GetInstance().percent);
```

## Add settings to a feature

1. Make a structure `MyFeatureSettings` with default values.
2. Add `static_assert(std::is_standard_layout<MyFeatureSettings>::value, "...")`.
3. Make the feature inherit `MyFeatureSettings`.

Keep the `...Settings` structures simple (numbers, booleans, enum classes,
no pointers): a future version of the plugin can then save them to a file.
