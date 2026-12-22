#include "ui.hpp"
#include "assets.hpp"

namespace neutron::ui {
namespace {
ImVec2 glowStart,glowStep;
constexpr int glowW=142,glowH=58;
constexpr float period=12.7f, drift=16.4f;
constexpr int density=2, textureW=(glowW+14)*density, textureH=glowH*density;
constexpr Icon titles[]{Icon::Aim,Icon::Chart,Icon::Eye,Icon::Grid,Icon::Ruler,
                        Icon::Mouse,Icon::Chart,Icon::Gear,Icon::Clock,Icon::Folder};
constexpr Icon tags[]{Icon::Funnel,Icon::Chart,Icon::Filter,Icon::Sort,Icon::Ruler,
                      Icon::Keyboard,Icon::Chart,Icon::Gear,Icon::Clock,Icon::Folder};

struct Caption {
    std::array<std::string_view,4> lines{};
    int count=0;
    float singleWidth;
    explicit Caption(std::string_view text) : singleWidth(measure(text,smallSize)) {
        while (!text.empty() && count<4) {
            size_t end=text.size();
            while (measure(text.substr(0,end),smallSize)>241.f) {
                const size_t pos=text.rfind(' ',end-1);
                if (pos==text.npos || pos==0) break;
                end=pos;
            }
            lines[count++]=text.substr(0,end);
            text.remove_prefix(std::min(text.size(),end+1));
        }
    }
    float height() const { return 96.8f+11.25f*(count-1); }
};

// Using a cached wrap keeps a fractional-pixel resize from rearranging both columns.
const Caption& caption(int page,int i) {
    static const auto all=[] {
        std::vector<Caption> out;
        for (const auto& p:pages)
            for (const auto& card:p.cards) out.emplace_back(card.description);
        return out;
    }();
    return all[page*10+i];
}

constexpr float columnPitch=280.5f;
using Order=std::array<int,10>;
struct Grid {
    Order order;
    std::array<Rect,10> boxes{};
    float bottom;

    Grid(Order ids,int count,int expanded) : order(ids) {
        const auto last=order.begin()+count;
        const auto found=std::find(order.begin(),last,expanded);
        if (found!=last && (found-order.begin())%2==1) std::iter_swap(found,found-1);
        float columns[2]{top,top};
        int column=0;
        for (int n=0;n<count;++n) {
            const int i=order[n];
            if (expanded==i) {
                boxes[i]={left,std::max(columns[0],columns[1]),contentWidth,detailHeight(i)};
                columns[0]=columns[1]=boxes[i].bottom()+9;
                column=0;
            } else {
                boxes[i]={left+columnPitch*column,columns[column],cardWidth,caption(menu.page,i).height()};
                columns[column]=boxes[i].bottom()+9;
                column=1-column;
            }
        }
        bottom=std::max(columns[0],columns[1])-9;
    }
};

void reflow(Section& section,const Order& ids,int count,const Grid& target) {
    bool moving=false;
    for (int n=0;n<count;++n) {
        auto& card=section.cards[ids[n]];
        const bool wide=ids[n]==section.expanded;
        const bool init=card.box.w==0 || menu.age<=dt()+.0001f;
        card.open=init?(wide?1.f:0.f):limit(card.open+dt()/(wide?.53f:-.34f));
        moving|=card.open>0 && card.open<1;
    }
    // Sample both directions on one timeline so reversing midway keeps the current pose.
    auto boxes=moving?Grid(ids,count,-1).boxes:target.boxes;
    if (moving) for (int n=0;n<count;++n) {
        const int i=ids[n];
        const float t=section.cards[i].open;
        if (t==0) continue;
        const auto& goal=i==section.expanded?target:Grid(ids,count,i);
        // In the reference, neighboring rows move first, then the panel widens and grows.
        const float row=smooth(t/.71f);
        const float slide=smooth((t-.045f)/.61f);
        const float grow=smooth((t-.255f)/.61f);
        for (int j=0;j<count;++j) {
            auto& b=boxes[ids[j]];
            const auto& end=goal.boxes[ids[j]];
            b={mix(b.x,end.x,slide),mix(b.y,end.y,row),mix(b.w,end.w,slide),mix(b.h,end.h,grow)};
        }
    }
    for (int n=0;n<count;++n) section.cards[ids[n]].box=boxes[ids[n]];
}

} // namespace

void cornerStripes(Rect r, ImU32 accent, float intensity) {
    // Scroll the UVs under a stationary falloff so the glow stays anchored to the corner.
    const float phase=menu.stripeOffset;
    const int first=v.draw->VtxBuffer.Size;
    const float start=r.right()-glowW;
    auto uv=[&](float x,float y) {
        return ImVec2{glowStart.x+glowStep.x*(x+phase),glowStart.y+glowStep.y*y};
    };
    for (int part=0;part<9;++part) {
        const float a=glowW*part/9.f,b=glowW*(part+1)/9.f;
        const int begin=v.draw->VtxBuffer.Size;
        v.draw->AddImageRounded(ImGui::GetIO().Fonts->TexID,
            v.pos(start+a,r.y),v.pos(start+b,r.y+glowH),uv(a,0),uv(b,glowH),
            accent,part==8?5.2f*v.scale:0.f,ImDrawFlags_RoundCornersTopRight);
        if (part==8) {
            // Only the outer corner needs coverage. Join the inner edge without an AA seam.
            const float edge=v.pos(start+a,0).x;
            for (int i=begin;i<v.draw->VtxBuffer.Size;++i) {
                auto& vertex=v.draw->VtxBuffer[i];
                if (std::abs(vertex.pos.x-edge)<.7f) {
                    vertex.pos.x=edge;
                    vertex.uv.x=uv(a,0).x;
                }
            }
        }
    }
    for (int i=first;i<v.draw->VtxBuffer.Size;++i) {
        auto& vertex=v.draw->VtxBuffer[i];
        const float x=(vertex.pos.x-v.origin.x)/v.scale-start;
        vertex.col=fade(vertex.col,smooth(x/glowW)*intensity);
    }
}

namespace {
void showCard(int i, Rect r, bool expanded, float elapsed) {
    Section& section=menu.current();
    Setting& state=section.cards[i];
    const auto& info=pages[menu.page].cards[i];
    const auto accent=info.warning?red:menu.accent;
    const bool hover=!v.blocked && r.contains(v.mouse) && v.mouse.y>clipTop && v.mouse.y<clipBottom;
    state.hover=approach(state.hover,hover?1.f:0.f);
    const float settle=1-smooth(elapsed/.54f);
    const Rect shell{r.x+5*settle,r.y+21*settle,r.w-10*settle,r.h-4*settle};
    fill(shell,fade(IM_COL32_BLACK,.245f+state.hover*.04f),5.2f);
    cornerStripes(shell,accent,1-.28f*state.open);
    if (menu.glow && state.hover>.005f) {
        v.draw->AddRect(v.pos(shell.x,shell.y),v.pos(shell.right(),shell.bottom()),
                         fade(accent,.28f*state.hover),5.2f*v.scale,0,.9f*v.scale);
        fill(shell,fade(accent,.038f*state.hover),5.2f);
    }
    clip(shell);
    const float slide=cubicTail(elapsed/.388f);
    const float x=r.x,y=shell.y,end=r.right()+170*slide;
    const float titleX=x-198*slide;
    const float tagY=r.y+220*cubicTail(elapsed/.542f);
    const float descriptionY=r.y+280*cubicTail(elapsed/.558f);
    const auto type=info.warning?Icon::Warning:(menu.page==5&&i==0?Icon::Keyboard:titles[i]);
    glyph(type,titleX+22.2f,y+23.8f,14,accent);
    label(titleX+38.7f,y+22.3f,info.title);
    const float w=measure(info.tag,tagSize)+28;
    clip({shell.x,shell.y,shell.w,expanded?96.f:shell.h});
    fill({x+15,tagY+41.8f,w,19.2f},fade(accent,.052f),3);
    glyph(info.warning?Icon::Warning:tags[i],x+26.9f,tagY+51.6f,11,accent);
    label(x+37.4f,tagY+50.6f,info.tag,blend(accent,white,.09f),tagSize);
    const auto& desc=caption(menu.page,i);
    if (desc.singleWidth<=r.w-30) label(x+15,descriptionY+74.5f,info.description,secondary,smallSize);
    else for (int j=0;j<desc.count;++j)
        label(x+15,descriptionY+74.5f+12.4f*j,desc.lines[j],secondary,smallSize);
    unclip();

    const auto head=button("##head",{x,y,r.w-(info.gear?67:45),expanded?87.f:r.h});
    // Align the star with the switch center and the badge baseline on every card.
    const float starX=end-27.2f, starY=tagY+51.4f;
    const auto pin=button("##star",{starX-12,starY-11,24,22});
    const float star=state.favorite?1.f:state.hover;
    const float over=animation("##starHover",pin.hovered?1.f:0.f);
    if (star>.01f) {
        circle(starX,starY,10,fade(menu.accent,.16f*over));
        const auto ink=state.favorite?menu.accent:blend(fade(secondary,.75f),white,over);
        turningGlyph(Icon::Star,starX,starY,12.4f,fade(ink,star),over);
    }
    const bool favorite=pin.pressed || (head.hovered&&ImGui::IsMouseClicked(1));
    if (favorite) menu.favorite(menu.page,i);
    const bool headerPressed=head.pressed&&!favorite;
    const bool previous=state.on;
    if (info.gear) {
        const auto gear=button("##gear",{end-66,y+12,22,24});
        const float light=animation("##light",gear.hovered||expanded?1.f:0.f);
        fill({end-64,y+15,18,18},fade(dark,.16f+.18f*light),5);
        turningGlyph(Icon::Gear,end-55,y+24,11.4f,fade(white,.59f+.39f*light),light);
        if (gear.pressed||headerPressed) {
            section.expanded=expanded?-1:i;
            menu.binding=false;
            if (!expanded && r.y<top) menu.focus=i;
        }
    }
    toggle(end-40,y+24,state.on,accent,!info.gear&&headerPressed);
    if (state.on!=previous)
        menu.record(std::string(info.title)+(state.on?" enabled":" disabled"));

    const float reveal=smooth((state.open-.68f)/.32f)*smooth((elapsed-.24f)/.26f);
    if (reveal>0 && info.gear) {
        const int first=v.draw->VtxBuffer.Size;
        const bool wasBlocked=v.blocked;
        if (!expanded || reveal<.6f) v.blocked=true;
        r.y+=3.f*(1-reveal);
        details(i,r,accent);
        v.blocked=wasBlocked||menu.pop.type!=Layer::None;
        opacity(first,reveal);
    }
    unclip();
}

void scrollBar(Section& s, float maxScroll) {
    if (maxScroll<=0) return;
    const Rect area{left-4,clipTop,565,clipBottom-clipTop};
    if (!v.blocked && area.contains(v.mouse))
        s.target-=ImGui::GetIO().MouseWheel*64.f;
    const float trackH=area.h, barH=trackH*trackH/(trackH+maxScroll);
    const auto bar=button("##scroll",{762,clipTop,9,trackH},ImGuiMouseCursor_ResizeNS);
    if (bar.held) {
        if (!menu.scrolling) {
            menu.scrolling=true;
            float offset=v.mouse.y-clipTop-s.scroll*(trackH-barH)/maxScroll;
            menu.scrollStart=offset>=0 && offset<=barH?offset:barH*.5f;
        }
        s.target=maxScroll*limit((v.mouse.y-clipTop-menu.scrollStart)/(trackH-barH));
        s.scroll=s.target;
    } else menu.scrolling=false;
    s.target=std::clamp(s.target,0.f,maxScroll);
    const float y=clipTop+limit(s.scroll/maxScroll)*(trackH-barH);
    fill({764,clipTop,3.3f,trackH},fade(dark,.23f),1.6f);
    const float intensity=animation("##scrolling",bar.hovered||bar.held?.87f:
        std::abs(s.target-s.scroll)>1.f?.42f:.045f,9);
    fill({764,y,3.3f,barH},fade(menu.accent,intensity),1.6f);
}

// A single continuous gradient avoids bands at fractional display scales.
void edgeFade(float y,bool bottom) {
    const float length=bottom?23.f:16.f;
    const auto a=v.pos(left-1,y), b=v.pos(left+contentWidth+1,y+length);
    const int first=v.draw->VtxBuffer.Size;
    v.draw->AddImage(assets::blurred(),a,b,v.uv(a),v.uv(b),IM_COL32(75,75,75,255));
    for (int i=first;i<v.draw->VtxBuffer.Size;++i) {
        auto& point=v.draw->VtxBuffer[i];
        if ((point.pos.y==a.y)==bottom) point.col=fade(point.col,0);
    }
    const auto shade=fade(ImGui::ColorConvertFloat4ToU32(menu.glass)|IM_COL32_A_MASK,.31f*menu.glass.w);
    const auto clear=fade(shade,0);
    const auto from=bottom?clear:shade,to=bottom?shade:clear;
    gradient({left-1,y,contentWidth+2,length},from,from,to,to);
}
} // namespace

bool buildDecoration() {
    // The extra period on the right lets the sampler wrap at fractional pixels.
    ImFontAtlas& atlas=*ImGui::GetIO().Fonts;
    const int id=atlas.AddCustomRectRegular(textureW,textureH);
    if (!atlas.Build()) return false;
    unsigned char* pixels=nullptr;
    int w=0,h=0;
    atlas.GetTexDataAsAlpha8(&pixels,&w,&h);
    const auto* rect=atlas.GetCustomRectByIndex(id);
    if (!pixels || !rect || !rect->IsPacked()) return false;
    for (int y=0;y<textureH;++y) {
        for (int x=0;x<textureW;++x) {
            const float dx=(x+.5f)/density,dy=(y+.5f)/density;
            const float d=std::abs(std::remainder(dx+dy,period));
            const float stripe=smooth((2.65f-d)*.8f);
            const float amount=(.226f+.175f*stripe)*limit(1-dy/glowH);
            pixels[(rect->Y+y)*w+rect->X+x]=static_cast<unsigned char>(255.f*amount);
        }
    }
    ImVec2 glowEnd;
    atlas.CalcCustomRectUV(rect,&glowStart,&glowEnd);
    glowStep={float(density)/w,float(density)/h};
    return true;
}

void cards() {
    if (menu.stripes) menu.stripeOffset=std::fmod(menu.stripeOffset+drift*dt(),period);
    Section& s=menu.current();
    const int tab=s.tab;
    Order ids{};
    int count=0;
    for (int i=0;i<10;++i) {
        const bool show=tab==0 || (tab==1 && (i<=1||i==3||i==6||i==7))
                               || (tab==2 && (i==4||i==5||i>=8));
        if (show) ids[count++]=i;
    }

    ImGui::PushID(menu.page);
    const Grid grid(ids,count,s.expanded);
    const auto& order=grid.order;
    const auto& target=grid.boxes;
    reflow(s,ids,count,grid);
    const float maxScroll=std::max(0.f,grid.bottom+16-clipBottom);
    if (menu.focus>=0) {
        const auto& box=target[menu.focus];
        if (box.y-s.scroll<top || box.bottom()-s.scroll>clipBottom-8)
            s.target=box.y-top;
        menu.focus=-1;
    }
    scrollBar(s,maxScroll);
    s.target=std::clamp(s.target,0.f,maxScroll);
    s.scroll=approach(s.scroll,s.target,12.4f);
    if (std::abs(s.target-s.scroll)*v.scale<.25f) s.scroll=s.target;
    clip({left-1,clipTop,contentWidth+2,clipBottom-clipTop});
    const int expanded=s.expanded;
    for (int pass=0;pass<3;++pass) {
        for (int n=0;n<count;++n) {
            const int i=order[n];
            const bool wide=expanded==i;
            auto& card=s.cards[i];
            if (pass!=(wide?2:card.open>0?1:0)) continue;
            const float elapsed=menu.age-.100f*n;
            const float enter=smooth(elapsed/.225f);
            // Hide crossing labels at the center of a column swap.
            const float side=std::abs(2*(card.box.x-left)/columnPitch-1);
            const float visibility=card.open>0?1.f:smooth((side-.2f)/.8f);
            Rect r=card.box;
            r.y-=s.scroll;
            if (r.bottom()<=clipTop || r.y>=clipBottom || enter==0 || visibility==0) continue;
            ImGui::PushID(i);
            const int first=v.draw->VtxBuffer.Size;
            const bool blocked=v.blocked;
            if (visibility<.9f || enter<.7f) v.blocked=true;
            showCard(i,r,wide,elapsed);
            v.blocked=blocked||menu.pop.type!=Layer::None;
            opacity(first,enter*visibility);
            ImGui::PopID();
        }
    }
    if (s.scroll>.5f) edgeFade(clipTop,false);
    if (s.scroll<maxScroll-.5f) edgeFade(clipBottom-23,true);
    unclip();
    ImGui::PopID();
}
} // namespace neutron::ui
