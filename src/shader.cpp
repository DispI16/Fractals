#include "shader.h"

#ifndef RES_PATH
#define RES_PATH "/home/disp/projects/fractals/res"
#endif

bool Type::operator<(const Type& other) const {
    // if (SS != other.SS) return SS < other.SS;
    if (julia != other.julia) return julia < other.julia;
    if (remove_banding != other.remove_banding) return remove_banding < other.remove_banding;
    return false;
}

Shader::Shader() : /*id(0),*/ name("default_name"), error(false) {}

Shader::~Shader() {
    for (auto& [_, shader] : ids) {
        glDeleteProgram(shader);
    }
}

// void Shader::init_depr(string path) {
//     int success;
//     char log[512];
//     const char* vertex_source = 
//     "#version 460\n"
//     "layout(location=0) in vec2 v_pos;\n"
//     "void main() {\n"
//     "   gl_Position = vec4(v_pos, 0.0, 1.0);\n"
//     "}";
//     unsigned int v = glCreateShader(GL_VERTEX_SHADER);
//     glShaderSource(v, 1, &vertex_source, NULL);
//     glCompileShader(v);
//     glGetShaderiv(v, GL_COMPILE_STATUS, &success);
//     if (!success) {
//         glGetShaderInfoLog(v, 512, NULL, log);
//         cout << "ERROR: Failed to compile vertex shader" << endl;
//         cout << log << endl;
//         error = true;
//     }
//     ifstream frag_file;
//     frag_file.open(path);
//     stringstream s;
//     s << frag_file.rdbuf();
//     string ss = s.str();
//     const char* fragment_source = ss.c_str();
//     unsigned int f = glCreateShader(GL_FRAGMENT_SHADER);
//     glShaderSource(f, 1, &fragment_source, NULL);
//     glCompileShader(f);
//     glGetShaderiv(f, GL_COMPILE_STATUS, &success);
//     if (!success) {
//         glGetShaderInfoLog(f, 512, NULL, log);
//         cout << "ERROR: Failed to compile fragment shader" << endl;
//         cout << log << endl;
//         error = true;
//     }
//     id = glCreateProgram();
//     glAttachShader(id, v);
//     glAttachShader(id, f);
//     glLinkProgram(id);
//     glGetProgramiv(v, GL_LINK_STATUS, &success);
//     if (!success) {
//         glGetShaderInfoLog(v, 512, NULL, log);
//         cout << "ERROR: Failed to link shader program" << endl;
//         cout << log << endl;
//         error = true;
//     }
//     glDeleteShader(v);
//     glDeleteShader(f);
// }

void Shader::init(string path) {
    int success;
    char log[512];

    const char* vertex_source = 
    "#version 460\n"
    "layout(location=0) in vec2 v_pos;\n"
    "void main() {\n"
    "   gl_Position = vec4(v_pos, 0.0, 1.0);\n"
    "}";

    unsigned int v = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(v, 1, &vertex_source, NULL);
    glCompileShader(v);

    glGetShaderiv(v, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(v, 512, NULL, log);
        cout << "ERROR: Failed to compile vertex shader" << endl;
        cout << log << endl;
        error = true;
    }

    for (const Type& t : all_types) {
        ifstream frag_file;
        stringstream s;

        // Shader begin
        frag_file.open(RES_PATH "/shader_mod/begin.frag");
        s << frag_file.rdbuf();
        frag_file.close();

        // Multisampling value
        // s << "\n#define SS " << t.SS << "\n";
        if (t.julia)
            s << "#define JULIA\n";
        if (t.remove_banding)
            s << "#define REMOVE_BANDING\n";
        
        // Fractal function
        frag_file.open(path);
        string unparsed;
        getline(frag_file, unparsed);
        s << frag_file.rdbuf();
        
        // Get name
        cout << "Unparsed string is " << unparsed << endl;
        name = unparsed.substr(3);

        frag_file.close();

        // Iter and main function
        frag_file.open(RES_PATH "/shader_mod/iter.frag");
        s << frag_file.rdbuf();
        frag_file.close();

        string ss = s.str();
        const char* fragment_source = ss.c_str();
        unsigned int f = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(f, 1, &fragment_source, NULL);
        glCompileShader(f);

        glGetShaderiv(f, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(f, 512, NULL, log);
            cout << "ERROR: Failed to compile fragment shader" << endl;
            cout << log << endl;
            error = true;
        }

        ids[t] = glCreateProgram();
        glAttachShader(ids[t], v);
        glAttachShader(ids[t], f);
        glLinkProgram(ids[t]);

        glGetProgramiv(ids[t], GL_LINK_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(v, 512, NULL, log);
            cout << "ERROR: Failed to link shader program " << path << " with arguments julia: " 
                << t.julia << " remove_banding: " << t.remove_banding << endl;
            cout << "Source code of fragment shader:\n" << fragment_source << endl;
            cout << log << endl;
            error = true;
        }
        cout << "program id is " << ids[t] << endl;
        glDeleteShader(f);
    }
    glDeleteShader(v);
}

void Shader::use(bool julia, bool remove_banding) {
    glUseProgram(ids[Type{julia, remove_banding}]);
}

void Shader::setFloat(const string& name, float a, bool julia, bool remove_banding) const {
    glUniform1f(glGetUniformLocation(ids.at({julia, remove_banding}), name.c_str()), a);
}

void Shader::setInt(const string& name, int a, bool julia, bool remove_banding) const {
    glUniform1i(glGetUniformLocation(ids.at({julia, remove_banding}), name.c_str()), a);
}

void Shader::setVec2(const string& name, float x, float y, bool julia, bool remove_banding) const {
    glUniform2f(glGetUniformLocation(ids.at({julia, remove_banding}), name.c_str()), x, y);
}