#include "palette.h"
#include "implot.h"
#include <SDL3/SDL_surface.h>

#ifndef RES_PATH
#define RES_PATH "/home/disp/projects/fractals/res"
#endif

float lerp(ImPlotPoint p1, ImPlotPoint p2, int x) {
    float t = (x - p1.x) / (p2.x - p1.x);
    return p1.y + (p2.y - p1.y) * t;
}

float quadr(ImPlotPoint p1, ImPlotPoint p2, int x) {
    float t = (p1.x - x) / (p2.x - p1.x);
    float u = 1 - t;
    ImPlotPoint p3((p1.x + p2.x) / 2, p1.y), p4((p1.x + p2.x) / 2, p2.y);
    float w1 = u * u * u;
    float w3 = 3 * u * u * t;
    float w4 = 3 * u * t * t;
    float w2 = t * t * t;

    return p1.y * w1 + p2.y * w2 + p3.y * w3 + p4.y * w4;
}

Palette::Palette(string name, int n) : p_r(vector<double>()), p_g(vector<double>()), p_b(vector<double>()), smooth(false),
                                       r_vals(vector<float>(100)), g_vals(vector<float>(100)), b_vals(vector<float>(100)) {
    this->name = name;
    palette = SDL_CreateSurface(100, 1, SDL_PIXELFORMAT_RGB24);
    
    p_x.emplace_back(0);
    p_x.emplace_back(99);
    p_r.emplace_back(0);
    p_r.emplace_back(255);
    p_g.emplace_back(0);
    p_g.emplace_back(255);
    p_b.emplace_back(0);
    p_b.emplace_back( 255);

    construct_from_points();
    set_surface();
}

Palette::Palette(string path) : p_r(vector<double>()), p_g(vector<double>()), p_b(vector<double>()),
                                r_vals(vector<float>(100)), g_vals(vector<float>(100)), b_vals(vector<float>(100)) {
    // Load pixel data 
    cout << "Loading pixel data\n";
    SDL_Surface* loaded = SDL_LoadPNG(path.c_str());
    palette = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGB24);
    SDL_DestroySurface(loaded);
    cout << "Pixel data loaded\n";

    // Load metadata
    cout << "Loading metadata\n";
    auto image = Exiv2::ImageFactory::open(path);
    image->readMetadata();
    auto md = image->xmpData();
    string points; // Loaded strings
    if (md.findKey(Exiv2::XmpKey("Xmp.dc.Source")) != md.end()) {
        cout << "Metadata contains correct keys\n";
        points = md["Xmp.dc.Source"].toString();
        if (md.findKey(Exiv2::XmpKey("Xmp.dc.Format")) != md.end()) {
            smooth = md["Xmp.dc.Format"].toInt64();
            cout << "Loaded smoothness\n";
        }
        if (md.findKey(Exiv2::XmpKey("Xmp.dc.Title")) != md.end()) {
            name = md["Xmp.dc.Title"].toString();
            cout << "Loaded title\n";
        }

        // TODO: finish loading palette
        // Convert string to vector<float>
        cout << "Loading points\n";
        stringstream points_stream;
        points_stream << points;

        vector<float> p_v = vector<float>();
        float x;
        while (points_stream >> x) {
            p_v.emplace_back(x);
        }   
        // Iterate over pairs of values

        for (int i = 0; i < p_v.size(); i += 4) {
            p_x.emplace_back(p_v[i]);
            p_r.emplace_back(p_v[i + 1]);
            p_g.emplace_back(p_v[i + 2]);
            p_b.emplace_back(p_v[i + 3]);
            cout << p_x.back() << " " << p_r.back() << " " << p_g.back() << " " << p_b.back() << "\n";
        }
        cout << "Points loaded\n";
        construct_from_points();
    } else {
        cout << "No metadata was found\n";
        name = path;
        editable = false;
    }
}

Palette::~Palette() {
    cout << "Deleting palette " << name << "\n";
    SDL_DestroySurface(palette);
    p_x.clear();
    p_r.clear();
    p_g.clear();
    p_b.clear();
}

void Palette::construct_from_points() {
    cout << "Generating palette\n";
    for (int i = 1; i < p_x.size(); i++) {
        if (p_x[i - 1] >= p_x[i]) {
            cout << "WARNING: points are incorrect, palette not regenerated\n";
            return;
        }
        {
        ImPlotPoint p1(p_x[i - 1], p_r[i - 1]), p2(p_x[i], p_r[i]);
        for (int j = p1.x; j < p2.x; j++) {
            if (smooth) r_vals[j] = quadr(p1, p2, j);
            else r_vals[j] = lerp(p1, p2, j);
        }
        }
        {
        ImPlotPoint p1(p_x[i - 1], p_g[i - 1]), p2(p_x[i], p_g[i]);
        for (int j = p1.x; j < p2.x; j++) {
            if (smooth) g_vals[j] = quadr(p1, p2, j);
            else g_vals[j] = lerp(p1, p2, j);
        }
        }
        {
        ImPlotPoint p1(p_x[i - 1], p_b[i - 1]), p2(p_x[i], p_b[i]);
        for (int j = p1.x; j < p2.x; j++) {
            if (smooth) b_vals[j] = quadr(p1, p2, j);
            else b_vals[j] = lerp(p1, p2, j);
        }
        }
    }
}

void Palette::set_surface() {
    cout << "Setting surface\n";
    for (int i = 0; i < 100; i++) {
        if (!SDL_WriteSurfacePixel(palette, i, 0, r_vals[i], g_vals[i], b_vals[i], 1.0)) {
            cout << "ERROR: failed to write surface pixel\n";
        }
    }
    cout << SDL_GetError();
}

void Palette::insert_point(float x, float r, float g, float b) {
    for (int i = 0; i < p_x.size(); i++) {
        if (p_x[i] < x) {
            // First point that is to the left of this one
            p_x.insert(p_x.begin() + i + 1, x);
            p_r.insert(p_r.begin() + i + 1, r);
            p_g.insert(p_g.begin() + i + 1, g);
            p_b.insert(p_b.begin() + i + 1, b);
            break;
        }
    }
}

void Palette::delete_point(int i) {
    p_x.erase(p_x.begin() + i);
    p_r.erase(p_r.begin() + i);
    p_g.erase(p_g.begin() + i);
    p_b.erase(p_b.begin() + i);
}

void Palette::save() {
    string path = (RES_PATH "/palettes/" + name + ".png");
    SDL_SavePNG(palette, path.c_str());

    cout << "Saving metadata\n";

    auto image = Exiv2::ImageFactory::open(path);
    image->readMetadata();
    auto md = image->xmpData();

    // Save points
    stringstream points;
    for (int i = 0; i < p_x.size(); i++) {
        points << p_x[i] << " " << p_r[i] << " " << p_g[i] << " " << p_b[i] << " ";
    }

    md["Xmp.dc.Source"] = points.str();
    md["Xmp.dc.Format"] = smooth;
    md["Xmp.dc.Title"] = name;

    image->setXmpData(md);
    image->writeMetadata();
}