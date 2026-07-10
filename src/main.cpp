#include <GL/glew.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_video.h>
#include <exiv2/image.hpp>
#include <exiv2/value.hpp>
#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <filesystem>

#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"

#include "implot.h"

#include "shader.h"
#include "palette.h"

#define RES_PATH "/home/disp/projects/fractals/res"

using std::cout, std::endl, std::cerr, std::stringstream;
using std::vector;
namespace fs = std::filesystem;

struct ProgramData {
    SDL_Window* window = nullptr;
    // Controls
    bool render_ui = true;
    bool up  = false, down = false, left = false, right = false;
    float x_pos = 0.0, y_pos = 0.0;
    float zoom = 1.0;
    float velocity = 0.005;
    int click_mod = 0; // 0 - move to center, 1 - drag, 2 - change constant, 3 - tie constant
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
};

struct SS {
    unsigned int fbo;
    unsigned int texture;
    int scale;
    int width;
    int height;

    SS(float level, int width, int height) {
        this->width = width * level;
        this->height = height * level;
        this->scale = level;

        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);

        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, this->width, this->height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, this->texture, 0);

        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            cerr << "ERROR: Failed to create framebuffer " << width << " " << height << endl;
        }

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    virtual ~SS() {
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &texture);
    }
};

bool load_shaders(ProgramData& data) {
    if (!data.programs.empty()) {
        cout << "Cleaning programs" << endl;
        data.programs.clear();
        // data.program_names.clear();
        data.iProgram = 0;
    }
    cout << "Loading shaders" << endl;
    for (auto& shader_file : fs::directory_iterator(RES_PATH "/shaders")) {
        cout << "Loading shader " << shader_file.path() << endl;
        data.programs.emplace_back(Shader());
        data.programs.back().init(shader_file.path());
        if (data.programs.back().error) {
            cout << "Error occured during shader compilation. Deleting shader now" << endl;
            data.programs.pop_back();
        } else {
            // data.program_names.emplace_back(data.programs.back().name);
            cout << "Loaded shader for fractal " << data.programs.back().name << endl;
        }
    }

    return !data.programs.empty();
}

bool load_palettes(ProgramData& data) {
    if (!data.palettes.empty()) {
        cout << "Cleaning palettes" << endl;
        data.palettes.clear();
        data.iPalette = 0;
        data.last_palette = -1;
        data.edit_palette = false;
    }
    cout << "Loading palettes" << endl;
    SDL_Surface* s;
    for (auto& palette_file : fs::directory_iterator(RES_PATH "/palettes")) {
        cout << "Loading palette " << palette_file.path() << endl;
        data.palettes.emplace_back(palette_file.path().c_str());
    }
    cout << "Palettes loaded" << endl;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, s->w, s->h, 0, GL_RGB, GL_UNSIGNED_BYTE, s->pixels);
    return !data.palettes.empty();
}

void load_screenshot(ProgramData& data) {
    string path = data.screenshot_name;
    if (!fs::exists(path)) {
        path = RES_PATH "/screenshots/" + path;
        if (!fs::exists(path)) {
            cout << "ERROR: File " << data.screenshot_name <<" does not exist" << endl;
            return;
        }
    }
    cout << "Loading screenshot " << path << endl;
    auto image = Exiv2::ImageFactory::open(path);
    image->readMetadata();
    auto md = image->xmpData();

    // Get data
    stringstream d;
    d << md["Xmp.dc.Date"].toString();

    d >> data.x_pos;
    d >> data.y_pos;
    d >> data.cx;
    d >> data.cy;
    d >> data.zoom;
    d >> data.max_iter;
    d >> data.julia;

    // Set fractal type and palette if possible
    string type = md["Xmp.dc.Format"].toString();
    string palette_name = md["Xmp.dc.Title"].toString();

    for (int i = 0; i < data.programs.size(); i++) {
        if (data.programs[i].name == type) {
            data.iProgram = i;
            cout << "Found matching fractal type" << endl;
            break;
        }
    }

    for (int i = 0; i < data.palettes.size(); i++) {
        if (data.palettes[i].name == palette_name) {
            data.iPalette = i;
            cout << "Found matching palette" << endl;
            break;
        }
    }
    cout << "Loaded screenshot " << path << endl;
}

void save_screenshot(ProgramData& data) {
    string path = data.screenshot_name;
    cout << "Saving screenshot " << path << endl;

    // Save surface to png
    int width, height;
    if (!SDL_GetWindowSizeInPixels(data.window, &width, &height)) {
        cout << "ERROR: Failed to get window pixel size\n" <<  SDL_GetError();
    }
    int channels = 4; // RGBA
    int pitch = width * channels;
    std::vector<Uint8> rawPixels(pitch * height);

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rawPixels.data());

    std::vector<Uint8> flippedPixels(pitch * height);
    for (int y = 0; y < height; ++y) {
        Uint8* srcRow = &rawPixels[(height - 1 - y) * pitch];
        Uint8* dstRow = &flippedPixels[y * pitch];
        SDL_memcpy(dstRow, srcRow, pitch);
    }

    SDL_Surface* surface = SDL_CreateSurfaceFrom(
        width, 
        height, 
        SDL_PIXELFORMAT_RGBA32, 
        flippedPixels.data(), 
        pitch
    );

    if (!surface) {
        SDL_Log("Failed to create SDL surface: %s", SDL_GetError());
    }

    SDL_SavePNG(surface, path.c_str());

    SDL_DestroySurface(surface);

    // Add metadata
    auto image = Exiv2::ImageFactory::open(path);
    auto md = image->xmpData();

    md["Xmp.dc.Date"] = to_string(data.x_pos)+ " " +
                                to_string(data.y_pos) + " " +
                                to_string(data.cx) + " " +
                                to_string(data.cy) + " " +
                                to_string(data.zoom) + " " +
                                to_string(data.max_iter) + " " +
                                to_string(data.julia);

    md["Xmp.dc.Format"] = data.programs[data.iProgram].name;
    md["Xmp.dc.Title"] = data.palettes[data.iPalette].name;

    image->setXmpData(md);
    image->writeMetadata();
    cout << "Saved screenshot " << path << endl;
}

void handle_input(SDL_Event e, ProgramData& data) {
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        if (ImGui::GetIO().WantCaptureMouse || e.button.button != SDL_BUTTON_LEFT) {
            return;
        }
        if (data.click_mod == 0) {
            // Center on click
            int w, h;
            SDL_GetWindowSize(SDL_GetWindowFromID(e.window.windowID), &w, &h);
            data.x_pos += (e.button.x - w / 2.0) * data.zoom / 1920.0;
            data.y_pos -= (e.button.y - h / 2.0) * data.zoom / 1920.0;
        } else if (data.click_mod == 1) {
            // Hold
            // Pass
        } else if (data.click_mod == 2) {
            // Change constant position
            int w, h;
            SDL_GetWindowSize(SDL_GetWindowFromID(e.window.windowID), &w, &h);
            data.cx = data.x_pos + (e.button.x - w / 2.0) * data.zoom / 1920.0;
            data.cy = data.y_pos - (e.button.y - h / 2.0) * data.zoom / 1920.0;
        } else if (data.click_mod == 3) {
            data.click_mod = 2;
        }
    } else if (e.type == SDL_EVENT_KEY_DOWN) {
        switch (e.key.key) {
            case SDLK_UP:
                data.up = true;
                break;
            case SDLK_DOWN:
                data.down = true;
                break;
            case SDLK_LEFT:
                data.left = true;
                break;
            case SDLK_RIGHT:
                data.right = true;
                break;
        //     case SDLK_KP_PLUS:
        //     case SDLK_Z:
        //         data.zoom *= 0.9;
        //         break;
        //     case SDLK_KP_MINUS:
        //     case SDLK_X:
        //         data.zoom *= 1.11111111111;
        //         break;
            case SDLK_SPACE:
                data.render_ui = !data.render_ui;
                break;
        //     case SDLK_J:
        //         data.julia = !data.julia;
        //         if (data.julia) {
        //             int w, h;
        //             SDL_GetWindowSize(SDL_GetWindowFromID(e.window.windowID), &w, &h);
        //             data.cx = data.x_pos + (e.button.x - w / 2.0) * data.zoom / 1920.0;
        //             data.cy = data.y_pos - (e.button.y - h / 2.0) * data.zoom / 1920.0;
        //         } else {
        //             data.cx = 0;
        //             data.cy = 0;
        //         }
        //         break;
        //     case SDLK_Q:
        //         data.click_mod = 0;
        //         break;
        //     case SDLK_W:
        //         data.click_mod = 1;
        //         break;
        //     case SDLK_E:
        //         data.click_mod = 2;
        //         break;
        //     case SDLK_R:
        //         data.click_mod = 3;
        //         break;
            default: break;
        }
    } else if (e.type == SDL_EVENT_KEY_UP) {
        switch (e.key.key) {
            case SDLK_UP:
            case SDLK_W:
                data.up = false;
                break;
            case SDLK_DOWN:
            case SDLK_S:
                data.down = false;
                break;
            case SDLK_LEFT:
            case SDLK_A:
                data.left = false;
                break;
            case SDLK_RIGHT:
            case SDLK_D:
                data.right = false;
                break;
            default: break;
        }
    }
}

void imgui(ProgramData& data) {
    ImGui::Begin("Settings");

    ImGui::InputFloat("x", &data.x_pos, 0, 0, "%.7f");
    ImGui::InputFloat("y", &data.y_pos, 0, 0, "%.7f");
    ImGui::InputFloat("cx", &data.cx, 0, 0, "%.7f");
    ImGui::InputFloat("cy", &data.cy, 0, 0, "%.7f");
    
    ImGui::SliderFloat("Movement velocity", &data.velocity, 0.001f, 0.1f, "%.3f");
    ImGui::SliderFloat("Zoom", &data.zoom, 0.000001, 5.0, "%.8f", ImGuiSliderFlags_Logarithmic);
    ImGui::RadioButton("Move center to clicked position", &data.click_mod, 0);
    ImGui::RadioButton("Swipe on click", &data.click_mod, 1);
    ImGui::RadioButton("Move constant on click", &data.click_mod, 2);
    ImGui::RadioButton("Tie constant to mouse", &data.click_mod, 3);
    
    ImGui::Text("Fractal settings");

    ImGui::InputInt("Depth", &data.max_iter);

    if (ImGui::TreeNode("Fractal types")) {
        int i = 0;
        for (auto& p : data.programs) {
            ImGui::RadioButton(p.name.c_str(), &data.iProgram, i);
            i++;
        }
        ImGui::TreePop();
    }

    ImGui::Checkbox("Julia", &data.julia);
    ImGui::Checkbox("Remove banding", &data.remove_banding);
    if (ImGui::TreeNode("Supersampling")) {
        ImGui::RadioButton("1", &data.SS, 0);
        // ImGui::RadioButton("2", &data.SS, 2);
        ImGui::RadioButton("2.25", &data.SS, 1);
        ImGui::RadioButton("4", &data.SS, 2);
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("Palettes")) {
        int i = 0;
        for (auto& p : data.palettes) {
            ImGui::RadioButton(p.name.c_str(), &data.iPalette, i++);
            if (!p.editable) continue;
            ImGui::SameLine();
            if (ImGui::Button("Edit")) {
                data.iPalette = i - 1;
                cout << "Set palette" << data.iPalette << endl;
                data.edit_palette = true;
            }
        }
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("Create new palette")) {
        ImGui::InputText("Name", data.pal_name, 128);

        if (ImGui::Button("Create")) {
            data.palettes.emplace_back(data.pal_name, 1);
        }
        ImGui::TreePop();
    }


    if (ImGui::Button("Reload fractal types")) {
        load_shaders(data);
    }

    if (ImGui::Button("Reload palettes")) {
        load_palettes(data);
    }

    if (ImGui::TreeNode("Screenshots")) {
        ImGui::InputText("Path to screenshot:", data.screenshot_name, 128);
        if (ImGui::Button("Load screenshot")) {
            load_screenshot(data);
        }
        if (ImGui::Button("Save screenshot")) {
            save_screenshot(data);
        }
        ImGui::TreePop();
    }

    if (ImGui::Button("Reset C")) {
        data.cx = 0;
        data.cy = 0;
    }

    ImGui::Text("Press `Space` to toggle UI");
    ImGui::End();
}

void palette_edit(ProgramData& data) {
    ImGui::Begin("Palette editor");
    Palette& p = data.palettes[data.iPalette];
    ImPlotSpec spec;
    spec.Offset = 0;
    spec.Stride = sizeof(float);

    ImGui::Text("Ctrl + click to insert new points");
    ImGui::Text("Shift + click to delete points. First and last point cannot be deleted");

    // ImPlotAxisFlags flags;
    if (ImPlot::BeginPlot("R")) {
        ImPlot::SetupAxes("X", "R");
        ImPlot::SetupAxisLimitsConstraints(ImAxis_X1, -1, 101);
        ImPlot::SetupAxisLimitsConstraints(ImAxis_Y1, -1, 256);
        ImPlot::SetupAxisZoomConstraints(ImAxis_X1, 102, 102);
        ImPlot::SetupAxisZoomConstraints(ImAxis_Y1, 257, 257);
        for (int i = 0; i < p.p_x.size(); i++) {
            ImPlot::DragPoint(i, &p.p_x[i], &p.p_r[i], ImVec4(p.p_r[i] / 255, p.p_g[i] / 255, p.p_b[i] / 255, 1.0),
                              4, 0, &data.clicked[i]);
            if (p.p_x[i] < 0) p.p_x[i] = 0;
            if (p.p_x[i] > 100) p.p_x[i] = 100;
            if (p.p_r[i] < 0) p.p_r[i] = 0;
            if (p.p_r[i] > 255) p.p_r[i] = 255;

            if (ImPlot::IsPlotHovered() && ImGui::GetIO().KeyShift && data.clicked[i]) {
                if (i == 0 || i == p.p_x.size() - 1) continue;
                p.delete_point(i);
                i--;
            }
        }

        if (ImPlot::IsPlotHovered() && ImGui::IsMouseClicked(0) && ImGui::GetIO().KeyCtrl) {
            ImPlotPoint pt = ImPlot::GetPlotMousePos();
            p.insert_point(pt.x, pt.y, 0, 0);
        } 

        ImPlot::PlotLine("Rl", data.x_vals.data(), p.r_vals.data(), data.x_vals.size(), spec);
        ImPlot::EndPlot();   
    }

    if (ImPlot::BeginPlot("G")) {
        ImPlot::SetupAxes("X", "G");
        ImPlot::SetupAxisLimitsConstraints(ImAxis_X1, -1, 101);
        ImPlot::SetupAxisLimitsConstraints(ImAxis_Y1, -1, 256);
        ImPlot::SetupAxisZoomConstraints(ImAxis_X1, 102, 102);
        ImPlot::SetupAxisZoomConstraints(ImAxis_Y1, 257, 257);
        for (int i = 0; i < p.p_x.size(); i++) {
            ImPlot::DragPoint(i + 1000, &p.p_x[i], &p.p_g[i], ImVec4(p.p_r[i] / 255, p.p_g[i] / 255, p.p_b[i] / 255, 1.0),
                            4, 0, &data.clicked[i]);

            if (p.p_x[i] < 0) p.p_x[i] = 0;
            if (p.p_x[i] > 100) p.p_x[i] = 100;
            if (p.p_g[i] < 0) p.p_g[i] = 0;
            if (p.p_g[i] > 255) p.p_g[i] = 255;

            if (ImPlot::IsPlotHovered() && ImGui::GetIO().KeyShift && data.clicked[i]) {
                if (i == 0 || i == p.p_x.size() - 1) continue;
                p.delete_point(i);
                i--;
            }
        }

        if (ImPlot::IsPlotHovered() && ImGui::IsMouseClicked(0) && ImGui::GetIO().KeyCtrl) {
            ImPlotPoint pt = ImPlot::GetPlotMousePos();
            p.insert_point(pt.x, 0, pt.y, 0);
        }

        ImPlot::PlotLine("Gl", data.x_vals.data(), p.g_vals.data(), data.x_vals.size(), spec);
        ImPlot::EndPlot();   
    }

    if (ImPlot::BeginPlot("B")) {
        ImPlot::SetupAxes("X", "B");
        ImPlot::SetupAxisLimitsConstraints(ImAxis_X1, -1, 101);
        ImPlot::SetupAxisLimitsConstraints(ImAxis_Y1, -1, 256);
        ImPlot::SetupAxisZoomConstraints(ImAxis_X1, 102, 102);
        ImPlot::SetupAxisZoomConstraints(ImAxis_Y1, 257, 257);
        for (int i = 0; i < p.p_x.size(); i++) {
            ImPlot::DragPoint(i + 2000, &p.p_x[i], &p.p_b[i], ImVec4(p.p_r[i] / 255, p.p_g[i] / 255, p.p_b[i] / 255, 1.0),
                            4, 0, &data.clicked[i]);

            if (p.p_x[i] < 0) p.p_x[i] = 0;
            if (p.p_x[i] > 100) p.p_x[i] = 100;
            if (p.p_b[i] < 0) p.p_b[i] = 0;
            if (p.p_b[i] > 255) p.p_b[i] = 255;

            if (ImPlot::IsPlotHovered() && ImGui::GetIO().KeyShift && data.clicked[i]) {
                if (i == 0 || i == p.p_x.size() - 1) continue;
                p.delete_point(i);
                i--;
            }
        }

        if (ImPlot::IsPlotHovered() && ImGui::IsMouseClicked(0) && ImGui::GetIO().KeyCtrl) {
            ImPlotPoint pt = ImPlot::GetPlotMousePos();
            p.insert_point(pt.x, 0, 0, pt.y);
        }

        ImPlot::PlotLine("Bl", data.x_vals.data(), p.b_vals.data(), data.x_vals.size(), spec);
        ImPlot::EndPlot();   
    }

    p.p_x[0] = 0;
    p.p_x.back() = 100;
    
    glBindTexture(GL_TEXTURE_2D, data.gl_text);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, data.palettes[data.iPalette].palette->w, 
        data.palettes[data.iPalette].palette->h, 0, 
        GL_RGB, GL_UNSIGNED_BYTE, data.palettes[data.iPalette].palette->pixels);
    ImGui::Image((ImTextureID)(intptr_t)data.gl_text, ImVec2(200, 
        10));

    if (ImGui::Button("Regenerate palette")) {
        data.palettes[data.iPalette].construct_from_points();
    }

    if (ImGui::Button("Update surface")) {
        data.palettes[data.iPalette].set_surface();
    }

    if (ImGui::Button("Save palette")) {
        data.palettes[data.iPalette].save();
    }
    ImGui::End();
}

void handle_logic(ProgramData& data) {
    if (data.up && !data.down) {
        data.y_pos += data.velocity * data.zoom;
    } else if (!data.up && data.down) {
        data.y_pos -= data.velocity * data.zoom;
    }
    if (data.right && !data.left) {
        data.x_pos += data.velocity * data.zoom;
    } else if (!data.right && data.left) {
        data.x_pos -= data.velocity * data.zoom;
    }
    if (data.last_palette != data.iPalette) {
        cout << "Setting palette " << data.iPalette << " Max size " << data.palettes.size() << endl;
        glBindTexture(GL_TEXTURE_2D, data.gl_text);
        data.last_palette = data.iPalette;
        // TODO: Change
        // data.curr_palette = data.palettes[data.iPalette];
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 
            data.palettes[data.iPalette].palette->w, data.palettes[data.iPalette].palette->h, 
            0, GL_RGB, GL_UNSIGNED_BYTE, data.palettes[data.iPalette].palette->pixels);
        cout << "Set palette" << endl;
    }
    if (data.click_mod == 3) {
        int w = 1920, h = 1200;
        float x, y;
        SDL_GetMouseState(&x, &y);
        data.cx = data.x_pos + (x - w / 2.0) * data.zoom / 1920.0;
        data.cy = data.y_pos - (y - h / 2.0) * data.zoom / 1920.0;
    }
}

int main(int argc, char* argv[]) {
    // SDL initialization
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        cerr << "ERROR: Failed to init SDL_VIDEO!" << endl;
        SDL_Quit();
        return -1;
    }
    
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    
    // Window creation
    SDL_Window* window = SDL_CreateWindow("Test", 800, 600, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);
    if (window == nullptr) {
        cerr << "ERROR: Failed to create window!" << endl;
        SDL_Quit();
        return -1;
    }

    SDL_GLContext context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, context);
    SDL_GL_SetSwapInterval(1);

    glewInit();

    SDL_ShowWindow(window);

    // ImGui setup
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();
    
    // Enable keyboard navigation
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    // io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    
    ImGui::StyleColorsDark();
    
    ImGui_ImplSDL3_InitForOpenGL(window, context);
    ImGui_ImplOpenGL3_Init("#version 460");
    
    static ProgramData data;
    data.window = window;
    data.programs.reserve(256);
    data.palettes.reserve(256);
    
    glGenTextures(1, &data.gl_text);
    glBindTexture(GL_TEXTURE_2D, data.gl_text);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    if (!load_shaders(data)) {
        cerr << "ERROR: No shaders found in the folder! Exiting now" << endl;
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }
    cout << "Loaded shaders" << endl;
    
    if (!load_palettes(data)) {
        cerr << "ERROR: No palettes found in the folder!" << endl;
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }
    cout << "Loaded palettes" << endl;
    
    // Rectangle to apply the shader
    float vertices[] = {
        -1, -1,
        -1, 1,
        1, 1,
        1, 1,
        1, -1,
        -1, -1
    };
    
    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // FBO for supersampling
    vector<SS> fbos;
    fbos.reserve(3);
    for (int i = 2; i < 5; i++) {
        fbos.emplace_back(((float)i / 2), 1920, 1200);
    }
    cout << "Starting mainloop" << endl;

    for (int i = 0; i < 100; i++) {
        data.x_vals.emplace_back(i);
        data.clicked[i] = false;
    }
        
    // Mainloop
    SDL_Event e;
    bool quit = false;
    while (!quit) {
        // Event handling
        while (SDL_PollEvent(&e)) {
            ImGui_ImplSDL3_ProcessEvent(&e);
            if (e.type == SDL_EVENT_QUIT) {
                quit = true;
                continue;
            }
            handle_input(e, data);
        }

        // Imgui processing
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        if (data.render_ui) {
            imgui(data);
            if (data.edit_palette) {
                palette_edit(data);
            }
        }

        // cout << "Rendered imgui" << endl;

        // Logic
        handle_logic(data);
        // cout << "Handled logic" << endl;

        // Rendering
        const auto& fbo = fbos[data.SS];
        glBindFramebuffer(GL_FRAMEBUFFER, fbo.fbo);
        glViewport(0, 0, fbo.width, fbo.height);
        glClearColor(0.0, 0.0, 0.0, 1.0);
        glClear(GL_COLOR_BUFFER_BIT);
        
        data.programs[data.iProgram].use(data.julia, data.remove_banding);
        data.programs[data.iProgram].setFloat("zoom", data.zoom, data.julia, data.remove_banding);
        data.programs[data.iProgram].setInt("max_iter", data.max_iter, data.julia, data.remove_banding);
        // TODO: Change offset to use zeroed position
        data.programs[data.iProgram].setVec2("C", data.cx, data.cy, data.julia, data.remove_banding);
        data.programs[data.iProgram].setVec2("offset", data.x_pos, data.y_pos, data.julia, data.remove_banding);
        
        glBindTexture(GL_TEXTURE_2D, data.gl_text);
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo.fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glViewport(0, 0, 1920,1200);
        glBlitFramebuffer(0, 0, fbo.width, fbo.height,
                          0, 0, 1920,1200, GL_COLOR_BUFFER_BIT, GL_LINEAR);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
        // cout << "Rendered" << endl;
    }

    // Cleanup

    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}