#pragma once

#include <windows.h>
#include <gdiplus.h>

namespace mei::ui {

namespace Theme {
    inline const Gdiplus::Color WindowBgTop(255, 255, 244, 248);      // #FFF4F8
    inline const Gdiplus::Color WindowBgBottom(255, 255, 232, 241);   // #FFE8F1
    inline const Gdiplus::Color TitleBarBg(255, 255, 248, 251);       // #FFF8FB
    inline const Gdiplus::Color Divider(255, 242, 212, 224);          // #F2D4E0

    inline const Gdiplus::Color InputBg(255, 255, 246, 249);          // #FFF6F9
    inline const Gdiplus::Color InputBorder(255, 228, 198, 210);      // #E4C6D2
    inline const Gdiplus::Color InputBorderFocus(255, 255, 102, 163); // #FF66A3

    inline const Gdiplus::Color TextPrimary(255, 46, 26, 35);         // #2E1A23
    inline const Gdiplus::Color TextMuted(255, 141, 110, 123);        // #8D6E7B
    inline const Gdiplus::Color TextWhite(255, 255, 255, 255);

    inline const Gdiplus::Color AccentStart(255, 255, 82, 152);       // #FF5298
    inline const Gdiplus::Color AccentEnd(255, 255, 134, 182);        // #FF86B6
    inline const Gdiplus::Color AccentHoverStart(255, 255, 64, 140);
    inline const Gdiplus::Color AccentHoverEnd(255, 255, 118, 172);

    inline const Gdiplus::Color SecondaryStart(255, 255, 170, 204);   // #FFAACC
    inline const Gdiplus::Color SecondaryEnd(255, 242, 136, 178);     // #F288B2
    inline const Gdiplus::Color SecondaryHoverStart(255, 255, 154, 194);
    inline const Gdiplus::Color SecondaryHoverEnd(255, 236, 120, 168);

    inline const Gdiplus::Color ToggleOff(255, 225, 198, 209);        // #E1C6D1
    inline const Gdiplus::Color CaptionHover(255, 252, 226, 237);
    inline const Gdiplus::Color CloseHover(255, 255, 92, 138);

    constexpr int WindowWidth = 460;
    constexpr int WindowHeight = 340;
    constexpr int TitleBarHeight = 46;
} // namespace Theme

} // namespace mei::ui
