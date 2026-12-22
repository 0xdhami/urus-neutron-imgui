#include "ui.hpp"

namespace neutron::ui {
namespace {
constexpr Options mode{"Activation mode",
    {"Hold key","Toggle key","Always active","While aiming","Primary fire","Secondary fire"},
    {Icon::Mouse,Icon::Keyboard,Icon::Lock,Icon::Aim,Icon::Mouse,Icon::Bolt}};
constexpr Options modules{"Active modules",
    {"Aim assistance","Player overlay","Movement","Triggerbot","Profiles","Hotkeys"},
    {Icon::Aim,Icon::Eye,Icon::Run,Icon::Bolt,Icon::Folder,Icon::Keyboard}};
constexpr Options rule{"Engagement rule",
    {"Crosshair proximity","Lowest health","Nearest distance","Threat priority","Visible first","Balanced selection"},
    {Icon::Aim,Icon::Heart,Icon::Pin,Icon::Warning,Icon::Eye,Icon::Grid}};
constexpr Options weapons{"Weapon groups",
    {"Sniper rifles","Submachine guns","Pistols","Rifles","Shotguns","Bows"},
    {Icon::Aim,Icon::Bolt,Icon::Mouse,Icon::Shield,Icon::Grid,Icon::Link}};
constexpr Options profiles{"Active profile",
    {"Competitive","Precision","Balanced","Close quarters","Long range","Streaming"},
    {Icon::Shield,Icon::Aim,Icon::Grid,Icon::Mouse,Icon::Eye,Icon::Save}};
constexpr Options overlay{"Overlay layout",profiles.names,profiles.icons};
constexpr Options profileGroups{"Profile modules",profiles.names,profiles.icons};
constexpr Options info{"Player information",
    {"Nickname","Distance","Health","Armor","Equipment","Status flags"},
    {Icon::User,Icon::Pin,Icon::Heart,Icon::Shield,Icon::Lock,Icon::Warning}};

void binding(float x,float y,Section& page,ImU32 color) {
    label(x,y,"Activation key");
    const auto key=button("##binding",{x,y+10,41,21});
    if (key.pressed) menu.binding=true;
    fill({x,y+10,41,21},fade(dark,.48f),3);
    const char* name=page.key==ImGuiKey_None?"None":ImGui::GetKeyName(page.key);
    if (page.key==ImGuiKey_LeftShift || page.key==ImGuiKey_RightShift) name="Shift";
    label(x+20.5f,y+20,menu.binding?"...":name,menu.binding?color:muted,
        measure(name)>39.f?11.f:14.5f,0.5f);
    fill({x+48,y+10,84,21},fade(dark,.48f),4);
    if (button("Hold",{x+48,y+10,42,21}).pressed) page.hold=true;
    if (button("Toggle",{x+90,y+10,42,21}).pressed) page.hold=false;
    const float pos=animation("##hold",page.hold?0.f:41.f);
    fill({x+49.5f+pos,y+11.5f,40,18},fade(color,.5f),4);
    label(x+69,y+20,"Hold",page.hold?white:secondary,14.7f,.5f);
    label(x+111,y+20,"Toggle",page.hold?secondary:white,14.7f,.5f);
}

void separator(float x,float y,const char* title) {
    label(x,y,title,secondary);
    const ImU32 thin=fade(white,.05f), none=fade(white,0);
    gradient({x+170,y+12,120,1},none,thin,thin,none);
    gradient({x+290,y+12,180,1},thin,none,none,thin);
}
} // namespace

float detailHeight(int card) {
    constexpr float heights[]{456,371,281,322,386,329,282};
    return heights[card];
}

void details(int index, Rect r, ImU32 accent) {
    const int p=menu.page;
    Section& section=menu.current();
    Setting& item=section.cards[index];
    const bool visual=p==2, profile=p==4, keys=p==5;
    const char* title=pages[p].cards[index].title;
    const float a=r.x+19.5f, b=r.x+289.5f;
    auto box=[&](float x,float y,const char* text,int id) {
        check(x,r.y+y,text,item.check[id],accent);
    };
    auto bar=[&](float x,float y,const char* text,int id) {
        slider(x,r.y+y,text,item.number[id],accent);
    };
    auto heading=[&](float y,const char* text) { separator(r.x+15,r.y+y,text); };
    auto single=[&](float x,float y,const Options& opt) { combo(x,r.y+y,opt,section.choice); };
    auto multi=[&](float x,float y,const Options& opt) { combo(x,r.y+y,opt,section.mask,true); };
    auto limits=[&](float y,bool full) {
        heading(y,"Limits");
        box(a,y+30,"Use custom limits",2);
        box(b,y+30,"Use profile defaults",3);
        bar(a,y+53,"Minimum distance",2);
        bar(b,y+53,"Maximum distance",3);
        if (full) {
            bar(a,y+93,"Near threshold",4);
            bar(b,y+93,"Far threshold",5);
            box(a,y+137,"Clamp to valid range",4);
            box(b,y+137,"Apply range hysteresis",5);
            box(a,y+164,"Scale by distance",6);
            box(b,y+164,"Invert distance test",7);
        }
    };
    const char* secondaryCheck=keys?"Prevent repeated actions":profile?"Confirm profile reset":
        visual?"Hide dormant players":p==3?"Remember weapon profile":"Respect weapon cooldown";
    const char* speed=keys?"Hold response speed":profile?"Transition speed":visual?"Fade speed":
        p==3?"Zoom speed":p==1?"Delay adjustment":"Smoothing speed";
    const Options& choice=visual?overlay:profile?profiles:keys?mode:rule;
    const Options& group=visual?info:keys?modules:profile?profileGroups:weapons;

    switch (index) {
    case 0:
        single(a,108,choice);
        multi(b,108,group);
        box(a,161,secondaryCheck,0);
        if (keys) check(b,r.y+161,"Check input state",section.cards[2].on,accent);
        limits(190,true);
        heading(383,"Response");
        bar(a,408,"Ramp-in time",6);
        break;
    case 1:
        bar(a,105,speed,0);
        if (visual) {
            tintPicker(b,r.y+108,"Overlay tint",item.tint);
            bar(a,145,"Overlay opacity",1);
        } else {
            bar(b,105,"Response sensitivity",1);
            box(a,149,secondaryCheck,0);
        }
        heading(190,"Response");
        bar(a,216,"Ramp-in time",2);
        bar(b,216,"Ramp-out time",3);
        bar(a,256,"Minimum response",4);
        bar(b,256,"Maximum response",5);
        box(a,300,"Smooth transitions",2);
        box(b,300,"Keep last stable value",3);
        bar(a,324,"Acceleration",6);
        bar(b,324,"Deceleration",7);
        break;
    case 2:
        check(a,r.y+109,title,item.on,accent);
        box(a,135,secondaryCheck,1);
        if (profile) single(b,108,profiles);
        else multi(b,108,group);
        limits(179,false);
        break;
    case 3:
        check(a,r.y+109,title,item.on,accent);
        single(a,135,choice);
        if (p==1) label(b-4,r.y+102,pages[p].cards[index].description,red,smallSize);
        else if (visual) tintPicker(b,r.y+108,"Highlight color",item.tint);
        else multi(b,108,group);
        heading(195,"Profile and feedback");
        box(a,224,"Validate after switching",0);
        box(b,224,"Allow fallback profile",1);
        bar(a,247,"Switch threshold",0);
        bar(b,247,"Grace period",1);
        box(a,291,"Keep compatible settings",2);
        box(b,291,"Confirm profile changes",3);
        break;
    case 4:
        bar(a,105,visual?"Render distance":profile?"Profile priority":keys?"Input threshold":
            p==3?"Zoom limit":"Distance",0);
        check(a,r.y+149,title,item.on,accent);
        if (profile) single(b,108,profiles);
        else slider(b,r.y+105,speed,section.cards[1].number[0],accent);
        limits(194,true);
        break;
    case 5:
        binding(a-4.5f,r.y+104,section,accent);
        check(a,r.y+151,"Use activation binding",item.on,accent);
        box(b+20,109,secondaryCheck,0);
        if (p==1||p==0) multi(b,135,weapons);
        else slider(b,r.y+133,speed,section.cards[1].number[0],accent);
        heading(201,"Activation");
        box(a,231,"While activation is held",2);
        box(b,231,"Reset on release",3);
        bar(a,254,"Activation delay",2);
        bar(b,254,"Release window",3);
        box(a,298,"Ignore repeated input",4);
        break;
    case 6:
        bar(a,105,visual?"Scale":"Delay",0);
        box(b,108,"Only for this profile",0);
        heading(154,"Response");
        bar(a,180,"Ramp-in time",2);
        bar(b,180,"Ramp-out time",3);
        bar(a,220,"Minimum response",4);
        break;
    }
}

} // namespace neutron::ui
