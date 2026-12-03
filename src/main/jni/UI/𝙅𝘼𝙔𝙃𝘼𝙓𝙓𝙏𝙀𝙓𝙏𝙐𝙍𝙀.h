#pragma once 
#include <GLES3/gl3.h>
#include "stb_image.h"

static ImTextureID LogoTex=(ImTextureID)0;
static ImTextureID LoadTextureFromMemory(const unsigned char* data,int size) {
    int w=0,h=0,ch=0;
    unsigned char* pixels=stbi_load_from_memory(data,size,&w,&h,&ch,4);
    if(!pixels) return (ImTextureID)0;
    GLuint tex=0;
    glGenTextures(1,&tex);
    glBindTexture(GL_TEXTURE_2D,tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    stbi_image_free(pixels);
    return (ImTextureID)(intptr_t)tex;
}