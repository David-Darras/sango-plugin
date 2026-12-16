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
 * @file h3d_model.h
 * @brief A 3D model of the game (H3D format).
 */

#pragma once

#include "common.h"
#include "renderer/address.h"
namespace renderer {
/// The values of the texture combiner stages of the GPU.
namespace TevCombine {
/// The operation of a combiner stage. A, B and C are the three sources.
enum Combine : u8 {
  REPLACE = 0, ///< A
  MODULATE = 1, ///< A * B
  ADD = 2, ///< A + B
  ADD_SIGNED = 3, ///< A + B - 0.5
  INTERPOLATE = 4, ///< A * C + B * (1 - C)
  SUBTRACT = 5, ///< A - B
  DOT3_RGB = 6, ///< dot(A, B), copied to R, G and B.
  DOT3_RGBA = 7, ///< dot(A, B), copied to R, G, B and A.
  MULTIPLY_ADD = 8, ///< A * B + C
  ADD_MULTIPLY = 9 ///< (A + B) * C
};

enum Source : u8 {
  PRIMARY_COLOR = 0,
  FRAGMENT_PRIMARY_COLOR = 1,
  FRAGMENT_SECONDARY_COLOR = 2,
  TEXTURE0 = 3, TEXTURE1 = 4, TEXTURE2 = 5, TEXTURE3 = 6,
  PREVIOUS_BUFFER = 13,
  CONSTANT = 14, PREVIOUS = 15
};

enum OperandRgb : u8 {
  COLOR = 0, ONE_MINUS_COLOR = 1, ALPHA = 2, ONE_MINUS_ALPHA = 3,
  RED = 4, ONE_MINUS_RED = 5,
  GREEN = 8, ONE_MINUS_GREEN = 9,
  BLUE = 12, ONE_MINUS_BLUE = 13
};

enum Scale : u8 { SCALE_1 = 0, SCALE_2 = 1, SCALE_4 = 2 };

enum BlendMode : u8 { BLEND_OFF = 0, BLEND_ON = 1 };

enum BlendFactor : u8 {
  FACTOR_ZERO = 0, FACTOR_ONE = 1,
  FACTOR_SRC_COLOR = 2, FACTOR_ONE_MINUS_SRC_COLOR = 3,
  FACTOR_DST_COLOR = 4, FACTOR_ONE_MINUS_DST_COLOR = 5,
  FACTOR_SRC_ALPHA = 6, FACTOR_ONE_MINUS_SRC_ALPHA = 7,
  FACTOR_DST_ALPHA = 8, FACTOR_ONE_MINUS_DST_ALPHA = 9
};

enum BlendEquation : u8 { EQUATION_ADD = 0, EQUATION_SUBTRACT = 1 };
} // namespace TevCombine

using namespace TevCombine;

/// A 3D model of the game. The functions change its meshes and its materials.
struct H3dModel {
  uptr vtable;

  INLINE void SetMeshVisible(u8 index, bool is_visible) {
    return core::GameFunction<void(H3dModel*, u8, bool)>::Call(
        address::kH3dModelSetMeshVisible, this, index, is_visible);
  }

  INLINE s32 GetMaterialCount() {
    return core::GameFunction<s32(H3dModel*)>::Call(
        address::kH3dModelGetMaterialCount, this);
  }

#ifdef GAME_ORAS
  /// Returns the light set of a material. -1: the model has none.
  INLINE s32 GetLightSet(s32 mat) {
    return core::GameFunction<s32(H3dModel*, s32)>::Call(
        address::kH3dModelGetMaterialLightSet, this, mat);
  }

  INLINE void SetLightSet(s32 mat, s32 light_set) {
    core::GameFunction<void(H3dModel*, s32, s32)>::Call(
        address::kH3dModelSetMaterialLightSet, this, mat, light_set);
  }
#endif

  INLINE void SetCombineRgb(s32 mat, s32 step, s32 combine) {
    return core::GameFunction<void(H3dModel*, s32, s32, s32)>::Call(
        address::kH3dModelSetCombinerCombineRgb, this, mat, step, combine);
  }

  INLINE void SetScaleRgb(s32 mat, s32 step, s32 scale) {
    return core::GameFunction<void(H3dModel*, s32, s32, s32)>::Call(
        address::kH3dModelSetCombinerScaleRgb, this, mat, step, scale);
  }

  INLINE void SetSourceRgb(s32 mat, s32 step, s32 no, s32 source) {
    return core::GameFunction<void(H3dModel*, s32, s32, s32, s32)>::Call(
        address::kH3dModelSetCombinerSourceRgb, this, mat, step, no, source);
  }

  INLINE void SetOperandRgb(s32 mat, s32 step, s32 no, s32 ope) {
    return core::GameFunction<void(H3dModel*, s32, s32, s32, s32)>::Call(
        address::kH3dModelSetCombinerOperandRgb, this, mat, step, no, ope);
  }

  INLINE void SetCombinerConstantSlot(s32 mat, s32 step, s32 no) {
    return core::GameFunction<void(H3dModel*, s32, s32, s32)>::Call(
        address::kH3dModelSetCombinerConstant, this, mat, step, no);
  }

  INLINE void SetColorConstant(s32 mat, s32 no, const Color& c) {
    return core::GameFunction<void(H3dModel*, s32, s32, const Color&)>::Call(
        address::kH3dModelSetColorConstant, this, mat, no, c);
  }

  INLINE void SetCombineAlpha(s32 mat, s32 step, s32 combine) {
    return core::GameFunction<void(H3dModel*, s32, s32, s32)>::Call(
        address::kH3dModelSetCombinerCombineAlpha, this, mat, step, combine);
  }

  INLINE void SetSourceAlpha(s32 mat, s32 step, s32 no, s32 source) {
    return core::GameFunction<void(H3dModel*, s32, s32, s32, s32)>::Call(
        address::kH3dModelSetCombinerSourceAlpha, this, mat, step, no, source);
  }

  INLINE void SetOperandAlpha(s32 mat, s32 step, s32 no, s32 ope) {
    return core::GameFunction<void(H3dModel*, s32, s32, s32, s32)>::Call(
        address::kH3dModelSetCombinerOperandAlpha, this, mat, step, no, ope);
  }

  INLINE void SetTranslucencyKind(s32 mat, s32 kind) {
    return core::GameFunction<void(H3dModel*, s32, s32)>::Call(
        address::kH3dModelSetTranslucencyKind, this, mat, kind);
  }

  INLINE void SetBufferInputRgb(s32 mat, s32 step, u8 value) {
    return core::GameFunction<void(H3dModel*, s32, s32, u8)>::Call(
        address::kH3dModelSetBufferInputRgb, this, mat, step, value);
  }

  INLINE void SetBufferInputAlpha(s32 mat, s32 step, u8 value) {
    return core::GameFunction<void(H3dModel*, s32, s32, u8)>::Call(
        address::kH3dModelSetBufferInputAlpha, this, mat, step, value);
  }

  INLINE void SetBlendMode(s32 mat, s32 mode) {
    return core::GameFunction<void(H3dModel*, s32, s32)>::Call(
        address::kH3dModelSetBlendMode, this, mat, mode);
  }

  INLINE void SetBlendFuncSourceRgb(s32 mat, s32 factor) {
    return core::GameFunction<void(H3dModel*, s32, s32)>::Call(
        address::kH3dModelSetBlendFuncSourceRgb, this, mat, factor);
  }

  INLINE void SetBlendFuncDestRgb(s32 mat, s32 factor) {
    return core::GameFunction<void(H3dModel*, s32, s32)>::Call(
        address::kH3dModelSetBlendFuncDestRgb, this, mat, factor);
  }

  INLINE void SetBlendEquationRgb(s32 mat, s32 equation) {
    return core::GameFunction<void(H3dModel*, s32, s32)>::Call(
        address::kH3dModelSetBlendEquationRgb, this, mat, equation);
  }

  INLINE void SetAlphaTestEnable(s32 mat, bool enable) {
    return core::GameFunction<void(H3dModel*, s32, bool)>::Call(
        address::kH3dModelSetAlphaTestEnable, this, mat, enable);
  }

  void ConfigureStage(s32 step, s32 combine,
                      s32 src0, s32 op0,
                      s32 src1 = -1, s32 op1 = 0,
                      s32 scale = SCALE_1,
                      s32 src2 = -1, s32 op2 = 0) {
    s32 matCnt = this->GetMaterialCount();
    for (s32 i = 0; i < matCnt; ++i) {
      this->SetCombineRgb(i, step, combine);
      this->SetSourceRgb(i, step, 0, src0);
      this->SetOperandRgb(i, step, 0, op0);
      if (src1 != -1) {
        this->SetSourceRgb(i, step, 1, src1);
        this->SetOperandRgb(i, step, 1, op1);
      }
      if (src2 != -1) {
        this->SetSourceRgb(i, step, 2, src2);
        this->SetOperandRgb(i, step, 2, op2);
      }
      this->SetScaleRgb(i, step, scale);
    }
  }

  void SetConstant(s32 step, s32 no, u8 r, u8 g, u8 b, u8 a = 255) {
    s32 matCnt = this->GetMaterialCount();
    Color c{r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f};
    for (s32 i = 0; i < matCnt; ++i) {
      this->SetColorConstant(i, no, c);
      this->SetCombinerConstantSlot(i, step, no);
    }
  }

  void ConfigureAlphaStage(s32 step, s32 combine,
                           s32 src0, s32 op0 = 0,
                           s32 src1 = -1, s32 op1 = 0,
                           s32 src2 = -1, s32 op2 = 0) {
    s32 matCnt = this->GetMaterialCount();
    for (s32 i = 0; i < matCnt; ++i) {
      this->SetCombineAlpha(i, step, combine);
      this->SetSourceAlpha(i, step, 0, src0);
      this->SetOperandAlpha(i, step, 0, op0);
      if (src1 != -1) {
        this->SetSourceAlpha(i, step, 1, src1);
        this->SetOperandAlpha(i, step, 1, op1);
      }
      if (src2 != -1) {
        this->SetSourceAlpha(i, step, 2, src2);
        this->SetOperandAlpha(i, step, 2, op2);
      }
    }
  }

  void EnableAlphaBlend() {
    s32 matCnt = this->GetMaterialCount();
    for (s32 i = 0; i < matCnt; ++i) {
      this->SetBlendMode(i, BLEND_ON);
      this->SetBlendEquationRgb(i, EQUATION_ADD);
      this->SetBlendFuncSourceRgb(i, FACTOR_SRC_ALPHA);
      this->SetBlendFuncDestRgb(i, FACTOR_ONE_MINUS_SRC_ALPHA);
      this->SetTranslucencyKind(i, 1);
      this->SetAlphaTestEnable(i, false);
    }
  }

  INLINE void ApplyPitchBlack() {
    this->ConfigureStage(5, SUBTRACT, PREVIOUS, COLOR, PREVIOUS, COLOR,
                         SCALE_1);
  }

  INLINE void ApplyAllWhite(const Color& white) {
    this->SetFilterColor(5, white);
    this->ConfigureStage(5, REPLACE, CONSTANT, COLOR);
  }

  INLINE void ApplyInvert() {
    this->ConfigureStage(5, REPLACE, PREVIOUS, ONE_MINUS_COLOR);
  }

  INLINE void ApplyDarken() {
    this->ConfigureStage(5, MODULATE, PREVIOUS, COLOR, PREVIOUS, COLOR,
                         SCALE_1);
  }

  INLINE void ApplyOverexposed() {
    this->ConfigureStage(5, ADD, PREVIOUS, COLOR, PREVIOUS, COLOR, SCALE_1);
  }

  /**
   * @brief Writes the channels (a, b, c) in place of (R, G, B). A channel is
   *        0 (red), 1 (green) or 2 (blue).
   *
   * Two stages: the stage 4 chooses the channels `a` and `b` for the first two
   * colors, the stage 5 takes the channel `c` from the combiner buffer, that
   * keeps the color before the stage 4. `is_inverted` writes 1 - channel.
   */
  void ApplyChannels(u32 a, u32 b, u32 c, bool is_inverted, const Color& red,
                     const Color& yellow) {
    static const s32 kOperand[3] = {RED, GREEN, BLUE};
    static const s32 kInvertedOperand[3] = {ONE_MINUS_RED, ONE_MINUS_GREEN,
                                            ONE_MINUS_BLUE};
    const s32* operand = is_inverted ? kInvertedOperand : kOperand;
    // The buffer takes the color that comes into the stage 4.
    const s32 material_count = this->GetMaterialCount();
    for (s32 i = 0; i < material_count; ++i) this->SetBufferInputRgb(i, 4, 1);
    // First color: a. Second color: b. The third color is not used yet.
    this->SetFilterColor(4, red, 0);
    this->ConfigureStage(4, INTERPOLATE, PREVIOUS, operand[a], PREVIOUS,
                         operand[b], SCALE_1, CONSTANT, COLOR);
    // The third color: c, from the buffer.
    this->SetFilterColor(5, yellow, 1);
    this->ConfigureStage(5, INTERPOLATE, PREVIOUS, COLOR, PREVIOUS_BUFFER,
                         operand[c], SCALE_1, CONSTANT, COLOR);
  }

  /// Black and white. Two stages: the stage 4 gives 0.5 + color / 2, then the
  /// stage 5 makes the sum of the colors with the weights of the eye.
  void ApplyGrayscale(const Color& half, const Color& weights) {
    this->SetFilterColor(4, half, 0);
    this->ConfigureStage(4, MULTIPLY_ADD, PREVIOUS, COLOR, CONSTANT, COLOR,
                         SCALE_1, CONSTANT, COLOR);
    this->SetFilterColor(5, weights, 1);
    this->ConfigureStage(5, DOT3_RGB, PREVIOUS, COLOR, CONSTANT, COLOR);
  }

  /// The colors of the textures, multiplied by a color. It needs no shader of
  /// the Pokémon models: it works on all the models.
  INLINE void ApplyTint(const Color& color) {
    this->SetFilterColor(5, color);
    this->ConfigureStage(5, MODULATE, PREVIOUS, COLOR, CONSTANT, COLOR,
                         SCALE_1);
  }

  INLINE void ApplySepia(const Color& brown) { this->ApplyTint(brown); }

  /// Only the light of the scene (the color of the vertices), without the
  /// textures.
  INLINE void ApplyLightOnly() {
    this->ConfigureStage(5, REPLACE, FRAGMENT_PRIMARY_COLOR, COLOR);
  }

  /// Only the shiny parts.
  INLINE void ApplySpecularOnly() {
    this->ConfigureStage(5, REPLACE, FRAGMENT_SECONDARY_COLOR, COLOR);
  }

  INLINE void ApplyRimLight() {
    this->ConfigureStage(5, MODULATE,
                         FRAGMENT_SECONDARY_COLOR, BLUE,
                         FRAGMENT_SECONDARY_COLOR, BLUE, SCALE_1);
  }

  /// The color constants that hold the colors of a filter: the color `n` of a
  /// filter is in the constant kFilterConstant - n. The game writes the color
  /// constants of its models again during a battle: ModelFilter keeps these.
  static constexpr s32 kFilterConstant = 4;
  static constexpr s32 kFilterColorCount = 3;

  /// Gives a color of a filter to a combiner stage.
  void SetFilterColor(s32 step, const Color& color, s32 n = 0) {
    s32 matCnt = this->GetMaterialCount();
    for (s32 i = 0; i < matCnt; ++i) {
      this->SetColorConstant(i, kFilterConstant - n, color);
      this->SetCombinerConstantSlot(i, step, kFilterConstant - n);
    }
  }

  /// Turns on the gloss of the game: no cartoon shade, and the vertex program
  /// computes a light on the shape, added by the stage 5. Only for a model of
  /// the Pokémon shader, as the two functions below.
  void EnableGloss() {
    core::GameFunction<void(H3dModel*)>::Call(
        address::kH3dPokemonShaderModelEnableGloss, this);
  }

  /// Turns on the light of the edges: the vertex program writes it in the
  /// alpha of the vertex color.
  void EnableEdgeLight() {
    // The switches of the vertex program: 4 for the edges, 6 for the light.
    s32 matCnt = this->GetMaterialCount();
    for (s32 i = 0; i < matCnt; ++i) {
      for (s32 flag = 4; flag <= 6; flag += 2) {
        core::GameFunction<void(H3dModel*, s32, s32, s32)>::Call(
            address::kH3dPokemonShaderModelSetShaderSwitch, this, i, flag, 1);
      }
    }
  }

  /// How narrow (power) and how strong (scale) the light of the edges and the
  /// gloss are.
  void SetShine(f32 edge_power, f32 edge_scale, f32 gloss_power,
                f32 gloss_scale) {
    const f32 light[4] = {edge_power, edge_scale, gloss_power, gloss_scale};
    core::GameFunction<void(H3dModel*, const f32*)>::Call(
        address::kH3dPokemonShaderModelSetGlossStrength, this, light);
  }

  /// A balloon, as the targets of Super Training: the colors in blue, no
  /// cartoon shade and a glossy light on the shape.
  void ApplyBalloon(const Color& color) {
    this->EnableGloss();
    this->SetShine(1.0f, 1.0f, 25.0f, 2.0f);
    this->SetFilterColor(4, color);
    this->ConfigureStage(4, MODULATE, PREVIOUS, COLOR, CONSTANT, COLOR,
                         SCALE_2);
  }

  /// A hologram: the colors in the color of the filter, added to the scene, and
  /// the edges brighter. The alpha of the color is how much the body shows.
  void ApplyHologram(const Color& color) {
    this->EnableEdgeLight();
    this->SetShine(2.0f, 1.2f, 1.0f, 0.0f);
    this->EnableAlphaBlend();
    s32 matCnt = this->GetMaterialCount();
    for (s32 i = 0; i < matCnt; ++i) {
      this->SetBlendFuncDestRgb(i, FACTOR_ONE);
    }
    this->SetFilterColor(4, color);
    this->ConfigureStage(4, MULTIPLY_ADD, PREVIOUS, GREEN, CONSTANT, COLOR,
                         SCALE_1, PRIMARY_COLOR, ALPHA);
    this->ConfigureAlphaStage(4, ADD, CONSTANT, 0, PRIMARY_COLOR, 0);
  }

  /// A mirror metal in the color of the filter. The textures only stay as a
  /// strong contrast; the shine comes from the edges and from a sharp gloss.
  void ApplyMetal(const Color& color) {
    this->EnableGloss();
    this->EnableEdgeLight();
    this->SetShine(3.0f, 1.0f, 30.0f, 2.0f);
    this->ConfigureStage(3, MODULATE, PREVIOUS, GREEN, PREVIOUS, GREEN,
                         SCALE_2);
    this->SetFilterColor(4, color);
    this->ConfigureStage(4, ADD_MULTIPLY, PREVIOUS, COLOR, PRIMARY_COLOR, ALPHA,
                         SCALE_1, CONSTANT, COLOR);
  }

  /// A black body with edges of light in the color of the filter.
  void ApplyNeon(const Color& color) {
    this->EnableEdgeLight();
    this->SetShine(2.0f, 1.0f, 1.0f, 0.0f);
    this->SetFilterColor(4, color);
    this->ConfigureStage(4, MODULATE, PRIMARY_COLOR, ALPHA, CONSTANT, COLOR,
                         SCALE_2);
  }

  /// A glossy body in the color of the filter, that changes with the time.
  void ApplyRainbow(const Color& color) { this->ApplyBalloon(color); }

  /// A foil card: the edges take the first color, the lit middle the second.
  void ApplyFoil(const Color& edges, const Color& middle) {
    this->EnableGloss();
    this->EnableEdgeLight();
    this->SetShine(1.5f, 1.2f, 4.0f, 1.0f);
    this->SetFilterColor(3, edges, 0);
    this->ConfigureStage(3, INTERPOLATE, CONSTANT, COLOR, PREVIOUS, COLOR,
                         SCALE_1, PRIMARY_COLOR, ALPHA);
    this->SetFilterColor(4, middle, 1);
    this->ConfigureStage(4, INTERPOLATE, CONSTANT, COLOR, PREVIOUS, COLOR,
                         SCALE_1, PRIMARY_COLOR, BLUE);
  }

  /// The colors of the game, plus a light of the color of the filter around.
  void ApplyAura(const Color& color) {
    this->EnableEdgeLight();
    this->SetShine(2.0f, 1.8f, 1.0f, 0.0f);
    this->SetFilterColor(4, color);
    this->ConfigureStage(4, MULTIPLY_ADD, CONSTANT, COLOR, PRIMARY_COLOR, ALPHA,
                         SCALE_1, PREVIOUS, COLOR);
  }

  /// A dark body: what is dark in the textures, and the edges, glow in the
  /// color of the filter.
  void ApplyLava(const Color& color) {
    this->EnableGloss();
    this->EnableEdgeLight();
    this->SetShine(2.0f, 1.0f, 1.0f, 0.0f);
    this->ConfigureStage(3, MODULATE, PREVIOUS, ONE_MINUS_GREEN, PREVIOUS,
                         ONE_MINUS_GREEN);
    this->SetFilterColor(4, color);
    this->ConfigureStage(4, ADD_MULTIPLY, PREVIOUS, COLOR, PRIMARY_COLOR, ALPHA,
                         SCALE_2, CONSTANT, COLOR);
    this->ConfigureStage(5, REPLACE, PREVIOUS, COLOR);
  }

  /// Heat: the light of the textures goes from `cold` to `warm`, and the lit
  /// middle is `hot`.
  void ApplyThermal(const Color& cold, const Color& warm, const Color& hot) {
    this->EnableGloss();
    this->SetShine(1.0f, 0.0f, 3.0f, 1.0f);
    // The buffer keeps the light that comes into the stage 3.
    s32 matCnt = this->GetMaterialCount();
    for (s32 i = 0; i < matCnt; ++i) {
      this->SetBufferInputRgb(i, 3, 1);
      this->SetBufferInputRgb(i, 4, 0);
    }
    this->ConfigureStage(2, REPLACE, PREVIOUS, GREEN);
    this->SetFilterColor(3, cold, 0);
    this->ConfigureStage(3, REPLACE, CONSTANT, COLOR);
    this->SetFilterColor(4, warm, 1);
    this->ConfigureStage(4, INTERPOLATE, CONSTANT, COLOR, PREVIOUS, COLOR,
                         SCALE_1, PREVIOUS_BUFFER, COLOR);
    this->SetFilterColor(5, hot, 2);
    this->ConfigureStage(5, INTERPOLATE, CONSTANT, COLOR, PREVIOUS, COLOR,
                         SCALE_1, PRIMARY_COLOR, BLUE);
  }

  /// A night sky: the body in `night`, the edges in `edges`, and sparks of
  /// white where the gloss is: `spark` is its strength.
  void ApplyGalaxy(const Color& night, const Color& edges, f32 spark) {
    this->EnableGloss();
    this->EnableEdgeLight();
    this->SetShine(2.0f, 1.3f, 60.0f, spark);
    this->SetFilterColor(3, night, 0);
    this->ConfigureStage(3, MODULATE, PREVIOUS, GREEN, CONSTANT, COLOR);
    this->SetFilterColor(4, edges, 1);
    this->ConfigureStage(4, INTERPOLATE, CONSTANT, COLOR, PREVIOUS, COLOR,
                         SCALE_1, PRIMARY_COLOR, ALPHA);
  }

  /// The body in a first color, the edges in a second one. ModelFilter gives
  /// each material its own colors.
  void ApplyDisco(const Color& body, const Color& edges) {
    this->EnableEdgeLight();
    this->SetShine(1.5f, 1.2f, 1.0f, 0.0f);
    this->SetFilterColor(3, body, 0);
    this->ConfigureStage(3, MODULATE, PREVIOUS, COLOR, CONSTANT, COLOR,
                         SCALE_2);
    this->SetFilterColor(4, edges, 1);
    this->ConfigureStage(4, INTERPOLATE, CONSTANT, COLOR, PREVIOUS, COLOR,
                         SCALE_1, PRIMARY_COLOR, ALPHA);
  }

  /// A dark body in the color `body`, with a light of the color `aura` around.
  /// `power` makes the light narrower or wider.
  void ApplyShadow(const Color& body, const Color& aura, f32 power) {
    this->EnableEdgeLight();
    this->SetShine(power, 1.6f, 1.0f, 0.0f);
    this->SetFilterColor(3, body, 0);
    this->ConfigureStage(3, MODULATE, PREVIOUS, COLOR, CONSTANT, COLOR);
    this->SetFilterColor(4, aura, 1);
    this->ConfigureStage(4, MULTIPLY_ADD, CONSTANT, COLOR, PRIMARY_COLOR, ALPHA,
                         SCALE_1, PREVIOUS, COLOR);
  }

  /// Ice: the colors turn to `ice` (its alpha says how much), the edges are
  /// white and the gloss is strong.
  void ApplyFrozen(const Color& ice, const Color& frost) {
    this->EnableGloss();
    this->EnableEdgeLight();
    this->SetShine(2.5f, 1.2f, 35.0f, 2.0f);
    this->SetFilterColor(3, ice, 0);
    this->ConfigureStage(3, INTERPOLATE, CONSTANT, COLOR, PREVIOUS, COLOR,
                         SCALE_1, CONSTANT, ALPHA);
    this->SetFilterColor(4, frost, 1);
    this->ConfigureStage(4, MULTIPLY_ADD, CONSTANT, COLOR, PRIMARY_COLOR, ALPHA,
                         SCALE_1, PREVIOUS, COLOR);
  }

  /// Stone: the shades of the textures, lifted by `lift`, in the color
  /// `stone`.
  void ApplyStatue(const Color& lift, const Color& stone) {
    this->EnableGloss();
    this->SetShine(1.0f, 0.0f, 8.0f, 0.5f);
    this->SetFilterColor(3, lift, 0);
    this->ConfigureStage(3, ADD, PREVIOUS, GREEN, CONSTANT, COLOR);
    this->SetFilterColor(4, stone, 1);
    this->ConfigureStage(4, MODULATE, PREVIOUS, COLOR, CONSTANT, COLOR);
  }

  /// Only the edges show: the alpha of the color says how much.
  void ApplyGhostly(const Color& color) {
    this->EnableEdgeLight();
    this->SetShine(1.2f, 1.4f, 1.0f, 0.0f);
    this->EnableAlphaBlend();
    this->SetFilterColor(4, color);
    this->ConfigureStage(4, MODULATE, PREVIOUS, COLOR, CONSTANT, COLOR,
                         SCALE_2);
    this->ConfigureAlphaStage(4, MODULATE, PRIMARY_COLOR, 0, CONSTANT, 0);
  }

  /// Black, with what is light in the textures and the edges in the color.
  void ApplyMatrix(const Color& color) {
    this->EnableEdgeLight();
    this->SetShine(1.5f, 1.2f, 1.0f, 0.0f);
    this->ConfigureStage(3, MODULATE, PREVIOUS, GREEN, PREVIOUS, GREEN,
                         SCALE_1);
    this->SetFilterColor(4, color);
    this->ConfigureStage(4, ADD_MULTIPLY, PREVIOUS, COLOR, PRIMARY_COLOR, ALPHA,
                         SCALE_2, CONSTANT, COLOR);
  }

  /// Black and white: `threshold` is taken from the light of the textures, and
  /// the rest made four times stronger. The edges are white.
  void ApplyManga(const Color& threshold) {
    this->EnableEdgeLight();
    this->SetShine(2.5f, 1.5f, 1.0f, 0.0f);
    this->SetFilterColor(3, threshold);
    this->ConfigureStage(3, SUBTRACT, PREVIOUS, GREEN, CONSTANT, COLOR,
                         SCALE_4);
    this->ConfigureStage(4, ADD, PREVIOUS, COLOR, PRIMARY_COLOR, ALPHA);
  }

  /// The model is half transparent: the alpha of the color is how much it
  /// shows.
  void ApplyGhost(const Color& color) {
    this->EnableAlphaBlend();
    this->SetFilterColor(5, color);
    this->ConfigureAlphaStage(5, MODULATE, PREVIOUS, 0, CONSTANT, 0);
  }

};

} // namespace renderer
