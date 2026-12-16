/*
 * Copyright (C) 2026  David Darras
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

/**
 * @file page_renderer.cc
 * @brief The menu pages of the Renderer family.
 */

#include "renderer/patch/lighting.h"
#include "renderer/patch/model_filter.h"
#include "core/patch/game_speed.h"
#include "ui/main_application.h"
#include "ui/performance_overlay.h"
#include "ui/page/page_common.h"
#include "ui/page/pages.h"
#include "ui/free_camera_application.h"
#include "ui/screenshot_mode.h"

namespace ui {
namespace {
// The color filters of the Pokemon in battle.
const char* FILTERS[] = {
    "RGB",
    "GRB",
    "BGR",
    "RBG",
    "GBR",
    "BRG",
    "Inverted RGB",
    "Inverted GRB",
    "Inverted BGR",
    "Darker",
    "Brighter",
    "All Black",
    "All White",
    "Gray",
    "Sepia",
    "Light Only",
    "Specular Only",
    "Rim Light",
    "Ghost",
    "Balloon",  "Hologram", "Chrome",  "Gold",  "Neon",
    "Rainbow",  "Foil",     "Aura",    "Lava",  "Thermal", "Galaxy",
    "Disco",   "Shadow",   "Electric", "Frozen", "Statue", "Ghostly",
    "Matrix",  "Manga",
};
} // namespace

void LoadOutlinesPage(MainApplication& app, void* args) {
  auto& ctx = renderer::Lighting::GetInstance();
  app.Add("No Outlines", ctx.no_outline)
     .Add("Outline Scale", ctx.outline_scale)
     .WithFactor(0.1f)
     .WithDescription("The width of the outlines in battle. 0: the width "
                      "of the game. The overworld keeps its width.")
     .Add("Use Outline Color", ctx.use_outline_color)
     .Add("Outline Color", LoadColorPage, &ctx.outline_color);
}

void LoadAmbientLightPage(MainApplication& app, void* args) {
  auto& ctx = renderer::Lighting::GetInstance();
  app.Add("Use Ambient Light", ctx.use_ambient_light)
     .Add("Ambient Light Color", LoadColorPage, &ctx.ambient_color);
}

void LoadDiffuseLightPage(MainApplication& app, void* args) {
  auto& ctx = renderer::Lighting::GetInstance();
  app.Add("Use Diffuse Light", ctx.use_diffuse_light)
     .Add("Diffuse Light Color", LoadColorPage, &ctx.diffuse_color);
}
void LoadScreenshotPage(MainApplication& app, void* args) {
  auto& mode = ScreenshotMode::GetInstance();

  app.AddSection("Options")
     .Add("Hide The Game Menus", mode.hide_game_ui)
     .Add("Hide The Overlays", mode.hide_overlays)
     .Add("Freeze The Game", mode.freeze_game)
     .AddSection("Start")
     .Add("Start The Screenshot Mode", [](void*) { ScreenshotMode::Start(); })
     .WithDescription("Closes the menu. Use the free camera or walk mode "
                      "(L + R) as usual. The menu button stops the mode and "
                      "opens the menu again.")
     .Add("Start With The Free Camera", [](void*) {
       ScreenshotMode::Start();
       FreeCameraApplication::Open();
     })
     .WithDescription("The same, and the free camera starts at once. The "
                      "Start button leaves the camera, and the mode goes "
                      "on.");
}

void LoadFiltersPage(MainApplication& app, void* args) {
  auto& ctx = renderer::ModelFilter::GetInstance();
  app.Add("Pokemon", ctx.filter)
     .WithArray(FILTERS, SIZE(FILTERS))
     .WithDescription("In battle and in the menus.")
     .Add("Trainers", ctx.trainer_filter)
     .WithArray(FILTERS, SIZE(FILTERS))
     .WithDescription("In battle. The filters with a shine or edges only "
                      "change the colors here.")
     .Add("Environment", ctx.environment_filter)
     .WithArray(FILTERS, SIZE(FILTERS))
     .WithDescription("In battle: the ground, the sky and the platforms. The "
                      "filters with a shine or edges only change the colors "
                      "here.")
     .Add("Map", ctx.map_filter)
     .WithArray(FILTERS, SIZE(FILTERS))
     .WithDescription("In the overworld: the map, the buildings and the "
                      "characters. The filters with a shine or edges only "
                      "change the colors here.");
}

static const c8* kFrameRateNames[] = {"Default", "30 FPS", "60 FPS"};

// The page Graphics: the frame rate first, then the look of the 3D scenes.
void LoadGraphicsPage(MainApplication& app, void* args) {
  app.AddSection("Speed")
     .Add("Show FPS", PerformanceOverlay::GetInstance().is_enabled)
     .Add("Frame Rate", core::GameSpeed::GetInstance().frame_rate)
     .WithArray(kFrameRateNames, SIZE(kFrameRateNames))
     .WithDescription("Game: the engine chooses (30 frames in the field). "
         "60 FPS is smoother, but some animations and scripts run too fast.")
     .AddSection("Look")
     .Add("Filters", LoadFiltersPage)
     .Add("Outlines", LoadOutlinesPage)
     .Add("Ambient Light", LoadAmbientLightPage)
     .Add("Diffuse Light", LoadDiffuseLightPage)
     .AddSection("Screen")
     .Add("Screenshot", LoadScreenshotPage);
}
} // namespace ui