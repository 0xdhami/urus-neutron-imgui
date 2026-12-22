#pragma once
#include "catalog.hpp"
#include "icons.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

namespace neutron::ui {

constexpr float width = 780, height = 522, cardWidth = 271, contentWidth = 551;
constexpr float left = 210, top = 110, clipTop = 94, clipBottom = 484;
struct Orbit {
    static constexpr float middle=262.5f, pitch=61.6f;
    static constexpr float selectedY=middle-pitch*.5f;
    static constexpr float minY=middle-3*pitch,maxY=middle+3*pitch;
    static constexpr float gap=32.6f;
    static float x(float y) {
        const float d=y-selectedY;
        return 141.f+.001269f*d*d;
    }
    static float y(float row) { return selectedY+row*pitch; }
};
constexpr float bodySize = 15.6f, smallSize = 13.85f, tagSize = 12.65f;
constexpr ImU32 white = IM_COL32(251,249,255,255);
constexpr ImU32 muted = IM_COL32(198,197,200,255);
constexpr ImU32 secondary = IM_COL32(183,183,187,255);
constexpr ImU32 purple = IM_COL32(195,104,237,255);
inline constexpr ImU32 accents[]{purple,IM_COL32(136,141,255,255),IM_COL32(75,186,255,255),
    IM_COL32(69,216,177,255),IM_COL32(255,180,92,255),IM_COL32(255,114,166,255)};
constexpr ImU32 red = IM_COL32(255,115,110,255);
constexpr ImU32 dark = IM_COL32(5,5,7,255);

inline float limit(float a) { return std::clamp(a, 0.f, 1.f); }
inline float mix(float a, float b, float t) { return a+(b-a)*t; }
inline float smooth(float t) { t=limit(t); return t*t*(3-2*t); }
inline float cubicTail(float t) {
    const float u=1-limit(t);
    return u*u*u;
}
inline float dt() { return std::min(0.07f, ImGui::GetIO().DeltaTime); }
inline float approach(float a, float b, float rate = 18.f) {
    float v = mix(a,b,1-std::exp(-rate*dt()));
    return std::abs(v-b) < 0.001f ? b : v;
}
inline ImU32 fade(ImU32 c, float amount) {
    return (c & 0xffffffu) | (static_cast<ImU32>((c >> 24)*limit(amount)+0.5f)<<24);
}
ImU32 blend(ImU32 a, ImU32 b, float t);

struct Rect {
    float x, y, w, h;
    float right() const { return x+w; }
    float bottom() const { return y+h; }
    bool contains(ImVec2 p) const { return p.x>=x && p.x<right() && p.y>=y && p.y<bottom(); }
    Rect lerp(Rect b, float t) const {
        return {mix(x,b.x,t),mix(y,b.y,t),mix(w,b.w,t),mix(h,b.h,t)};
    }
};

inline constexpr Rect searchRect{449,7.25f,214,26};
inline constexpr Rect searchOpen{369,7.25f,294,26};
inline constexpr Rect appearanceRect{479,111,282,365};
inline constexpr Rect appearanceButton{588,490,128,26};
inline constexpr float barCenter=20.25f, firstAction=683;

struct View {
    ImDrawList* draw = nullptr;
    ImVec2 origin{}, mouse{}, size{}, uv0{}, uv1{1,1};
    float scale = 1;
    bool blocked = false;
    ImVec2 pos(float x, float y) const { return {origin.x+x*scale,origin.y+y*scale}; }
    ImVec2 uv(ImVec2 p) const {
        return {mix(uv0.x,uv1.x,p.x/size.x),mix(uv0.y,uv1.y,p.y/size.y)};
    }
};
extern View v;

struct Hit { bool pressed=false, hovered=false, held=false; };
Hit button(const char* id, Rect area, ImGuiMouseCursor cursor=ImGuiMouseCursor_Hand);
void fill(Rect r, ImU32 col, float round=0.f, ImDrawFlags flags=0);
void circle(float x, float y, float radius, ImU32 col);
void line(float x1, float y1, float x2, float y2, ImU32 col, float thick=1);
void glyph(Icon type, float x, float y, float size, ImU32 col);
void turningGlyph(Icon type, float x, float y, float size, ImU32 col, float hover);
float measure(std::string_view text, float size=bodySize);
void label(float x, float cy, std::string_view text, ImU32 col=white, float size=bodySize, float align=0);
void clip(Rect r);
void unclip();
void opacity(int start, float alpha);
void gradient(Rect r, ImU32 tl, ImU32 tr, ImU32 br, ImU32 bl);
float animation(const char* id, float target, float rate=18);
void toggle(float x, float y, bool& on, ImU32 color, bool changed);
void check(float x, float y, const char* name, bool& on, ImU32 color);
void slider(float x, float y, const char* name, float& value, ImU32 color);

struct Options {
    const char* label;
    std::array<const char*,6> names;
    std::array<Icon,6> icons;
};
enum class Layer { None, Select, Multi, Color, Search, Activity, Help, Info, Dropper, Appearance, Favorites };
struct Popup {
    Layer type=Layer::None;
    Rect rect{};
    float age=0;
    const Options* options=nullptr;
    int* value=nullptr;
    ImVec4* tint=nullptr;
    int info=0, row=0;
    bool refocus=false;
    float hue=0, sat=0, brightness=0;
};
struct Setting {
    bool on=false, favorite=false;
    bool check[8]{true,false,false,true,false,false,false,true};
    float number[8]{50,50,18,50,60,81,35,65};
    ImVec4 tint{1.f,0.13f,0.39f,1.f};
    Rect box{};
    float open=0, hover=0;
};
struct Section {
    int tab=0, expanded=-1;
    float savedScroll[3]{};
    int savedExpansion[3]{-1,-1,-1};
    float scroll=0, target=0;
    int choice=0, mask=31;
    ImGuiKey key=ImGuiKey_V;
    bool hold=true;
    Setting cards[10];
};
struct Menu {
    Section section[6];
    int page=1;
    int sizeMode=1, theme=0;
    float zoom=0, stripeOffset=0, reveal=1;
    bool stripes=true, glow=true, showMark=true;
    ImU32 accent=purple;
    ImVec4 liveAccent=ImGui::ColorConvertU32ToFloat4(purple);
    ImVec4 custom=ImGui::ColorConvertU32ToFloat4(purple);
    ImVec4 glass{.035f,.035f,.035f,.55f};
    float wheel=1, wheelFrom=1, destination=1, railAge=1, age=2;
    std::array<float,6> highlight{0,1};
    std::array<float,6> priorHighlight{0,1};
    bool visible=true, binding=false, dragging=false, scrolling=false, unread=false;
    ImVec2 offset{}, dragStart{}, savedOffset{};
    float scrollStart=0;
    int focus=-1;
    Popup pop, closing;
    char query[96]{};
    std::vector<std::string> log;
    std::vector<ImVec4> palette;
    Section& current() { return section[page]; }
    void record(const std::string& entry);
    void favorite(int p, int card);
    void select(int index, int tab=-1, int card=-1);
    void open(Layer type, Rect anchor);
    bool editingTheme() const { return pop.tint==&custom || pop.tint==&glass; }
    void dismiss();
};
extern Menu menu;

void combo(float x, float y, const Options& items, int& value, bool multi=false);
void tintPicker(float x, float y, const char* name, ImVec4& tint);
void openColor(float x,float y,ImVec4& tint);
void drawPopup();
void cornerStripes(Rect r,ImU32 accent,float intensity);
void searchBox();
void results(bool favorites);
void appearancePanel(Rect r);
void glassPopup(Rect r,bool striped=false);
float detailHeight(int card);
void details(int index, Rect r, ImU32 accent);
bool buildDecoration();
void cards();

} // namespace neutron::ui
