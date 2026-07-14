#pragma once

#include "palette.h"
#include "shader.h"
#include <SDL3/SDL.h>

struct ProgramData {
  SDL_Window *window = nullptr;
  // Controls
  bool render_ui = true;
  bool up = false, down = false, left = false, right = false;
  float x_pos = 0.0, y_pos = 0.0;
  float zoom = 1.0;
  float velocity = 0.005;
  int click_mod =
      0; // 0 - move to center, 1 - drag, 2 - change constant, 3 - tie constant
  bool hold = false;
  float x_hold = 0.0, y_hold = 0.0;
  char screenshot_name[128] = "";

  // Fractal state
  float cx = 0.0, cy = 0.0;
  int max_iter = 100;

  vector<Shader> programs = vector<Shader>();
  // vector<string> program_names = vector<string>();
  int iProgram = 0; // ShaderProgram index
  bool julia = false;
  int SS = 0;
  bool remove_banding = true;

  // vector<SDL_Surface*> palettes = vector<SDL_Surface*>();
  vector<Palette> palettes = vector<Palette>();
  // vector<string> palette_names = vector<string>();
  int iPalette = 0; // Palette index
  int last_palette = -1;

  unsigned int gl_text;

  // Palette editor
  bool edit_palette = false;
  char pal_name[128] = "";
  int pal_width = 100;
  bool show_r = true, show_g = true, show_b = true;
  vector<float> x_vals;
  bool clicked[100];

  // Animation
  bool enable_anim = false;
  char anim_name[128] = "";
};
