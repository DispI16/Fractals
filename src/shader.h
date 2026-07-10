#pragma once

#include <GL/glew.h>
#include <SDL3/SDL_opengl.h>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <vector>

using std::string, std::cout, std::endl, std::ifstream, std::stringstream, std::map, std::pair, std::vector;

struct Type {
  // int SS;
  bool julia;
  bool remove_banding;

  bool operator<(const Type& other) const;
};

// const vector<Type> all_types{Type{1, false, false},
//                              Type{1, false, true},
//                              Type{1, true, false},
//                              Type{1, true, true},
//                              Type{2, false, false},
//                              Type{2, false, true},
//                              Type{2, true, false},
//                              Type{2, true, true},
//                              Type{4, false, false},
//                              Type{4, false, true},
//                              Type{4, true, false},
//                              Type{4, true, true},
//                              Type{9, false, false},
//                              Type{9, false, true},
//                              Type{9, true, false},
//                              Type{9, true, true},};

const vector<Type> all_types{Type{false, false},
                             Type{false, true},
                             Type{true, false},
                             Type{true, true}};

class Shader {
  public: 
    map<Type, unsigned int> ids;
    string name;
    bool error;

    Shader();
    void init_depr(string path); // Deprecated
    void init(string path);
    virtual ~Shader();
    void use(bool julia, bool remove_banding);

    void setFloat(const string& name, float a, bool julia, bool remove_banding) const;
    void setInt(const string& name, int a, bool julia, bool remove_banding) const;
    void setVec2(const string& name, float x, float y, bool julia, bool remove_banding) const;
};