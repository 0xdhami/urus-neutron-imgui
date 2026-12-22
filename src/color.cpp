#include "ui.hpp"
#include "assets.hpp"

namespace neutron::ui {
namespace {

constexpr ImU32 neutral = IM_COL32(255,255,255,255);

ImU32 solid(const ImVec4& c) {
    return ImGui::ColorConvertFloat4ToU32(c) | IM_COL32_A_MASK;
}

void choose(ImVec4 color) {
    auto& pop=menu.pop;
    *pop.tint=color;
    ImGui::ColorConvertRGBtoHSV(color.x,color.y,color.z,pop.hue,pop.sat,pop.brightness);
}

// Recolor the rounded mesh without losing coverage at the antialiased edges.
void ramp(Rect r, float radius, ImU32 a, ImU32 b, bool vertical=false, ImDrawFlags flags=0) {
    const auto from=v.pos(r.x,r.y);
    auto& vertices=v.draw->VtxBuffer;
    const int first=vertices.Size;
    fill(r,neutral,radius,flags);
    for (int i=first;i<vertices.Size;++i) {
        auto& vertex=vertices[i];
        const float offset=vertical?(vertex.pos.y-from.y)/r.h:(vertex.pos.x-from.x)/r.w;
        vertex.col=fade(blend(a,b,limit(offset/v.scale)),(vertex.col>>24)/255.f);
    }
}

void handle(Rect bar, float value) {
    const float cx=bar.x+2.2f+value*(bar.w-4.4f);
    fill({cx-3,bar.y-1.9f,6,bar.h+4},fade(dark,.36f),2);
    fill({cx-2.2f,bar.y-1.5f,4.4f,bar.h+3},white,1.4f);
}

void controls(Rect r) {
    auto& pop=menu.pop;
    ImVec4& tint=*pop.tint;
    const Rect sv{r.x+10.5f,r.y+10.5f,138,138};
    const Rect hue{r.x+33,r.y+161.5f,115.5f,7.5f};
    const Rect alpha{sv.x,r.y+182.5f,sv.w,7.5f};
    const Hit square=button("##sv",sv);
    const Hit spectrum=button("##hue",{hue.x,hue.y-5,hue.w,18},ImGuiMouseCursor_ResizeEW);
    const Hit transparency=button("##alpha",{alpha.x,alpha.y-5,alpha.w,18},ImGuiMouseCursor_ResizeEW);
    if (square.held) {
        pop.sat=limit((v.mouse.x-sv.x)/sv.w);
        pop.brightness=limit((sv.bottom()-v.mouse.y)/sv.h);
    }
    if (spectrum.held) pop.hue=limit((v.mouse.x-hue.x)/hue.w);
    if (transparency.held) tint.w=limit((v.mouse.x-alpha.x)/alpha.w);
    if (square.held||spectrum.held)
        ImGui::ColorConvertHSVtoRGB(pop.hue,pop.sat,pop.brightness,tint.x,tint.y,tint.z);
    if (square.pressed||spectrum.pressed||transparency.pressed) menu.record("Tint adjusted");

    const ImU32 primary=ImGui::ColorConvertFloat4ToU32(ImColor::HSV(pop.hue,1,1));
    ramp(sv,7,neutral,primary);
    // Extend the shade through the half-covered edge pixels of the hue ramp.
    ramp({sv.x-.75f,sv.y,sv.w+1.5f,sv.h+.75f},7.75f,0,IM_COL32_BLACK,true);
    const auto center=v.pos(sv.x+std::clamp(sv.w*pop.sat,5.f,sv.w-5),
                            sv.y+std::clamp(sv.h*(1-pop.brightness),5.f,sv.h-5));
    v.draw->AddCircle(center,4.4f*v.scale,fade(dark,.48f),24,3*v.scale);
    v.draw->AddCircle(center,4.25f*v.scale,neutral,24,1.55f*v.scale);

    constexpr ImU32 rainbow[]{
        IM_COL32(255,0,0,255), IM_COL32(255,255,0,255), IM_COL32(0,255,0,255),
        IM_COL32(0,255,255,255), IM_COL32(0,0,255,255), IM_COL32(255,0,255,255),
        IM_COL32(255,0,0,255)
    };
    for (int i=0;i<6;++i) {
        Rect segment{hue.x+i*hue.w/6,hue.y,hue.w/6,hue.h};
        if (i==5) segment.x-=.6f;
        if (i==0||i==5) segment.w+=.6f;
        if (i==0||i==5)
            ramp(segment,4,rainbow[i],rainbow[i+1],false,
                 i==0?ImDrawFlags_RoundCornersLeft:ImDrawFlags_RoundCornersRight);
        else
            gradient(segment,rainbow[i],rainbow[i+1],rainbow[i+1],rainbow[i]);
    }
    handle(hue,pop.hue);
    fill(alpha,IM_COL32(135,135,135,255),4);
    for (int i=0;i<36;++i)
        fill({alpha.x+i*alpha.w/36,alpha.y+(i%2)*alpha.h/2,alpha.w/36,alpha.h/2},
             IM_COL32(204,204,204,255),i==0||i==35?2.f:0.f);
    ramp(alpha,4,solid(tint)&~IM_COL32_A_MASK,solid(tint));
    handle(alpha,tint.w);
}

void swatch(float x, float y, ImVec4 color) {
    if (color.w<1) {
        circle(x,y,10.5f,IM_COL32(61,61,65,255));
        for (int row=-2;row<=2;++row) {
            for (int col=-2;col<=2;++col) {
                if ((row+col)%2==0) continue;
                const Rect cell{x+4.2f*col-2.1f,y+4.2f*row-2.1f,4.2f,4.2f};
                clip(cell);
                circle(x,y,10.5f,IM_COL32(103,103,107,255));
                unclip();
            }
        }
    }
    circle(x,y,10.5f,ImGui::ColorConvertFloat4ToU32(color));
}

void palette(Rect r) {
    auto& colors=menu.palette;
    const int count=static_cast<int>(colors.size());
    int& removing=menu.pop.info;
    int erase=-1;
    for (int i=0;i<=count && i<10;++i) {
        ImGui::PushID(i);
        const float x=r.x+21+(i%5)*29.25f, y=r.y+210.25f+(i/5)*28.5f;
        const Hit hit=button("##swatch",{x-10.5f,y-10.5f,21,21});
        const float hover=animation("##hover",hit.hovered?1.f:0.f);
        if (i==count) {
            circle(x,y,10.5f,fade(white,.07f*hover));
            glyph(Icon::Plus,x,y,7.5f,blend(secondary,white,hover));
            if (hit.pressed) {
                colors.push_back(*menu.pop.tint);
                menu.record("Color saved");
            }
        } else {
            if (hit.hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) removing=i+1;
            if (removing==i+1 && hit.hovered) {
                circle(x,y,10.5f,fade(red,.14f));
                glyph(Icon::Trash,x,y,10,red);
            } else {
                circle(x,y,10.5f+hover,fade(white,.55f*hover));
                swatch(x,y,colors[i]);
            }
            if (hit.pressed) {
                choose(colors[i]);
                menu.record("Saved color selected");
            }
            if (removing==i+1 && hit.hovered && ImGui::IsMouseReleased(ImGuiMouseButton_Right))
                erase=i;
        }
        ImGui::PopID();
    }
    if (erase>=0) {
        colors.erase(colors.begin()+erase);
        menu.record("Saved color removed");
    }
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Right)) removing=0;
}

void eyedropper(Rect r, bool sampling) {
    const float x=r.x+19.5f, y=r.y+165.25f;
    const Hit hit=button("##dropper",{x-9,y-9,18,18});
    fill({x-9,y-9,18,18},fade(white,hit.hovered||sampling?.13f:.035f),4);
    glyph(Icon::Dropper,x,y,11,white);
    if (hit.pressed) menu.pop.type=Layer::Dropper;
    if (!sampling) return;
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)||ImGui::IsKeyPressed(ImGuiKey_Escape,false)) {
        menu.pop.type=Layer::Color;
        return;
    }
    if (!ImGui::IsMousePosValid()) return;
    const ImVec2 mouse=ImGui::GetIO().MousePos;
    const auto uv=v.uv(mouse);
    const ImU32 sample=assets::sample(uv.x,uv.y);
    ImGui::SetMouseCursor(ImGuiMouseCursor_None);
    const auto m=v.mouse;
    glyph(Icon::Plus,m.x,m.y,17,dark);
    glyph(Icon::Plus,m.x,m.y,12,white);
    const float px=m.x+(mouse.x+38*v.scale>v.size.x?-22.f:22.f);
    const float py=m.y+(mouse.y<38*v.scale?22.f:-22.f);
    circle(px,py,13,dark);
    circle(px,py,12,white);
    circle(px,py,10.5f,sample);
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        auto color=ImGui::ColorConvertU32ToFloat4(sample);
        color.w=menu.pop.tint->w;
        choose(color);
        menu.pop.type=Layer::Color;
        menu.record("Backdrop color sampled");
    }
}

} // namespace

void openColor(float x,float y,ImVec4& tint) {
    menu.open(Layer::Color,{x,y,159,260});
    menu.pop.tint=&tint;
    choose(tint);
}

void tintPicker(float x, float y, const char* name, ImVec4& tint) {
    label(x,y,name);
    const Rect swatchRect{x+228,y-7.5f,15,15};
    const Hit hit=button(name,swatchRect);
    fill(swatchRect,solid(tint),2.7f);
    if (hit.hovered) fill(swatchRect,fade(white,.12f),2.7f);
    if (hit.pressed) openColor(x+252,y+12,tint);
}

void colorPopup() {
    const bool sampling=menu.pop.type==Layer::Dropper;
    v.blocked=sampling;
    menu.pop.rect.h=menu.palette.size()<5?231.5f:260.f;
    const Rect r=menu.pop.rect;
    glassPopup(r);
    controls(r);
    palette(r);
    eyedropper(r,sampling);
    v.blocked=false;
}

} // namespace neutron::ui
