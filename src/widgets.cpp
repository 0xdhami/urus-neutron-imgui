#include "ui.hpp"
#include "assets.hpp"

#include <cstdio>

namespace neutron::ui {
View v;

ImU32 blend(ImU32 a, ImU32 b, float t) {
    ImVec4 ca=ImGui::ColorConvertU32ToFloat4(a), cb=ImGui::ColorConvertU32ToFloat4(b);
    return ImGui::ColorConvertFloat4ToU32({mix(ca.x,cb.x,t), mix(ca.y,cb.y,t),
                                         mix(ca.z,cb.z,t), mix(ca.w,cb.w,t)});
}

Hit button(const char* id, Rect r, ImGuiMouseCursor cursor) {
    if (v.blocked || r.w<=0 || r.h<=0) return {};
    ImGui::SetCursorScreenPos(v.pos(r.x,r.y));
    const bool pressed = ImGui::InvisibleButton(id,{r.w*v.scale,r.h*v.scale});
    const bool hover = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    if (hover || held) ImGui::SetMouseCursor(cursor);
    return {pressed,hover,held};
}

void fill(Rect r, ImU32 col, float round, ImDrawFlags flags) {
    if (r.w>0 && r.h>0)
        v.draw->AddRectFilled(v.pos(r.x,r.y),v.pos(r.right(),r.bottom()),col,round*v.scale,flags);
}
void circle(float x, float y, float radius, ImU32 col) {
    v.draw->AddCircleFilled(v.pos(x,y),radius*v.scale,col,24);
}
void line(float x1, float y1, float x2, float y2, ImU32 col, float thick) {
    v.draw->AddLine(v.pos(x1,y1),v.pos(x2,y2),col,thick*v.scale);
}
void glyph(Icon type, float x, float y, float size, ImU32 col) {
    icon(v.draw,type,v.pos(x,y),size*v.scale,col);
}
void turningGlyph(Icon type, float x, float y, float size, ImU32 col, float hover) {
    const auto pivot=v.pos(x,y);
    auto& vertices=v.draw->VtxBuffer;
    const int first=vertices.Size;
    glyph(type,x,y,size+hover,col);
    if (hover<=0) return;
    const float angle=.7f*hover;
    const float c=std::cos(angle),s=std::sin(angle);
    // Rotate around the optical center, including the star's baseline correction.
    for (int i=first;i<vertices.Size;++i) {
        auto& point=vertices[i].pos;
        const float dx=point.x-pivot.x,dy=point.y-pivot.y;
        point={pivot.x+dx*c-dy*s,pivot.y+dx*s+dy*c};
    }
}
float measure(std::string_view text, float size) {
    if (text.empty()) return 0;
    return assets::font()->CalcTextSizeA(size,FLT_MAX,0,text.data(),text.data()+text.size()).x;
}
void label(float x, float cy, std::string_view text, ImU32 col, float size, float align) {
    if (text.empty()) return;
    if (align>0) x-=measure(text,size)*align;
    const auto p=v.pos(x,cy-size*0.5f);
    const ImVec2 snapped{std::round(p.x),std::round(p.y)};
    const int first=v.draw->VtxBuffer.Size;
    v.draw->AddText(assets::font(size*v.scale),size*v.scale,snapped,col,text.data(),text.data()+text.size());
    // ImFont snaps the origin to whole pixels. Move the line as a unit so it
    // tracks its card even at subpixel scroll speeds.
    for (int i=first;i<v.draw->VtxBuffer.Size;++i) {
        v.draw->VtxBuffer[i].pos.x+=p.x-snapped.x;
        v.draw->VtxBuffer[i].pos.y+=p.y-snapped.y;
    }
}
void clip(Rect r) {
    ImGui::PushClipRect(v.pos(r.x,r.y),v.pos(r.right(),r.bottom()),true);
}
void unclip() { ImGui::PopClipRect(); }
void opacity(int start, float alpha) {
    if (alpha>=1) return;
    for (int i=start; i<v.draw->VtxBuffer.Size; ++i) {
        auto& c=v.draw->VtxBuffer[i].col;
        c=fade(c,alpha);
    }
}
void gradient(Rect r, ImU32 tl, ImU32 tr, ImU32 br, ImU32 bl) {
    v.draw->AddRectFilledMultiColor(v.pos(r.x,r.y),v.pos(r.right(),r.bottom()),tl,tr,br,bl);
}
float animation(const char* id, float target, float rate) {
    auto state=ImGui::GetStateStorage();
    const auto key=ImGui::GetID(id);
    const float value=approach(state->GetFloat(key,target),target,rate);
    state->SetFloat(key,value);
    return value;
}

// Invert the quadratic easing from the current position so reversing an
// in-flight control stays continuous and still reaches an exact endpoint.
static float controlMotion(const char* id, bool on, float seconds) {
    const float target=on?1.f:0.f;
    float& position=*ImGui::GetStateStorage()->GetFloatRef(ImGui::GetID(id),target);
    if (position!=target) {
        const float remaining=std::max(0.f,std::sqrt(std::abs(target-position))-dt()/seconds);
        position=on?1.f-remaining*remaining:remaining*remaining;
    }
    return position;
}

void toggle(float x, float y, bool& on, ImU32 color, bool changed) {
    const Hit hit=button("##switch",{x-4,y-11,34,22});
    if (hit.pressed || changed) on=!on;
    const float t=controlMotion("##position",on,.150f);
    fill({x,y-7.3f,25.6f,14.6f},blend(fade(dark,0.62f),fade(color,0.78f),t),7.3f);
    const float cx=x+7.f+t*11.6f;
    if (hit.hovered) circle(cx,y,9,fade(white,.08f));
    circle(cx,y,4.85f,blend(fade(white,0.63f),white,t));
}
void check(float x, float y, const char* name, bool& on, ImU32 color) {
    ImGui::PushID(name);
    const Hit hit=button("##check",{x,y-10,measure(name)+24,21});
    if (hit.pressed) {
        on=!on;
        menu.record(std::string(name)+(on?" enabled":" disabled"));
    }
    const float t=controlMotion("##checked",on,.120f);
    const Rect box{x,y-6.8f,13.6f,13.6f};
    fill(box,blend(fade(dark,0.4f),color,t),2.9f);
    if (hit.hovered) fill(box,fade(white,0.10f),2.9f);
    if (t>0.f) glyph(Icon::Check,x+6.8f,y,10.f,fade(white,t));
    label(x+20.4f,y-0.4f,name,hit.hovered?IM_COL32_WHITE:white);
    ImGui::PopID();
}
void slider(float x, float y, const char* name, float& value, ImU32 color) {
    constexpr float span=243;
    ImGui::PushID(name);
    const Hit hit=button("##track",{x,y+6,span,23},ImGuiMouseCursor_ResizeEW);
    if (hit.held) value=std::round(100*limit((v.mouse.x-x)/span));
    char percent[8];
    std::snprintf(percent,sizeof(percent),"%.0f%%",static_cast<double>(value));
    if (hit.pressed) menu.record(std::string(name)+"   "+percent);
    label(x,y,name);
    label(x+span,y,percent,secondary,bodySize,1);
    const float displayed=animation("##displayed",value,25.f);
    const float w=3.65f+(span-7.3f)*displayed*.01f;
    const float grow=animation("##hover",hit.hovered||hit.held?1.f:0.f);
    fill({x,y+15,span,4.5f},fade(dark,.50f),1.4f);
    fill({x,y+15,w,4.5f},color,1.4f);
    circle(x+w,y+17.25f,4.4f,fade(dark,.3f));
    circle(x+w,y+17.25f,3.65f+grow*1.1f,white);
    ImGui::PopID();
}

void Menu::open(Layer type, Rect anchor) {
    closing={};
    pop={};
    const float pad=5/v.scale;
    anchor.x=std::clamp(anchor.x,pad-v.origin.x/v.scale,
        std::max(pad-v.origin.x/v.scale,(v.size.x-v.origin.x)/v.scale-anchor.w-pad));
    anchor.y=std::clamp(anchor.y,pad-v.origin.y/v.scale,
        std::max(pad-v.origin.y/v.scale,(v.size.y-v.origin.y)/v.scale-anchor.h-pad));
    pop.type=type;
    pop.rect=anchor;
    binding=false;
    v.blocked=true;
}

void combo(float x, float y, const Options& items, int& value, bool multi) {
    constexpr float span=243;
    ImGui::PushID(items.label);
    label(x,y,items.label);
    const Rect box{x,y+10,span,23};
    const Hit hit=button("##combo",box);
    if (hit.pressed) {
        menu.open(multi?Layer::Multi:Layer::Select,{x,y+37,span,171});
        menu.pop.value=&value;
        menu.pop.options=&items;
    }
    const bool active=menu.pop.type!=Layer::None && menu.pop.value==&value && menu.pop.options==&items;
    fill(box,hit.hovered||active?fade(dark,.48f):fade(dark,.29f),3);
    std::string text;
    for (int i=0;i<6;++i) {
        if (multi?(value&(1<<i))!=0:i==value) {
            if (!text.empty()) text+=", ";
            text+=items.names[i];
        }
    }
    if (multi && measure(text,14.4f)>span-33) {
        int more=0;
        while (measure(text,14.4f)>span-59) {
            const auto end=text.rfind(", ");
            if (end==std::string::npos) break;
            text.resize(end);
            ++more;
        }
        if (more) {
            fill({x+span-48,y+13,23,17},fade(menu.accent,.15f),5);
            label(x+span-36.5f,y+21,"+"+std::to_string(more),white,smallSize,.5f);
        }
    }
    label(x+9,y+21,text.empty()?"None":text,white,14.4f);
    const float cx=x+span-13, cy=y+21.6f;
    const float d=mix(1.8f,-1.8f,controlMotion("##chevron",active,.130f));
    line(cx-3.4f,cy-d,cx,cy+d,secondary,1.15f);
    line(cx,cy+d,cx+3.4f,cy-d,secondary,1.15f);
    ImGui::PopID();
}

static void optionsPopup(const Popup& pop,Rect r) {
    const auto& opt=*pop.options;
    int& value=*pop.value;
    const bool multi=pop.type==Layer::Multi;
    ImGui::PushID(pop.value);
    for (int i=0;i<6;++i) {
        ImGui::PushID(i);
        const bool selected=multi?(value&(1<<i))!=0:i==value;
        const float y=r.y+21+25.6f*i;
        const auto hit=button("##choice",{r.x+7,y-12.6f,r.w-14,25.2f});
        const float t=controlMotion("##indent",selected,.135f);
        const float off=12.f*t;
        const float hover=animation("##hover",hit.hovered?1.f:0.f,28.f);
        fill({r.x+9,y-12,r.w-18,24},fade(white,mix(.016f*t,.045f,hover)),4);
        if (t>0.f) circle(r.x+18,y,2.15f,fade(menu.accent,t));
        glyph(opt.icons[i],r.x+22+off,y,11,menu.accent);
        label(r.x+36+off,y-.4f,opt.names[i],white,16);
        if (hit.pressed && (multi || !selected)) {
            if (multi) value^=1<<i;
            else value=i;
            menu.record(std::string(opt.label)+"  /  "+opt.names[i]);
        }
        ImGui::PopID();
    }
    ImGui::PopID();
}

void Menu::dismiss() {
    if (pop.type==Layer::Select || pop.type==Layer::Multi) {
        closing=pop;
        closing.age=0;
    }
    if (editingTheme()) {
        open(Layer::Appearance,appearanceRect);
        pop.age=1;
    } else {
        pop={};
    }
    query[0]=0;
}
void colorPopup();
void drawPopup() {
    const bool closing=menu.pop.type==Layer::None && menu.closing.type!=Layer::None;
    auto& pop=closing?menu.closing:menu.pop;
    if (pop.type==Layer::None) return;
    v.blocked=closing;
    pop.age+=dt();
    ImGui::PushID("popup");
    const bool themeColor=menu.editingTheme();
    if (themeColor) {
        v.blocked=true;
        appearancePanel(appearanceRect);
        v.blocked=false;
    }
    const int first=v.draw->VtxBuffer.Size;
    const bool options=pop.type==Layer::Select||pop.type==Layer::Multi;
    float alpha=1-cubicTail(pop.age/.17f);
    if (options) alpha=closing?1-smooth(pop.age/.064f):1-cubicTail(pop.age/.09f);
    Rect r=pop.rect;
    if (options) r.y+=5*(1-alpha);
    if (pop.type==Layer::Color||pop.type==Layer::Dropper) colorPopup();
    else if (pop.type==Layer::Search||pop.type==Layer::Favorites) results(pop.type==Layer::Favorites);
    else if (pop.type==Layer::Appearance) appearancePanel(r);
    else {
        glassPopup(r);
        clip(r);
        if (options) optionsPopup(pop,r);
        else if (pop.type==Layer::Activity) {
            label(r.x+14,r.y+19,"Recent changes");
            if (menu.log.empty()) label(r.x+14,r.y+46,"No changes yet.",secondary,smallSize);
            for (int i=0;i<static_cast<int>(menu.log.size());++i)
                label(r.x+14,r.y+46+22*i,menu.log[i],muted,smallSize);
        } else if (pop.type==Layer::Help || pop.info==0) {
            label(r.x+14,r.y+19,"Menu controls");
            constexpr const char* tips[]{"Drag the top bar to move the menu.",
                "Click a gear to expand its settings.","Scroll over the cards to see more.",
                "Ctrl + F     Search features","Insert        Hide or show the menu",
                "F11            Toggle fullscreen","Esc            Close a popup or exit"};
            for (int i=0;i<7;++i) label(r.x+14,r.y+46+i*22,tips[i],muted,smallSize);
        } else {
            constexpr const char* names[]{"Support","YouTube","Discord","TikTok"};
            label(r.x+14,r.y+19,names[pop.info]);
            label(r.x+14,r.y+43,"No link configured.",secondary,smallSize);
        }
        unclip();
    }
    opacity(first,alpha);
    if (closing && alpha==0) menu.closing={};
    ImGui::PopID();
}
} // namespace neutron::ui
