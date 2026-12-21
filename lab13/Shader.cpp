#include "Shader.h"

Shader::Shader() : id(0) {}

Shader::~Shader() {
    if (id) glDeleteProgram(id);
}

void Shader::compile(const char* vertexSource, const char* fragmentSource) {
    GLuint v = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(v, 1, &vertexSource, NULL);
    glCompileShader(v);

    GLint len = 0;
    glGetShaderiv(v, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        std::vector<char> log(len);
        glGetShaderInfoLog(v, len, NULL, log.data());
        std::cout << "Vertex shader: " << log.data() << std::endl;
    }

    GLuint f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(f, 1, &fragmentSource, NULL);
    glCompileShader(f);

    glGetShaderiv(f, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        std::vector<char> log(len);
        glGetShaderInfoLog(f, len, NULL, log.data());
        std::cout << "Fragment shader: " << log.data() << std::endl;
    }

    id = glCreateProgram();
    glAttachShader(id, v);
    glAttachShader(id, f);
    glLinkProgram(id);

    GLint ok;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) std::cout << "Shader link error\n";

    glDeleteShader(v);
    glDeleteShader(f);
}

void Shader::use() const { glUseProgram(id); }

void Shader::setMat4(const char* name, const float* value) const {
    glUniformMatrix4fv(glGetUniformLocation(id, name), 1, GL_FALSE, value);
}

void Shader::setInt(const char* name, int value) const {
    glUniform1i(glGetUniformLocation(id, name), value);
}

void Shader::setFloat(const char* name, float value) const {
    glUniform1f(glGetUniformLocation(id, name), value);
}