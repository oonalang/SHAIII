#pragma once
#include "UiAssets.h"
#include "../ImGui/FrostedGlass.h"
namespace ui_assets {
struct Texture {
#ifndef CLAY_CPU_PREVIEW
    EGLContext context = EGL_NO_CONTEXT;
    GLuint id = 0;
#endif
    std::shared_ptr<const Pixels> pixels;
    ImTextureID Get(const std::shared_ptr<const Pixels>& image) {
#ifndef CLAY_CPU_PREVIEW
        const auto current = eglGetCurrentContext();
        if (current==EGL_NO_CONTEXT || !image || image->width<=0 || image->height<=0 ||
            image->rgba.size()!=static_cast<std::size_t>(image->width*image->height*4)) return nullptr;
        if(context!=current) {context=current;id=0;pixels.reset();}
        if(pixels!=image || !id) {
            clay::SavedGl saved;
            GLint alignment,rowLength,skipRows,skipPixels;
            glGetIntegerv(GL_UNPACK_ALIGNMENT,&alignment);glGetIntegerv(GL_UNPACK_ROW_LENGTH,&rowLength);
            glGetIntegerv(GL_UNPACK_SKIP_ROWS,&skipRows);glGetIntegerv(GL_UNPACK_SKIP_PIXELS,&skipPixels);
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
            glPixelStorei(GL_UNPACK_ROW_LENGTH,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
            if(!id) glGenTextures(1,&id);
            glBindTexture(GL_TEXTURE_2D,id);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,image->width,image->height,0,GL_RGBA,GL_UNSIGNED_BYTE,image->rgba.data());
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glPixelStorei(GL_UNPACK_ALIGNMENT,alignment);glPixelStorei(GL_UNPACK_ROW_LENGTH,rowLength);
            glPixelStorei(GL_UNPACK_SKIP_ROWS,skipRows);glPixelStorei(GL_UNPACK_SKIP_PIXELS,skipPixels);
            pixels=image;
        }
        return reinterpret_cast<ImTextureID>(static_cast<intptr_t>(id));
#else
        (void)image;return nullptr;
#endif
    }
};
inline bool DrawImage(ImDrawList* draw,Texture& texture,const std::shared_ptr<const Pixels>& image,
                      ImVec2 lo,ImVec2 hi,float radius,double elapsed) {
    auto id=texture.Get(image);if(!id) return false;
    const auto frame=FrameAt(*image,elapsed);
    const float x=float(frame%image->columns*image->frameSize),y=float(frame/image->columns*image->frameSize);
    draw->AddImageRounded(id,lo,hi,{(x+.5f)/image->width,(y+.5f)/image->height},
        {(x+image->frameSize-.5f)/image->width,(y+image->frameSize-.5f)/image->height},IM_COL32_WHITE,radius);
    return true;
}
inline bool DrawLogo(ImDrawList* draw,ImVec2 lo,ImVec2 hi,float radius) {
    static Texture video,logo;
    auto data=Read();
    return DrawImage(draw,video,data->video,lo,hi,radius,ImGui::GetTime()) ||
           DrawImage(draw,logo,data->logo,lo,hi,radius,0);
}
inline bool DrawBrandLogo(ImDrawList* draw,ImVec2 lo,ImVec2 hi,float radius) {
    static Texture logo;return DrawImage(draw,logo,Read()->brandLogo,lo,hi,radius,0);
}
}
