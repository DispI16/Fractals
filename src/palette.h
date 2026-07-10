#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_surface.h>
#include <vector>
#include <string>
#include <sstream>
#include <iostream>

#include "implot.h"

#include <exiv2/exiv2.hpp>
#include <exiv2/tags.hpp>

#ifndef RES_PATH
#define RES_PATH "/home/disp/projects/fractals/res"
#endif

using std::vector, std::string, std::to_string, std::stringstream, std::cout;

class Palette {
public:
    SDL_Surface* palette;
    string name;
    vector<double> p_x, p_r, p_g, p_b; // Points for RGB editing
    vector<float> r_vals, g_vals, b_vals;
    bool smooth;
    bool editable = true;

    Palette(string name, int n);
    Palette(string path);
    virtual ~Palette();

    void construct_from_points();
    void set_surface();
    void insert_point(float x, float r, float g, float b);
    void delete_point(int i);
    void save();
};