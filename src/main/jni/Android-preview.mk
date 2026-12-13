LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE := studio_preview
LOCAL_CPPFLAGS := -std=c++17 -DIMGUI_IMPL_OPENGL_ES3 -DIMGUI_DEFINE_MATH_OPERATORS
LOCAL_CPP_FEATURES := exceptions
LOCAL_C_INCLUDES := $(LOCAL_PATH) $(LOCAL_PATH)/ImGui
LOCAL_ASFLAGS := -I$(LOCAL_PATH)/Preview
LOCAL_ADDITIONAL_DEPENDENCIES := $(LOCAL_PATH)/Preview/PixelMascot.png
LOCAL_SRC_FILES := Preview/PreviewNative.cpp Preview/PixelUI.cpp Preview/PixelMascot.S \
    ImGui/imgui.cpp ImGui/imgui_draw.cpp ImGui/imgui_tables.cpp \
    ImGui/imgui_widgets.cpp ImGui/imgui_impl_opengl3.cpp ImGui/stb_image.cpp
LOCAL_LDLIBS := -lGLESv3 -lEGL -llog
include $(BUILD_SHARED_LIBRARY)
