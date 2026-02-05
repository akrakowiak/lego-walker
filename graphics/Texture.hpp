// graphics/Texture.hpp
#pragma once
#include <glad/glad.h>

class Texture {
public:
    GLuint ID;
    Texture(const char* path);
    ~Texture();
    void Bind(unsigned int slot = 0) const;
};