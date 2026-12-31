#pragma once

#include <windows.h>
#include <gdiplus.h>
#include <string>

namespace mei::ui {

class SakuraRenderer {
public:
    static void AddRoundedRectPath(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& rect, float radius);
    static void FillRoundedRect(Gdiplus::Graphics& g, const Gdiplus::RectF& rect, float radius, const Gdiplus::Color& color);
    static void FillRoundedGradient(Gdiplus::Graphics& g, const Gdiplus::RectF& rect, float radius,
                                    const Gdiplus::Color& topColor, const Gdiplus::Color& bottomColor,
                                    bool horizontal = false);
    static void DrawRoundedRect(Gdiplus::Graphics& g, const Gdiplus::RectF& rect, float radius,
                                const Gdiplus::Color& color, float width = 1.0f);

    static void DrawSakuraEmblem(Gdiplus::Graphics& g, float cx, float cy, float radius);
    static void DrawToggleSwitch(Gdiplus::Graphics& g, const Gdiplus::RectF& rect, bool checked);
    static void DrawFileIcon(Gdiplus::Graphics& g, float x, float y, float size, const Gdiplus::Color& color);
    static void DrawEyeOffIcon(Gdiplus::Graphics& g, float cx, float cy, float size, const Gdiplus::Color& color);
    static void DrawSelectIcon(Gdiplus::Graphics& g, float cx, float cy, float size, const Gdiplus::Color& color);
    static void DrawCenteredText(Gdiplus::Graphics& g, const std::wstring& text, const Gdiplus::RectF& rect,
                                 const Gdiplus::Font& font, const Gdiplus::Color& color);
};

} // namespace mei::ui
