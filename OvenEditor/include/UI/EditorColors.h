#pragma once
#include <imgui.h>

namespace Oven
{

constexpr ImVec4 Rgb(int r, int g, int b, float alpha = 1.0f)
{
    return ImVec4(r / 255.0f, g / 255.0f, b / 255.0f, alpha);
}

// To add a theme: define one below and list it in EDITOR_THEMES.
struct EditorTheme
{
    const char* Name;

    ImVec4 Surface;       // windows, menus, buttons
    ImVec4 SurfaceRaised; // selected tab, headers, hovered buttons
    ImVec4 SurfaceSunken; // text entries, lists, pressed buttons
    ImVec4 Edge;
    ImVec4 EdgeShadow; // drawn 1 px down-right of the edge of every field
    ImVec4 Text;
    ImVec4 TextDim;
    ImVec4 Accent;        // marks and active elements
    ImVec4 AccentSurface; // selection background, must stay readable under Text
    ImVec4 RowAlt;

    float Rounding;
    float ButtonRounding;
    float ButtonRelief; // 0 = flat, 1 = glossy
    float JointSize;    // gap between docked panels
    ImVec2 WindowPadding;
    ImVec2 ItemSpacing;

    static const EditorTheme& Current() { return *s_Current; }
    static void SetCurrent(const EditorTheme& theme) { s_Current = &theme; }

private:
    static const EditorTheme* s_Current;
};

// Colors copied from Valve's steamscheme.res, original names in comments.
inline constexpr EditorTheme SOURCE_THEME = {
    .Name = "Source",
    .Surface = Rgb(76, 88, 68),         // GreenBG
    .SurfaceRaised = Rgb(90, 106, 80),  // LightGreenBG
    .SurfaceSunken = Rgb(62, 70, 55),   // DarkGreenBG
    .Edge = Rgb(40, 46, 34),            // BorderDark
    .EdgeShadow = Rgb(128, 128, 128),   // BorderBright
    .Text = Rgb(216, 222, 211),         // OffWhite
    .TextDim = Rgb(136, 145, 128),      // TitleDimText
    .Accent = Rgb(196, 181, 80),        // Maize
    .AccentSurface = Rgb(145, 134, 60), // MaizeBG
    .RowAlt = Rgb(255, 255, 255, 0.03f),
    .Rounding = 2.0f,
    .ButtonRounding = 3.0f,
    .ButtonRelief = 1.0f,
    .JointSize = 1.0f,
    .WindowPadding = ImVec2(8.0f, 8.0f),
    .ItemSpacing = ImVec2(6.0f, 6.0f),
};

// Raw concrete in daylight: square flat slabs, wide joints, room to breathe, and still water as the only color.
inline constexpr EditorTheme CONCRETE_THEME = {
    .Name = "Concrete",
    .Surface = Rgb(184, 182, 176),
    .SurfaceRaised = Rgb(203, 201, 195),
    .SurfaceSunken = Rgb(166, 164, 158),
    .Edge = Rgb(112, 110, 105),
    .EdgeShadow = Rgb(0, 0, 0, 0.0f),
    .Text = Rgb(38, 38, 36),
    .TextDim = Rgb(94, 92, 88),
    .Accent = Rgb(52, 86, 100),
    .AccentSurface = Rgb(128, 158, 170),
    .RowAlt = Rgb(0, 0, 0, 0.04f),
    .Rounding = 0.0f,
    .ButtonRounding = 0.0f,
    .ButtonRelief = 0.0f,
    .JointSize = 4.0f,
    .WindowPadding = ImVec2(14.0f, 12.0f),
    .ItemSpacing = ImVec2(8.0f, 9.0f),
};

inline constexpr const EditorTheme* EDITOR_THEMES[] = {&SOURCE_THEME, &CONCRETE_THEME};

inline const EditorTheme* EditorTheme::s_Current = &SOURCE_THEME;

} // namespace Oven

#define EDITOR_THEME ::Oven::EditorTheme::Current()

#define COLOR_NONE ImVec4(0.0f, 0.0f, 0.0f, 0.0f)
#define COLOR_DIM ImVec4(0.0f, 0.0f, 0.0f, 0.5f)
#define COLOR_ALERT ::Oven::Rgb(219, 38, 27)

// Drawn over the scene, not over a panel: independent of the theme.
#define COLOR_GIZMO_LINE ::Oven::Rgb(146, 196, 102)
#define COLOR_GIZMO_HANDLE ::Oven::Rgb(216, 222, 211)
#define COLOR_GIZMO_ACTIVE ::Oven::Rgb(196, 181, 80)

#define COLOR_TEXT_DEFAULT EDITOR_THEME.Text
#define COLOR_TEXT_DISABLED EDITOR_THEME.TextDim
#define COLOR_TEXT_SELECTED EDITOR_THEME.AccentSurface
#define COLOR_TEXT_CURSOR EDITOR_THEME.Text
#define COLOR_TEXT_LINK EDITOR_THEME.Accent

#define COLOR_PANEL_DEFAULT EDITOR_THEME.Surface
#define COLOR_MENU_BAR EDITOR_THEME.Surface

#define COLOR_INPUT_FIELD_DEFAULT EDITOR_THEME.SurfaceSunken
#define COLOR_INPUT_FIELD_HOVERED EDITOR_THEME.Surface

#define COLOR_TAB_BG EDITOR_THEME.SurfaceSunken
#define COLOR_TAB_TITLE_BG EDITOR_THEME.SurfaceRaised // selected tab
#define COLOR_TAB_HEADER_BG EDITOR_THEME.SurfaceRaised
#define COLOR_TAB_OVERLINE EDITOR_THEME.Accent
#define COLOR_TAB_OVERLINE_DIMMED EDITOR_THEME.TextDim

#define COLOR_HOVERED_DEFAULT EDITOR_THEME.AccentSurface
#define COLOR_FOCUSED_DEFAULT EDITOR_THEME.Accent

#define COLOR_BUTTON_DEFAULT EDITOR_THEME.Surface
#define COLOR_BUTTON_HOVERED EDITOR_THEME.SurfaceRaised
#define COLOR_BUTTON_PRESSED EDITOR_THEME.SurfaceSunken

#define COLOR_CHECKMARK EDITOR_THEME.Accent
#define COLOR_SLIDER EDITOR_THEME.TextDim
#define COLOR_SCROLLBAR_BG EDITOR_THEME.SurfaceSunken
#define COLOR_SCROLLBAR EDITOR_THEME.SurfaceRaised
#define COLOR_RESIZE_GRIP EDITOR_THEME.TextDim

#define COLOR_BORDER_DEFAULT EDITOR_THEME.Edge
#define COLOR_BORDER_SHADOW EDITOR_THEME.EdgeShadow
#define COLOR_SEPARATOR EDITOR_THEME.Edge
#define COLOR_SEPARATOR_HOVERED EDITOR_THEME.AccentSurface
#define COLOR_SEPARATOR_ACTIVE EDITOR_THEME.Accent

#define COLOR_TABLE_HEADER_BG EDITOR_THEME.SurfaceRaised
#define COLOR_TABLE_BORDER_STRONG EDITOR_THEME.Edge
#define COLOR_TABLE_BORDER_LIGHT EDITOR_THEME.SurfaceSunken
#define COLOR_TABLE_ROW_BG COLOR_NONE
#define COLOR_TABLE_ROW_BG_ALT EDITOR_THEME.RowAlt

#define COLOR_PLOT_LINE EDITOR_THEME.Accent
#define COLOR_PLOT_LINE_HOVERED EDITOR_THEME.Text
#define COLOR_PLOT_HISTOGRAM EDITOR_THEME.Accent
#define COLOR_PLOT_HISTOGRAM_HOVERED EDITOR_THEME.Text

#define COLOR_DOCKING_PREVIEW ImVec4(EDITOR_THEME.Accent.x, EDITOR_THEME.Accent.y, EDITOR_THEME.Accent.z, 0.4f)
#define COLOR_DOCKING_EMPTY_BG EDITOR_THEME.SurfaceSunken

#define COLOR_NAV_WINDOWING_HIGHLIGHT EDITOR_THEME.Accent
#define COLOR_NAV_WINDOWING_DIM_BG COLOR_DIM
#define COLOR_DRAG_DROP_TARGET EDITOR_THEME.Accent
#define COLOR_MODAL_DIM_BG COLOR_DIM
