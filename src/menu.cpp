#include "host.hpp"
#include "ui.hpp"
#include "assets.hpp"

namespace neutron::ui {
Menu menu;

void Menu::record(const std::string& entry) {
    if (!log.empty() && entry==log.front()) return;
    unread=true;
    log.insert(log.begin(),entry);
    if (log.size()>7) log.pop_back();
}
void Menu::favorite(int p,int card) {
    auto& entry=section[p].cards[card];
    entry.favorite=!entry.favorite;
    record(std::string(entry.favorite?"Starred  /  ":"Unstarred  /  ")+pages[p].cards[card].title);
}
void Menu::select(int index, int tab, int card) {
    const int delta=(index-page+9)%6-3;
    if (page!=index) {
        wheelFrom=wheel;
        destination+=delta;
        priorHighlight=highlight;
        railAge=0;
    }
    page=index;
    auto& s=current();
    if (tab!=-1 && tab!=s.tab) {
        s.savedScroll[s.tab]=s.target;
        s.savedExpansion[s.tab]=s.expanded;
        s.tab=tab;
        s.expanded=s.savedExpansion[tab];
        s.target=s.scroll=s.savedScroll[tab];
    }
    if (card>=0) {
        s.expanded=pages[index].cards[card].gear?card:-1;
        focus=card;
    }
    binding=false;
    closing={};
    age=0;
    pop={};
    query[0]=0;
    v.blocked=true;
}

namespace {
void defaults() {
    menu=Menu{};
    for (int p=0;p<6;++p) {
        Section& s=menu.section[p];
        for (int i=0;i<10;++i) {
            auto& state=s.cards[i];
            state.on=pages[p].cards[i].enabled;
            state.check[3]=i!=1&&i!=3;
            state.check[2]=i==5||i==1;
            state.check[1]=i==2;
        }
    }
    auto& aim=menu.section[0];
    auto& trigger=menu.section[1];
    auto& visual=menu.section[2];
    auto& profiles=menu.section[4];
    auto& hotkeys=menu.section[5];
    aim.tab=2;
    trigger.choice=1;
    trigger.key=ImGuiKey_D;
    trigger.mask=7;
    trigger.cards[3].number[0]=17;
    trigger.cards[3].number[1]=85;
    trigger.cards[5].number[2]=85;
    trigger.cards[5].check[4]=true;

    auto& adaptive=visual.cards[1];
    adaptive.tint.w=.86f;
    constexpr float response[]{72,73,69,33,22,33,87,42};
    std::copy_n(response,8,adaptive.number);
    auto& overlay=visual.cards[0];
    overlay.check[2]=overlay.check[6]=true;
    overlay.check[3]=false;
    overlay.number[2]=72; overlay.number[3]=69; overlay.number[4]=67; overlay.number[5]=87;
    visual.cards[2].check[2]=true;
    visual.cards[2].number[2]=86; visual.cards[2].number[3]=77;
    visual.cards[3].check[0]=false;
    visual.cards[3].check[1]=visual.cards[3].check[3]=true;
    visual.cards[3].number[0]=44; visual.cards[3].number[1]=77;
    visual.cards[4].number[0]=13;
    visual.cards[5].number[2]=24; visual.cards[5].number[3]=49;
    visual.cards[6].number[0]=21; visual.cards[6].number[2]=62;
    visual.cards[6].number[3]=61; visual.cards[6].number[4]=25;
    profiles.hold=false;
    profiles.choice=4;
    profiles.key=ImGuiKey_LeftShift;
    profiles.mask=48;
    profiles.cards[2].number[2]=70; profiles.cards[2].number[3]=79;
    profiles.cards[3].check[1]=profiles.cards[3].check[2]=true;
    profiles.cards[3].number[0]=47; profiles.cards[3].number[1]=57;
    auto& priority=profiles.cards[4];
    priority.number[0]=31; priority.number[2]=21; priority.number[3]=13;
    priority.number[4]=39; priority.number[5]=84;
    priority.check[4]=priority.check[5]=true; priority.check[7]=false;
    profiles.cards[6].check[0]=false;
    profiles.cards[6].number[0]=42; profiles.cards[6].number[2]=49;
    profiles.cards[6].number[3]=54; profiles.cards[6].number[4]=32;
    hotkeys.expanded=0;
    hotkeys.choice=1;
    hotkeys.cards[0].check[0]=false;
    hotkeys.cards[0].check[2]=true;
    hotkeys.cards[0].number[6]=73;
    constexpr float hold[]{50,16,69,26,62,76,38,20};
    std::copy_n(hold,8,hotkeys.cards[1].number);
    hotkeys.cards[5].number[2]=86; hotkeys.cards[5].number[3]=28;
    hotkeys.cards[5].check[3]=false;
    menu.palette={{1,.408f,.337f,1},{1,.51f,.451f,1},{1,.569f,.541f,1},{1,.647f,.62f,1},
        {.75f,.17f,.8f,.34f},{.69f,.12f,.77f,.37f},{1,.11f,1,.78f}};
}

void position() {
    const auto& io=ImGui::GetIO();
    v.size=io.DisplaySize;
    const float fit=std::min(v.size.x/(width+32),v.size.y/(height+32));
    const float base=std::min(v.size.x/1920.f,v.size.y/1080.f);
    const float preferred=menu.sizeMode==0?std::max(1.f,base):
        menu.sizeMode==1?std::max(1.08f,1.35f*base):fit;
    const float target=std::min(fit,preferred);
    menu.zoom=menu.zoom<=0?target:approach(menu.zoom,target,21.f);
    const float scale=std::min(menu.zoom,fit);
    if (scale!=v.scale && menu.pop.type!=Layer::Appearance) menu.pop={};
    v.scale=scale;
    const float original=menu.sizeMode==0?1.f:0.f;
    const ImVec2 center{v.size.x*.5f-(390+7.5f*original)*scale,
                        v.size.y*.5f-(261+21*original)*scale};
    if (menu.dragging) {
        if (!ImGui::IsMouseDown(0)) menu.dragging=false;
        else {
            menu.offset.x=menu.savedOffset.x+(io.MousePos.x-menu.dragStart.x)/scale;
            menu.offset.y=menu.savedOffset.y+(io.MousePos.y-menu.dragStart.y)/scale;
        }
    }
    v.origin.x=std::clamp(center.x+menu.offset.x*scale,0.f,v.size.x-width*scale);
    v.origin.y=std::clamp(center.y+menu.offset.y*scale,0.f,v.size.y-height*scale);
    if (!menu.dragging) {
        menu.offset.x=(v.origin.x-center.x)/scale;
        menu.offset.y=(v.origin.y-center.y)/scale;
    }
    v.mouse={(io.MousePos.x-v.origin.x)/scale,(io.MousePos.y-v.origin.y)/scale};
    const float aspect=v.size.x/v.size.y;
    const float u=std::min(1.f,aspect/(16.f/9.f)), w=std::min(1.f,(16.f/9.f)/aspect);
    v.uv0={(1-u)*.5f,(1-w)*.5f};
    v.uv1={1-v.uv0.x,1-v.uv0.y};
}

void panel() {
    const ImVec2 a=v.pos(0,0), b=v.pos(width,height);
    if (menu.sizeMode!=0) {
        // Restrict the shadow to the perimeter to avoid overdraw under the glass.
        for (int i=1;i<=18;++i)
            v.draw->AddRect(v.pos(-float(i),4.f-i),v.pos(width+i,height+4+i),
                fade(dark,.14f*(1-i/19.f)*(1-i/19.f)),(12.f+i)*v.scale,0,2.1f*v.scale);
    }
    v.draw->AddImageRounded(assets::blurred(),a,b,v.uv(a),v.uv(b),IM_COL32_WHITE,12*v.scale);
    const auto glass=ImGui::ColorConvertFloat4ToU32(menu.glass);
    const auto shade=blend(IM_COL32(9,9,9,255),glass|IM_COL32_A_MASK,menu.glass.w*.42f);
    fill({0,0,width,height},fade(shade,188.f/255),12);
    fill({0,0,width,40.5f},IM_COL32(0,0,0,60),12,ImDrawFlags_RoundCornersTop);
    fill({0,484.5f,width,37.5f},IM_COL32(0,0,0,60),12,ImDrawFlags_RoundCornersBottom);
    if (menu.sizeMode!=0) {
        v.draw->AddRect(a,b,fade(white,.11f),12*v.scale,0,v.scale*.8f);
        line(12,40.5f,768,40.5f,fade(white,.05f),.6f);
        line(12,484.5f,768,484.5f,fade(white,.05f),.6f);
    }
}

void mark(float amount) {
    if (amount<=0) return;
    const auto c=fade(blend(menu.accent,white,.23f),amount);
    const ImVec2 outline[]{v.pos(20,11.8f),v.pos(24,13.4f),v.pos(26,22.8f),
        v.pos(30,22.8f),v.pos(32,13.4f),v.pos(36,11.8f),v.pos(34,22),v.pos(28,29),v.pos(22,22)};
    const int start=v.draw->VtxBuffer.Size;
    v.draw->AddConcavePolyFilled(outline,9,c);
    for (int i=start;i<v.draw->VtxBuffer.Size;++i) {
        auto& vertex=v.draw->VtxBuffer[i];
        if (vertex.pos.x>v.pos(29,0).x && vertex.pos.y<v.pos(0,22.5f).y)
            vertex.col=fade(menu.accent,(vertex.col>>24)/255.f);
    }
    v.draw->AddTriangleFilled(v.pos(26,14),v.pos(30,14),v.pos(28,21.5f),fade(white,amount));
}

void bar() {
    const auto drag=button("##drag",{0,0,searchRect.x-6,40.5f},ImGuiMouseCursor_Arrow);
    if (drag.held && !menu.dragging) {
        menu.dragging=true;
        menu.dragStart=ImGui::GetIO().MousePos;
        menu.savedOffset=menu.offset;
    }
    const float logo=animation("##showMark",menu.showMark?1.f:0.f,24.f);
    mark(logo);
    label(24+24*logo,20,"Features",muted,15.3f);
    label(80+24*logo,20,"/",muted,15.3f);
    label(98+24*logo,20,pages[menu.page].name,white,15.3f);
    searchBox();
    constexpr Layer layers[]{Layer::Favorites,Layer::Activity,Layer::Help};
    constexpr Icon actions[]{Icon::Star,Icon::Bell,Icon::Help};
    for (int i=0;i<3;++i) {
        ImGui::PushID(200+i);
        const float x=firstAction+i*33;
        const auto hit=button("##top",{x-13,barCenter-13,26,26});
        const bool active=menu.pop.type==layers[i];
        const float hover=animation("##over",hit.hovered||active?1.f:0.f);
        const float press=animation("##pressed",hit.held?1.f:0.f,28.f);
        circle(x,barCenter,13,blend(fade(dark,.50f),fade(menu.accent,.2f),hover));
        if (hover>.01f)
            v.draw->AddCircle(v.pos(x,barCenter),12.7f*v.scale,fade(menu.accent,.41f*hover),32,v.scale);
        const auto ink=blend(muted,active?blend(menu.accent,white,.27f):white,hover);
        if (i==0) turningGlyph(actions[i],x,barCenter,12.6f-press,ink,hover);
        else glyph(actions[i],x,barCenter,11.5f-press,ink);
        if (i==1 && menu.unread) {
            circle(x+5,barCenter-5,3.25f,IM_COL32(28,26,31,255));
            circle(x+5,barCenter-5,2.25f,menu.accent);
        }
        if (hit.pressed) {
            if (i==0) menu.open(Layer::Favorites,{402,40,294,100});
            if (i==1) {
                menu.unread=false;
                menu.open(Layer::Activity,{436,40,293,63.f+22.f*menu.log.size()});
            }
            if (i==2) menu.open(Layer::Help,{521,40,240,206});
        }
        ImGui::PopID();
    }
    constexpr const char* links[]{"Support","YouTube","Discord","TikTok"};
    constexpr float icons[]{32,134,225,310};
    constexpr float text[]{45,147,238.5f,323};
    for (int i=0;i<4;++i) {
        const auto hit=button(links[i],{icons[i]-9,489,84,28});
        const auto color=blend(muted,white,animation(links[i],hit.hovered?1.f:0.f));
        glyph(static_cast<Icon>(static_cast<int>(Icon::Support)+i),icons[i],503.5f,11.4f,color);
        label(text[i],503,links[i],color,15.8f);
        if (hit.pressed) {
            const bool support=i==0;
            menu.open(Layer::Info,{icons[i]-8,support?277.f:418.f,support?240.f:173.f,support?206.f:65.f});
            menu.pop.info=i;
        }
    }
    const auto appearance=button("##look",appearanceButton);
    const bool active=menu.pop.type==Layer::Appearance || menu.editingTheme();
    const float over=animation("##lookhover",appearance.hovered||active?1.f:0.f);
    fill(appearanceButton,blend(fade(dark,.36f),fade(menu.accent,.14f),over),13);
    v.draw->AddRect(v.pos(588,490),v.pos(716,516),blend(fade(white,.095f),fade(menu.accent,.38f),over),13*v.scale);
    glyph(Icon::Palette,604,503,13.2f,blend(menu.accent,white,.14f));
    label(617,502.7f,"Appearance",blend(muted,white,over),15.1f);
    const float up=1.7f-3.4f*animation("##apOpen",active?1.f:0.f);
    line(696,503+up,699.5f,503-up,muted,1.1f);
    line(699.5f,503-up,703,503+up,muted,1.1f);
    if (appearance.pressed) menu.open(Layer::Appearance,appearanceRect);
    line(727,497,727,509,fade(white,.16f));
    label(763,503,"v1.0",muted,15.7f,1);
}

void navigation() {
    const ImU32 lavender=blend(menu.accent,IM_COL32(145,157,170,255),.36f);
    const int begin=v.draw->VtxBuffer.Size;
    for (int i=0;i<=96;++i) {
        const float y=mix(Orbit::minY,Orbit::maxY,i/96.f);
        v.draw->PathLineTo(v.pos(Orbit::x(y),y));
    }
    v.draw->PathStroke(blend(menu.accent,white,.48f),ImDrawFlags_None,.9f*v.scale);
    for (int i=begin;i<v.draw->VtxBuffer.Size;++i) {
        auto& point=v.draw->VtxBuffer[i];
        const float y=(point.pos.y-v.origin.y)/v.scale;
        const float end=std::min(y-Orbit::minY,Orbit::maxY-y);
        point.col=fade(point.col,.45f*smooth(end/45.f));
    }
    menu.railAge+=dt();
    menu.wheel=mix(menu.destination,menu.wheelFrom,cubicTail(menu.railAge/.328f));
    for (int i=0;i<6;++i)
        menu.highlight[i]=mix(menu.priorHighlight[i],i==menu.page?1.f:0.f,smooth(menu.railAge/.16f));
    const float my=Orbit::selectedY, mx=Orbit::x(my);
    if (menu.glow) {
        for (int i=1;i<=11;++i)
            fill({mx-7.5f-i,my-2.6f-i,15.f+2*i,5.2f+2*i},fade(menu.accent,.032f),3.f+i);
    }
    fill({mx-7.5f,my-2.6f,15,5.2f},blend(menu.accent,white,.27f),2.6f);
    const int base=static_cast<int>(std::floor(menu.wheel));
    for (int j=base-2;j<=base+4;++j) {
        const int page=(j%6+6)%6;
        const float dist=j-menu.wheel;
        const float alpha=smooth(std::min(dist+3,4-dist));
        if (alpha<.001f) continue;
        const float y=Orbit::y(dist);
        const float x=Orbit::x(y)-Orbit::gap;
        const float selected=menu.highlight[page];
        ImGui::PushID(100+(j%12+12)%12);
        const auto hit=button(pages[page].name,{std::max(2.f,x-107),y-21,128,42});
        const float hover=animation(pages[page].name,hit.hovered?1.f:0.f);
        const float w=32+11*selected+3*hover*(1-selected),h=29+4*selected;
        const int first=v.draw->VtxBuffer.Size;
        fill({x-w/2,y-h/2,w,h},blend(fade(dark,.19f+.28f*hover),lavender,selected),h/2);
        glyph(static_cast<Icon>(page),x,y,14.6f,blend(muted,IM_COL32(23,11,31,255),selected));
        label(x-25-6*selected,y-.5f,pages[page].name,
            blend(fade(muted,.93f),white,std::max(hover,selected)),16.45f,1);
        opacity(first,alpha);
        ImGui::PopID();
        if (hit.pressed && page!=menu.page) {
            menu.select(page);
            menu.destination=static_cast<float>(j);
        }
    }
}

void heading() {
    const auto& p=pages[menu.page];
    const float title=smooth(menu.age/.47f);
    const float subtitle=smooth((menu.age-.08f)/.52f);
    label(left-7*(1-title),63,p.name,fade(white,title),24.1f);
    label(left,85-4*(1-subtitle),p.description,fade(secondary,subtitle),smallSize);
    const char* titles[]{"General",p.subtab,"Misc"};
    const int current=menu.current().tab;
    Rect tabs[3]{};
    float right=761.5f;
    for (int i=2;i>=0;--i) {
        const float w=measure(titles[i],15.6f)+21.f;
        tabs[i]={right-w,61.5f,w,22.5f};
        right-=w+5.5f;
    }
    for (int i=0;i<3;++i) {
        const float alpha=smooth((menu.age-.11f-.055f*i)/.43f);
        const int first=v.draw->VtxBuffer.Size;
        const Hit hit=button(titles[i],tabs[i]);
        if (current==i)
            fill(tabs[i],fade(menu.accent,.50f),11.25f);
        else
            fill(tabs[i],fade(dark,.28f*animation(titles[i],hit.hovered?1.f:0.f)),11.25f);
        label(tabs[i].x+tabs[i].w/2,72.4f,titles[i],i==current||hit.hovered?white:muted,15.5f,.5f);
        opacity(first,alpha);
        if (hit.pressed && current!=i) menu.select(menu.page,i);
    }
}

void input() {
    auto& p=menu.pop;
    v.blocked=p.type!=Layer::None;
    if (v.blocked && p.type!=Layer::Dropper && ImGui::IsMouseClicked(0) && !p.rect.contains(v.mouse)) {
        if (p.type!=Layer::Search || !searchOpen.contains(v.mouse)) {
            const bool backToTheme=menu.editingTheme() && appearanceRect.contains(v.mouse);
            const bool sameTool=((p.type==Layer::Appearance || menu.editingTheme()) && appearanceButton.contains(v.mouse)) ||
                (p.type==Layer::Favorites && std::abs(v.mouse.x-firstAction)<=13) ||
                (p.type==Layer::Activity && std::abs(v.mouse.x-firstAction-33)<=13) ||
                (p.type==Layer::Help && std::abs(v.mouse.x-firstAction-66)<=13);
            menu.dismiss();
            if (!backToTheme && p.type==Layer::Appearance) p={};
            // Allow a direct click between tools while keeping the cards underneath blocked.
            if (!sameTool && (v.mouse.y<40.5f || appearanceButton.contains(v.mouse))) v.blocked=false;
        }
    }
    if (menu.binding) {
        for (int k=ImGuiKey_NamedKey_BEGIN;k<ImGuiKey_MouseLeft;++k) {
            auto key=static_cast<ImGuiKey>(k);
            if (!ImGui::IsKeyPressed(key,false)) continue;
            menu.current().key=key==ImGuiKey_Backspace?ImGuiKey_None:key;
            menu.binding=false;
            menu.record(std::string("Activation key   ")+ImGui::GetKeyName(key));
            break;
        }
        if (ImGui::IsMouseClicked(0)) menu.binding=false;
    } else if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Insert,false)) {
        menu.visible=!menu.visible;
        p={};
    }
}
} // namespace
} // namespace neutron::ui

namespace neutron {
bool initialize(ID3D11Device* device) {
    ui::defaults();
    if (!assets::load(device) || !ui::buildDecoration()) return false;
    assets::finishAtlas();
    return finishIcons();
}
bool escape() {
    using namespace ui;
    if (menu.binding) { menu.binding=false; return true; }
    if (menu.pop.type==Layer::Dropper) { menu.pop.type=Layer::Color; return true; }
    if (menu.pop.type==Layer::None) return false;
    menu.dismiss();
    return true;
}
void frame() {
    using namespace ui;
    if (ImGui::GetIO().DisplaySize.x<1 || ImGui::GetIO().DisplaySize.y<1) return;
    position();
    ImGui::GetBackgroundDrawList()->AddImage(assets::scene(),{0,0},v.size,v.uv0,v.uv1);
    ImGui::SetNextWindowPos({0,0});
    ImGui::SetNextWindowSize(v.size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
    ImGui::Begin("##NEUTRON",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
        ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollWithMouse|
        ImGuiWindowFlags_NoBringToFrontOnFocus);
    v.draw=ImGui::GetWindowDrawList();
    input();
    menu.reveal=approach(menu.reveal,menu.visible?1.f:0.f,24.f);
    if (menu.reveal>0) {
        const int first=v.draw->VtxBuffer.Size;
        if (!menu.visible) v.blocked=true;
        const ImU32 desired=menu.theme==6?
            blend(purple,ImGui::ColorConvertFloat4ToU32(menu.custom)|IM_COL32_A_MASK,menu.custom.w):
            accents[menu.theme];
        const auto goal=ImGui::ColorConvertU32ToFloat4(desired);
        auto& color=menu.liveAccent;
        color.x=approach(color.x,goal.x,23.f);
        color.y=approach(color.y,goal.y,23.f);
        color.z=approach(color.z,goal.z,23.f);
        menu.accent=ImGui::ColorConvertFloat4ToU32(color);
        menu.age+=dt();
        panel();
        assets::beginTextPass(v.draw);
        bar();
        navigation();
        heading();
        cards();
        drawPopup();
        assets::endTextPass(v.draw);
        opacity(first,menu.reveal);
    }
    ImGui::End();
    ImGui::PopStyleVar();
}
void shutdown() {
    assets::release();
}
} // namespace neutron
