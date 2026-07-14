#pragma once

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "gif.h"
#include "data.h"

#ifndef RES_PATH
#define RES_PATH "/home/disp/projects/fractals/res"
#endif

using std::string, std::vector, std::stringstream, std::ifstream, std::cout,
    std::endl;
namespace fs = std::filesystem;

struct AnimStep {
  float x_pos, y_pos;
  float cx, cy;
  float zoom;

  AnimStep(float x_pos, float y_pos, float cx, float cy, float zoom);
};

struct Animation {
  vector<AnimStep> steps;
  int anim_step = -1;
  int w, h;
  int delay;
  bool julia;
  bool init = false;
  GifWriter g;

  Animation();
  Animation(string path, int width, int height);
  virtual ~Animation();

  bool next_step(ProgramData &data);
  // void add_step(AnimStep step);
  // void remove_step(int i);
};