#include "ui/SakuraRenderer.hpp"
#include "ui/Theme.hpp"

#include <cmath>

namespace mei::ui {

namespace {
constexpr float kPi = 3.14159265358979323846f;
}

void SakuraRenderer::AddRoundedRectPath(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& rect, float radius) {
    const float d = radius * 2.0f;
    path.Reset();
    path.AddArc(rect.X, rect.Y, d, d, 180.0f, 90.0f);
    path.AddArc(rect.X + rect.Width - d, rect.Y, d, d, 270.0f, 90.0f);
    path.AddArc(rect.X + rect.Width - d, rect.Y + rect.Height - d, d, d, 0.0f, 90.0f);
    path.AddArc(rect.X, rect.Y + rect.Height - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

void SakuraRenderer::FillRoundedRect(Gdiplus::Graphics& g, const Gdiplus::RectF& rect, float radius, const Gdiplus::Color& color) {
    Gdiplus::GraphicsPath path;
    AddRoundedRectPath(path, rect, radius);
    Gdiplus::SolidBrush brush(color);
    g.FillPath(&brush, &path);
}

void SakuraRenderer::FillRoundedGradient(Gdiplus::Graphics& g, const Gdiplus::RectF& rect, float radius,
                                           const Gdiplus::Color& startColor, const Gdiplus::Color& endColor,
                                           bool horizontal) {
    Gdiplus::GraphicsPath path;
    AddRoundedRectPath(path, rect, radius);
    const Gdiplus::LinearGradientMode mode = horizontal
        ? Gdiplus::LinearGradientModeHorizontal
        : Gdiplus::LinearGradientModeVertical;
    Gdiplus::LinearGradientBrush brush(rect, startColor, endColor, mode);
    g.FillPath(&brush, &path);
}

void SakuraRenderer::DrawRoundedRect(Gdiplus::Graphics& g, const Gdiplus::RectF& rect, float radius,
                                       const Gdiplus::Color& color, float width) {
    Gdiplus::GraphicsPath path;
    AddRoundedRectPath(path, rect, radius);
    Gdiplus::Pen pen(color, width);
    g.DrawPath(&pen, &path);
}

void SakuraRenderer::DrawSakuraEmblem(Gdiplus::Graphics& g, float cx, float cy, float radius) {
    // Soft pastel sakura badge background
    const Gdiplus::RectF badgeRect(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    FillRoundedGradient(g, badgeRect, radius, Gdiplus::Color(255, 255, 224, 236), Gdiplus::Color(255, 255, 194, 218));
    DrawRoundedRect(g, badgeRect, radius, Gdiplus::Color(255, 255, 150, 192), 1.0f);

    // 5 minimalist sakura petals
    const float petalDist = radius * 0.42f;
    const float petalW = radius * 0.36f;
    const float petalH = radius * 0.56f;

    Gdiplus::SolidBrush petalBrush(Gdiplus::Color(255, 255, 92, 156));
    Gdiplus::SolidBrush innerPetalBrush(Gdiplus::Color(255, 255, 140, 186));

    for (int i = 0; i < 5; ++i) {
        const float angleDeg = -90.0f + i * 72.0f;
        const float angleRad = angleDeg * kPi / 180.0f;
        const float px = cx + std::cos(angleRad) * petalDist;
        const float py = cy + std::sin(angleRad) * petalDist;

        Gdiplus::GraphicsState state = g.Save();
        g.TranslateTransform(px, py);
        g.RotateTransform(angleDeg + 90.0f);

        Gdiplus::GraphicsPath petal;
        petal.AddEllipse(-petalW * 0.5f, -petalH * 0.5f, petalW, petalH);
        g.FillPath(&petalBrush, &petal);

        Gdiplus::GraphicsPath inner;
        inner.AddEllipse(-petalW * 0.25f, -petalH * 0.3f, petalW * 0.5f, petalH * 0.55f);
        g.FillPath(&innerPetalBrush, &inner);

        g.Restore(state);
    }

    // Minimalist center pistil
    const float centerR = radius * 0.16f;
    Gdiplus::SolidBrush centerBrush(Gdiplus::Color(255, 255, 245, 249));
    g.FillEllipse(&centerBrush, cx - centerR, cy - centerR, centerR * 2.0f, centerR * 2.0f);
}

void SakuraRenderer::DrawToggleSwitch(Gdiplus::Graphics& g, const Gdiplus::RectF& rect, bool checked) {
    const float radius = rect.Height * 0.5f;
    if (checked) {
        FillRoundedGradient(g, rect, radius, Theme::AccentStart, Theme::AccentEnd, true);
    } else {
        FillRoundedRect(g, rect, radius, Theme::ToggleOff);
    }

    const float pad = 2.5f;
    const float knobSize = rect.Height - pad * 2.0f;
    const float knobX = checked ? (rect.X + rect.Width - knobSize - pad) : (rect.X + pad);
    const float knobY = rect.Y + pad;

    Gdiplus::SolidBrush shadowBrush(Gdiplus::Color(35, 90, 20, 50));
    g.FillEllipse(&shadowBrush, knobX, knobY + 1.0f, knobSize, knobSize);

    Gdiplus::SolidBrush knobBrush(Theme::TextWhite);
    g.FillEllipse(&knobBrush, knobX, knobY, knobSize, knobSize);
}

void SakuraRenderer::DrawFileIcon(Gdiplus::Graphics& g, float x, float y, float size, const Gdiplus::Color& color) {
    Gdiplus::Pen pen(color, 1.4f);
    pen.SetLineJoin(Gdiplus::LineJoinRound);

    const float w = size * 0.78f;
    const float h = size;
    const float fold = size * 0.26f;

    Gdiplus::PointF pts[5] = {
        { x, y },
        { x + w - fold, y },
        { x + w, y + fold },
        { x + w, y + h },
        { x, y + h }
    };
    g.DrawPolygon(&pen, pts, 5);
    g.DrawLine(&pen, x + w - fold, y, x + w - fold, y + fold);
    g.DrawLine(&pen, x + w - fold, y + fold, x + w, y + fold);
}

void SakuraRenderer::DrawEyeOffIcon(Gdiplus::Graphics& g, float cx, float cy, float size, const Gdiplus::Color& color) {
    Gdiplus::Pen pen(color, 1.5f);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);

    const float rx = size * 0.55f;
    const float ry = size * 0.34f;
    g.DrawArc(&pen, cx - rx, cy - ry, rx * 2.0f, ry * 2.0f, 195.0f, 150.0f);
    g.DrawArc(&pen, cx - rx, cy - ry, rx * 2.0f, ry * 2.0f, 15.0f, 150.0f);
    g.DrawEllipse(&pen, cx - size * 0.14f, cy - size * 0.14f, size * 0.28f, size * 0.28f);
    g.DrawLine(&pen, cx - size * 0.45f, cy - size * 0.38f, cx + size * 0.45f, cy + size * 0.38f);
}

void SakuraRenderer::DrawSelectIcon(Gdiplus::Graphics& g, float cx, float cy, float size, const Gdiplus::Color& color) {
    Gdiplus::Pen pen(color, 1.5f);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    pen.SetLineJoin(Gdiplus::LineJoinRound);

    const float half = size * 0.42f;
    g.DrawRectangle(&pen, cx - half, cy - half + 1.0f, half * 1.7f, half * 1.7f);
    g.DrawLine(&pen, cx - half * 0.15f, cy + half * 0.15f, cx + half * 0.95f, cy - half * 0.95f);
}

void SakuraRenderer::DrawCenteredText(Gdiplus::Graphics& g, const std::wstring& text, const Gdiplus::RectF& rect,
                                      const Gdiplus::Font& font, const Gdiplus::Color& color) {
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush brush(color);
    g.DrawString(text.c_str(), static_cast<INT>(text.size()), &font, rect, &fmt, &brush);
}

} // namespace mei::ui
