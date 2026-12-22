#include "ui.hpp"
#include "assets.hpp"
#include <cctype>
#include <cstdio>

namespace neutron::ui {
namespace {
void border(Rect r,float radius,ImU32 ink) {
    v.draw->AddRect(v.pos(r.x,r.y),v.pos(r.right(),r.bottom()),ink,radius*v.scale,0,.9f*v.scale);
}
void arrow(float x,float y,ImU32 ink) {
    line(x-1.6f,y-3.2f,x+1.6f,y,ink,1.2f);
    line(x+1.6f,y,x-1.6f,y+3.2f,ink,1.2f);
}
bool containsText(std::string_view text, std::string_view query) {
    return std::search(text.begin(),text.end(),query.begin(),query.end(),[](unsigned char a,unsigned char b){
        return std::tolower(a)==std::tolower(b);
    })!=text.end();
}
}

void glassPopup(Rect r,bool striped) {
    for (int i=1;i<=11;++i) {
        const float falloff=1.f-i/12.f;
        v.draw->AddRect(v.pos(r.x-i,r.y-i+3),v.pos(r.right()+i,r.bottom()+i+3),
            fade(dark,.16f*falloff*falloff),v.scale*(10.f+i),0,v.scale*2.f);
    }
    const ImVec2 a=v.pos(r.x,r.y),b=v.pos(r.right(),r.bottom());
    v.draw->AddImageRounded(assets::blurred(),a,b,v.uv(a),v.uv(b),IM_COL32_WHITE,10*v.scale);
    const ImU32 tint=ImGui::ColorConvertFloat4ToU32(menu.glass)|IM_COL32_A_MASK;
    fill(r,fade(blend(IM_COL32(16,16,20,255),tint,.25f*menu.glass.w),.885f),10);
    if (striped) cornerStripes(r,menu.accent,.52f);
    border(r,10,fade(white,.145f));
}

void searchBox() {
    auto& pop=menu.pop;
    const bool shortcut=ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_F,false) && !menu.binding;
    const bool clicked=ImGui::IsMouseClicked(0);
    const bool start=shortcut || (!v.blocked && clicked && searchRect.contains(v.mouse));
    if (start && pop.type!=Layer::Search)
        menu.open(Layer::Search,{searchOpen.x,40,searchOpen.w,254});
    const bool active=pop.type==Layer::Search;
    const float expand=animation("##searchExpand",active?1.f:0.f,26.f);
    const Rect r=searchRect.lerp(searchOpen,expand);
    const bool over=(active || !v.blocked) && r.contains(v.mouse);
    const float hover=animation("##findHover",over?1.f:0.f);
    if (over) ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);
    if (menu.glow && expand>.01f)
        border({r.x-1,r.y-1,r.w+2,r.h+2},14,fade(menu.accent,.15f*expand));
    fill(r,fade(dark,.48f+.09f*hover+.17f*expand),13);
    border(r,13,blend(fade(white,.065f+.09f*hover),fade(menu.accent,.64f),expand));
    glyph(Icon::Search,r.x+14,barCenter,11.6f,blend(muted,menu.accent,expand));
    if (!active) {
        label(r.x+27,20,"Search everything...",secondary,15.1f);
        const Rect keycap{r.right()-45,12,38,16.5f};
        fill(keycap,fade(white,.05f+.035f*hover),5);
        border(keycap,5,fade(white,.075f));
        label(keycap.x+19,20,"Ctrl F",muted,11.7f,.5f);
        return;
    }
    const bool clear=menu.query[0]!=0;
    const Rect end{r.right()-34,r.y+2,29,22};
    const bool onEnd=end.contains(v.mouse);
    if (onEnd) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    if (clear) {
        circle(end.x+16,barCenter,8,fade(white,onEnd?.16f:.07f));
        glyph(Icon::Close,end.x+16,barCenter,8,white);
    } else label(end.x+14,20,"Esc",onEnd?white:secondary,12,.5f);
    const bool endPressed=clicked && onEnd && !start;
    if (endPressed && !clear) { menu.dismiss(); return; }
    ImGui::SetCursorScreenPos(v.pos(r.x+27,barCenter-11.1f));
    ImGui::SetNextItemWidth((r.w-62)*v.scale);
    ImGui::PushStyleColor(ImGuiCol_FrameBg,0u);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled,secondary);
    ImGui::PushStyleColor(ImGuiCol_TextSelectedBg,fade(menu.accent,.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{0,3.5f*v.scale});
    ImGui::PushFont(assets::font(15.2f*v.scale));
    ImGui::SetWindowFontScale(.95f*v.scale);
    if (pop.refocus || start || (clicked && over && v.mouse.x<r.x+27) || pop.age==0)
        ImGui::SetKeyboardFocusHere();
    if (ImGui::InputTextWithHint("##query","Search everything...",menu.query,sizeof(menu.query),
                                 ImGuiInputTextFlags_AutoSelectAll))
        pop.row=pop.info=0;
    ImGui::SetWindowFontScale(1);
    ImGui::PopFont();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    // InputText commits its buffer on the click that removes focus.
    pop.refocus=endPressed;
    if (endPressed) {
        menu.query[0]=0;
        pop.row=pop.info=0;
    }
}

void results(bool favorites) {
    auto& pop=menu.pop;
    const bool detail=favorites || menu.query[0];
    std::array<std::pair<int,int>,60> matches{};
    int count=0;
    for (int p=0;p<6;++p) {
        const auto& page=pages[p];
        for (int i=0;i<(detail?10:1);++i) {
            const auto& card=page.cards[i];
            if (favorites) {
                if (!menu.section[p].cards[i].favorite) continue;
            } else if (detail && !containsText(card.title,menu.query) && !containsText(card.tag,menu.query)
                       && !containsText(page.name,menu.query)) continue;
            matches[count++]={p,i};
        }
    }
    const int rows=std::min(count,7);
    const float rowH=detail?43.f:34.f;
    pop.rect.h=count?52+rowH*rows:118.f;
    const Rect r=pop.rect;
    glassPopup(r,true);
    const ImU32 tint=blend(menu.accent,white,.19f);
    label(r.x+16,r.y+21,favorites?"Favorites":detail?"Search results":"Jump to section",white,17.4f);
    fill({r.right()-44,r.y+11,28,20},fade(dark,.45f),10);
    label(r.right()-30,r.y+20.7f,std::to_string(count),tint,smallSize,.5f);
    line(r.x+15,r.y+40,r.right()-15,r.y+40,fade(white,.09f));
    if (!count) {
        circle(r.x+32,r.y+78,17,fade(menu.accent,.11f));
        glyph(favorites?Icon::Star:Icon::Search,r.x+32,r.y+78,15,tint);
        label(r.x+61,r.y+65,favorites?"No favorites yet":"No matches found",white,15.6f);
        label(r.x+61,r.y+87,favorites?"Click a card's star to save it here.":"Try a feature, section or tag.",secondary,smallSize);
        return;
    }
    const int delta=int(ImGui::IsKeyPressed(ImGuiKey_DownArrow))-int(ImGui::IsKeyPressed(ImGuiKey_UpArrow));
    const int wheel=r.contains(v.mouse)?static_cast<int>(ImGui::GetIO().MouseWheel):0;
    pop.info=std::clamp(pop.info-wheel,0,count-rows);
    pop.row=std::clamp(pop.row,pop.info,pop.info+rows-1);
    if (delta) {
        pop.row=(pop.row+delta+count)%count;
        pop.info=std::clamp(pop.info,pop.row-rows+1,pop.row);
    }
    const bool enter=ImGui::IsKeyPressed(ImGuiKey_Enter,false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter,false);
    const auto motion=ImGui::GetIO().MouseDelta;
    for (int j=0;j<rows;++j) {
        const int index=pop.info+j;
        const auto [p,i]=matches[index];
        const auto& page=pages[p];
        const float cy=r.y+44+rowH*(j+.5f);
        ImGui::PushID(100+p*10+i);
        const auto hit=button("##result",{r.x+7,cy-rowH*.5f,r.w-(detail?48:14),rowH});
        if (hit.hovered && (motion.x!=0 || motion.y!=0) && !delta) pop.row=index;
        const float select=animation("##active",index==pop.row?1.f:0.f,26.f);
        fill({r.x+7,cy-rowH*.5f+1,r.w-14,rowH-2},fade(menu.accent,.13f*select),7);
        const float cx=r.x+28;
        glyph(static_cast<Icon>(p),cx,cy,14.f,blend(tint,white,select*.45f));
        const float tx=r.x+48;
        label(tx,cy-(detail?7.6f:.3f),detail?page.cards[i].title:page.name,white,15.6f);
        if (detail) {
            label(tx,cy+9,page.name,secondary,12.9f);
            const float pinX=r.right()-26;
            const auto star=button("##star",{pinX-14,cy-14,28,28});
            const bool saved=menu.section[p].cards[i].favorite;
            const float over=animation("##starHover",star.hovered?1.f:0.f);
            const auto ink=saved?tint:blend(fade(secondary,.65f),white,over);
            turningGlyph(Icon::Star,pinX,cy,13.2f,ink,over);
            if (star.pressed) {
                menu.favorite(p,i);
                pop.refocus=!favorites;
            }
        } else {
            arrow(r.right()-26+select*2,cy,blend(secondary,white,select));
        }
        ImGui::PopID();
        if (hit.pressed || (index==pop.row && enter)) {
            menu.select(p,0,detail?i:-1);
            return;
        }
    }
    if (count>rows) {
        const float length=rows*rowH;
        fill({r.right()-4,r.y+44+length*pop.info/count,2,length*rows/count},fade(tint,.61f),1);
    }
}

void appearancePanel(Rect r) {
    ImGui::PushID("##appearance");
    glassPopup(r,true);
    const float x=r.x+16,y=r.y,edge=r.right()-16,span=r.w-32;
    const auto tint=blend(menu.accent,white,.16f);
    glyph(Icon::Palette,x+8,y+23,16,tint);
    label(x+25,y+22.5f,"Appearance",white,18.5f);
    const Rect resetRect{edge-54,y+12,54,22};
    const auto reset=button("##defaults",resetRect);
    fill(resetRect,fade(dark,reset.hovered?.62f:.39f),11);
    border(resetRect,11,fade(white,reset.hovered?.23f:.09f));
    label(edge-27,y+22.5f,"Reset",reset.hovered?white:muted,smallSize,.5f);
    if (reset.pressed) {
        menu.sizeMode=1;
        menu.offset={};
        menu.theme=0;
        menu.glass={.035f,.035f,.035f,.55f};
        menu.custom=ImGui::ColorConvertU32ToFloat4(purple);
        menu.stripes=menu.glow=menu.showMark=true;
    }
    line(x,y+45,edge,y+45,fade(white,.09f));
    label(x,y+63,"Menu size",muted,14.4f);
    constexpr const char* names[]{"Original","Large","Fit"};
    fill({x,y+77,span,31},fade(dark,.5f),9);
    const float segment=(span-6)/3;
    const float selected=animation("##scale",float(menu.sizeMode),24.f);
    const Rect thumb{x+3+segment*selected,y+80,segment,25};
    fill(thumb,fade(menu.accent,.32f),7);
    border(thumb,7,fade(tint,.26f));
    for (int i=0;i<3;++i) {
        const float tx=x+3+segment*i;
        const auto h=button(names[i],{tx,y+78,segment,29});
        label(tx+segment*.5f,y+92,names[i],menu.sizeMode==i||h.hovered?white:muted,15,.5f);
        if (h.pressed) { menu.sizeMode=i; menu.offset={}; }
    }

    label(x,y+129,"Accent color",muted,14.4f);
    constexpr const char* colors[]{"Orchid","Indigo","Sky","Mint","Amber","Rose","Custom"};
    label(edge,y+129,colors[menu.theme],tint,14.4f,1);
    for (int i=0;i<6;++i) {
        ImGui::PushID(i);
        const float cx=x+14+(span-28)*i/5,cy=y+155;
        const auto h=button("##color",{cx-15,cy-15,30,30});
        const float t=animation("##focus",menu.theme==i?1.f:h.hovered?.52f:0.f,25.f);
        circle(cx,cy,10.5f,accents[i]);
        if (t>.01f)
            v.draw->AddCircle(v.pos(cx,cy),14*v.scale,fade(accents[i],t),32,1.35f*v.scale);
        if (menu.theme==i) glyph(Icon::Check,cx,cy,11,dark);
        if (h.pressed) menu.theme=i;
        ImGui::PopID();
    }
    fill({x,y+181,span,66},fade(dark,.31f),8);
    for (int i=0;i<2;++i) {
        const float sy=y+197.5f+33*i;
        const char* text=i?"Glass tint":"Custom accent";
        const auto hit=button(text,{x,sy-16,span,32});
        ImVec4& color=i?menu.glass:menu.custom;
        const auto ink=ImGui::ColorConvertFloat4ToU32(color)|IM_COL32_A_MASK;
        const bool active=menu.pop.tint==&color;
        const float hover=animation(text,hit.hovered||active?1.f:0.f);
        fill({x,sy-16,span,32},fade(menu.accent,.085f*hover),7);
        label(x+11,sy-.4f,text,blend(muted,white,hover),15.2f);
        char hex[8];
        std::snprintf(hex,sizeof(hex),"#%02X%02X%02X",ink&255u,(ink>>8)&255u,(ink>>16)&255u);
        label(edge-46,sy-.2f,hex,secondary,13.2f,1);
        const Rect chip{edge-39,sy-7.5f,15,15};
        fill(chip,ink,4);
        border(chip,4,fade(white,.36f));
        arrow(edge-13,sy,blend(secondary,white,hover));
        if (hit.pressed) {
            if (!i) menu.theme=6;
            openColor(r.x-168,r.y+r.h-260,color);
        }
    }
    line(x+11,y+214,edge-11,y+214,fade(white,.073f));
    constexpr const char* namesOfEffects[]{"Animated stripes","Hover glow","Header logo"};
    bool* effects[]{&menu.stripes,&menu.glow,&menu.showMark};
    for (int i=0;i<3;++i) {
        ImGui::PushID(30+i);
        const float sy=y+270+32*i;
        const auto hit=button("##row",{x,sy-13,span-32,26});
        label(x,sy-.3f,namesOfEffects[i],hit.hovered?white:muted,15.3f);
        toggle(edge-25.6f,sy,*effects[i],menu.accent,hit.pressed);
        ImGui::PopID();
    }
    ImGui::PopID();
}
} // namespace neutron::ui
