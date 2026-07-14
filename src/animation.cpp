#include "animation.h"

AnimStep::AnimStep(float x_pos, float y_pos, float cx, float cy, float zoom)
    : x_pos(x_pos), y_pos(y_pos), cx(cx), cy(cy), zoom(zoom) {}

Animation::Animation() {}
Animation::~Animation() { steps.clear(); }

Animation::Animation(string path, int width, int height)
    : steps(), w(width), h(height) {
  if (!fs::exists(path)) {
    path = RES_PATH "/anim/" + path;
    if (!fs::exists(path)) {
      cout << "ERROR: File does not exist!" << endl;
    }
  }
  ifstream file;
  file.open(path);
  if (!file.is_open()) {
    cout << "ERROR: Failed to open file " << path << endl;
    return;
  }

  file >> delay >> julia;
  GifBegin(&g, (path + "_anim.gif").c_str(), width, height, delay);

  float x_pos, y_pos, cx, cy, zoom;
  while (file >> x_pos >> y_pos >> cx >> cy >> zoom) {
    steps.emplace_back(x_pos, y_pos, cx, cy, zoom);
  }

  file.close();
  init = true;
}

bool Animation::next_step(ProgramData &data) {
  // Next step
  anim_step++;
  if (anim_step == steps.size()) {
    GifEnd(&g);
    anim_step = -1;
    return true;
  }

  data.x_pos = steps[anim_step].x_pos;
  data.y_pos = steps[anim_step].y_pos;
  data.cx = steps[anim_step].cx;
  data.cy = steps[anim_step].cy;
  data.zoom = steps[anim_step].zoom;

  int pitch = w * 4;
  std::vector<Uint8> rawPixels(pitch * h);

  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadBuffer(GL_BACK);
  glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rawPixels.data());

  std::vector<Uint8> flippedPixels(pitch * h);
  for (int y = 0; y < h; ++y) {
    Uint8 *srcRow = &rawPixels[(h - 1 - y) * pitch];
    Uint8 *dstRow = &flippedPixels[y * pitch];
    SDL_memcpy(dstRow, srcRow, pitch);
  }

  GifWriteFrame(&g, flippedPixels.data(), w, h, delay);

  return false;
}