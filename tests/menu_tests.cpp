#include "host.hpp"
#include "ui.hpp"
#include <windows.h>
#include <d3d11.h>
#include <wrl/client.h>
#include <iostream>
#include <stdexcept>

namespace {
using namespace neutron::ui;
using Microsoft::WRL::ComPtr;

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void frames(int count=1) {
    for (int i=0;i<count;++i) {
        ImGui::NewFrame();
        neutron::frame();
        ImGui::Render();
        require(ImGui::GetDrawData()->TotalVtxCount>0,"Blank frame");
    }
}

void move(float x, float y) {
    const auto p=v.pos(x,y);
    ImGui::GetIO().AddMousePosEvent(p.x,p.y);
    frames();
}
void click(float x, float y, int button=0) {
    move(x,y);
    ImGui::GetIO().AddMouseButtonEvent(button,true);
    frames();
    ImGui::GetIO().AddMouseButtonEvent(button,false);
    frames(2);
}
void key(ImGuiKey code) {
    ImGui::GetIO().AddKeyEvent(code,true);
    frames();
    ImGui::GetIO().AddKeyEvent(code,false);
    frames(2);
}

void checkLayout() {
    const auto& s=menu.current();
    for (int i=0;i<10;++i) {
        const Rect a=s.cards[i].box;
        const auto& card=neutron::pages[menu.page].cards[i];
        require(a.x>=left-.01f && a.right()<=left+contentWidth+1,"Column margin");
        require(a.y>=top-.01f,"Header overlap");
        require(measure(card.title)+39.f+(card.gear?68.f:46.f)<=cardWidth,"Title touches controls");
        for (int j=i+1;j<10;++j) {
            const Rect b=s.cards[j].box;
            const bool separate=b.x-a.right()>8 || a.x-b.right()>8 ||
                                b.y-a.bottom()>8 || a.y-b.bottom()>8;
            require(separate,"Card gap fell below 8 px");
        }
    }
}

float favoriteAngle() {
    const auto center=v.pos(firstAction,barCenter);
    const ImDrawVert* corner=nullptr;
    // A horizontal atlas edge gives the glyph angle even if the draw order changes.
    for (const auto* list:ImGui::GetDrawData()->CmdLists) {
        for (const auto& vertex:list->VtxBuffer) {
            const float x=vertex.pos.x-center.x, y=vertex.pos.y-center.y;
            if (x*x+y*y>121.f*v.scale*v.scale || (vertex.col>>24)<220) continue;
            if (!corner) corner=&vertex;
            else if (vertex.uv.y==corner->uv.y && vertex.uv.x!=corner->uv.x) {
                const float sign=vertex.uv.x>corner->uv.x?1.f:-1.f;
                return std::atan2(sign*(vertex.pos.y-corner->pos.y),sign*(vertex.pos.x-corner->pos.x));
            }
        }
    }
    throw std::runtime_error("Missing favorites glyph");
}

void checkMotion() {
    auto& io=ImGui::GetIO();
    for (int hz : {60,120,144,240,360}) {
        io.DeltaTime=1.f/hz;
        menu.select(1,0);
        auto& section=menu.current();
        section.expanded=-1;
        section.scroll=section.target=0;
        frames(hz*2);
        move(firstAction,barCenter);
        const int hoverTicks=hz/20;
        frames(hoverTicks-1);
        const float expected=.7f*(1.f-std::exp(-18.f*hoverTicks*io.DeltaTime));
        require(std::abs(favoriteAngle()-expected)<.002f,"Favorite hover easing");
        frames(hz/2);
        require(std::abs(favoriteAngle()-.7f)<.001f,"Favorite hover angle");
        move(280,barCenter);
        frames(hz/2);
        require(std::abs(favoriteAngle())<.001f,"Favorite hover return");
        section.expanded=1;
        const int ticks=static_cast<int>(std::round(hz*.2f));
        frames(ticks);
        const auto& box=section.cards[1].box;
        require(std::abs((left+280.5f-box.x)-160)<4,"200 ms card travel");
        section.expanded=-1;
        frames(1);
        require(box.x>left+120,"Reversing expansion jumps");
        frames(hz/2);
        checkLayout();
        const auto start=menu.wheel;
        menu.select(2,0);
        frames(static_cast<int>(std::round(hz*.1f)));
        require(std::abs(menu.wheel-start-.664f)<.024f,"100 ms rail position");
        frames(hz/3);
        require(menu.wheel==menu.destination && menu.highlight[2]==1.f,"Rail did not settle");
    }
    io.DeltaTime=1.f/60;
}

void exercise() {
    auto& io=ImGui::GetIO();
    io.DisplaySize={1920,1080};
    io.DeltaTime=1.f/60;
    io.IniFilename=nullptr;
    frames(5);
    auto& trigger=menu.current();
    require(menu.page==1 && trigger.tab==0,"Opening tab");
    checkLayout();
    for (int i=0;i<3;++i) {
        const float topY=Orbit::y(float(i-2)),bottomY=Orbit::y(float(3-i));
        const float offset=i*Orbit::pitch;
        require(std::abs(Orbit::x(Orbit::selectedY-offset)-Orbit::x(Orbit::selectedY+offset))<.001f,
                "Curve is not centered on its marker");
        require(std::abs((topY-40.5f)-(484.5f-bottomY))<.001f,"Uneven sidebar padding");
    }
    click(282,131,1);
    require(trigger.cards[0].favorite,"Star a card");
    click(683,20);
    require(menu.pop.type==Layer::Favorites,"Favorites menu");
    click(menu.pop.rect.right()-26,menu.pop.rect.y+65);
    require(!trigger.cards[0].favorite,"Unstar a card");
    require(neutron::escape(),"Close favorites");
    click(454,161);
    require(trigger.cards[0].favorite && trigger.expanded==-1,"Card star hit area");
    click(454,161);
    require(!trigger.cards[0].favorite,"Unstar on card");
    click(734,134);
    require(trigger.cards[1].on,"Switch click");
    click(706,251);
    frames(48);
    require(trigger.expanded==3,"Gear click");
    checkLayout();
    auto& caution=trigger.cards[3];
    float y=caution.box.y-trigger.scroll;
    click(241,y+109);
    require(caution.on,"Linked checkbox");
    click(380,y+156);
    require(menu.pop.type==Layer::Select,"Single-select dropdown");
    click(menu.pop.rect.x+42,menu.pop.rect.y+123);
    require(trigger.choice==4 && menu.pop.type==Layer::Select,"Single-select choice");
    require(neutron::escape(),"Dismiss single-select");
    move(354,300);
    io.AddMouseWheelEvent(0,-1);
    frames(36);
    require(std::abs(trigger.scroll-64)<.25f,"Wheel step");
    y=caution.box.y-trigger.scroll;
    click(351,y+264);
    require(std::abs(caution.number[0]-50)<2,"Slider");
    click(706,y+24);
    frames(45);
    require(trigger.expanded==-1,"Collapse");
    move(377,200);
    io.AddMouseWheelEvent(0,-6);
    frames(48);
    require(trigger.scroll>150 && trigger.cards[9].box.bottom()-trigger.scroll<clipBottom,"Scrolling");
    click(706,trigger.cards[5].box.y-trigger.scroll+24);
    frames(48);
    require(trigger.expanded==5,"Open key binding");
    y=trigger.cards[5].box.y-trigger.scroll;
    click(239,y+124);
    require(menu.binding,"Start key capture");
    key(ImGuiKey_K);
    require(trigger.key==ImGuiKey_K && !menu.binding,"Keyboard input");
    click(664,74);
    frames(45);
    require(trigger.tab==1,"Second tab");
    click(737,74);
    frames(45);
    require(trigger.tab==2,"Misc tab");
    click(116,95);
    frames(48);
    require(menu.page==5 && menu.current().expanded==0,"Sidebar");
    click(555,240);
    require(menu.pop.type==Layer::Multi,"Multi-select dropdown");
    const int mask=menu.current().mask;
    click(menu.pop.rect.x+60,menu.pop.rect.y+21);
    require(menu.current().mask==(mask^1),"Multi-select choice");
    require(neutron::escape(),"Dismiss dropdown");
    frames();
    click(571,20);
    io.AddInputCharactersUTF8("adaptive sizing");
    frames(3);
    require(menu.pop.type==Layer::Search,"Search field");
    click(menu.pop.rect.x+50,menu.pop.rect.y+65);
    frames(55);
    require(menu.page==2 && menu.current().expanded==1,"Search result");
    click(735,218);
    require(menu.pop.type==Layer::Color,"Color popover");
    const auto palette=menu.pop.rect;
    click(palette.x+75,palette.y+75);
    require(menu.pop.brightness>.50f&&menu.pop.brightness<.58f,"Saturation and value");
    click(palette.x+86,palette.y+186);
    require(menu.pop.tint->w>.50f && menu.pop.tint->w<.58f,"Alpha slider");
    click(palette.x+79,palette.y+239);
    require(menu.palette.size()==8,"Save swatch");
    click(palette.x+79,palette.y+239,1);
    require(menu.palette.size()==7,"Remove swatch");
    require(neutron::escape(),"Dismiss color popover");
    frames(2);
    const ImVec2 start=v.origin;
    move(280,19);
    io.AddMouseButtonEvent(0,true);
    frames(2);
    move(392,79);
    io.AddMouseButtonEvent(0,false);
    frames(2);
    require(std::abs(v.origin.x-start.x-112*v.scale)<=1 &&
            std::abs(v.origin.y-start.y-60*v.scale)<=1,"Drag panel");
    click(660,503);
    require(menu.pop.type==Layer::Appearance,"Appearance controls");
    const float panel=appearanceRect.y;
    click(540,panel+92);
    frames(42);
    require(menu.sizeMode==0 && v.scale==1.f,"Original size");
    click(598,panel+155);
    require(menu.theme==2,"Accent choice");
    click(731,panel+197);
    require(menu.theme==6 && menu.pop.tint==&menu.custom,"Custom accent picker");
    click(menu.pop.rect.x+117,menu.pop.rect.y+55);
    require(menu.custom.x<.8f,"New accent");
    require(neutron::escape(),"Dismiss custom color");
    frames();
    require(menu.pop.type==Layer::Appearance,"Return to the theme");
    click(731,panel+231);
    require(menu.pop.tint==&menu.glass,"Glass tint picker");
    click(menu.pop.rect.x+77,menu.pop.rect.y+45);
    require(menu.glass.x>.6f,"New tint");
    require(neutron::escape(),"Dismiss tint picker");
    frames();
    click(731,panel+270);
    const float frozen=menu.stripeOffset;
    frames(15);
    require(!menu.stripes && menu.stripeOffset==frozen,"Pause stripe animation");
    click(731,panel+334);
    require(!menu.showMark,"Hide logo");
    click(720,panel+23);
    frames(42);
    require(menu.sizeMode==1 && v.scale==1.35f && menu.stripes && menu.theme==0 && menu.showMark,"Reset style");
    click(660,503);
    require(menu.pop.type==Layer::None,"Toggle appearance closed");
    io.AddKeyEvent(ImGuiMod_Ctrl,true);
    key(ImGuiKey_F);
    io.AddKeyEvent(ImGuiMod_Ctrl,false);
    frames(3);
    require(menu.pop.type==Layer::Search,"Keyboard search");
    io.AddInputCharactersUTF8("adaptive");
    frames(3);
    require(std::string_view(menu.query)=="adaptive","Search text");
    key(ImGuiKey_DownArrow);
    require(menu.pop.row==1,"Select next search result");
    key(ImGuiKey_Enter);
    frames(50);
    require(menu.page==1 && menu.current().expanded==1 && menu.pop.type==Layer::None,"Keyboard jump");
    click(463,20);
    io.AddInputCharactersUTF8("not a feature");
    frames(8);
    require(menu.pop.type==Layer::Search && menu.pop.rect.h<130,"Empty search");
    click(645,20);
    frames(4);
    require(!menu.query[0] && menu.pop.type==Layer::Search,"Clear search");
    require(neutron::escape(),"Dismiss search");
    frames(4);
    key(ImGuiKey_Insert);
    require(!menu.visible,"Hide menu");
    key(ImGuiKey_Insert);
    require(menu.visible,"Show menu");
    checkMotion();
    for (const auto size:{ImVec2{1280,720},ImVec2{1920,1080},ImVec2{2560,1440},
                          ImVec2{3840,2160},ImVec2{760,500}}) {
        io.DisplaySize=size;
        frames(40);
        require(v.origin.x>=0 && v.origin.y>=0 && v.pos(width,height).x<=size.x &&
                v.pos(width,height).y<=size.y,"Panel outside viewport");
        for (int p=0;p<6;++p) {
            menu.select(p,0);
            frames(40);
            checkLayout();
            for (int i=0;i<7;++i) {
                menu.current().expanded=i;
                menu.focus=i;
                frames(46);
                checkLayout();
            }
        }
    }
    require(!neutron::escape(),"Exit on escape");
}
}

int main() {
    if (FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 1;
    ComPtr<ID3D11Device> device;
    ImGui::CreateContext();
    int result=0;
    try {
        require(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,
            D3D11_SDK_VERSION,&device,nullptr,nullptr)),"D3D11 WARP");
        require(neutron::initialize(device.Get()),"Asset initialization");
        exercise();
        std::cout<<"Input, layout, and scale checks passed.\n";
    } catch (const std::exception& error) {
        std::cerr<<error.what()<<" at frame "<<ImGui::GetFrameCount()<<"\n";
        result=1;
    }
    neutron::shutdown();
    ImGui::DestroyContext();
    device.Reset();
    CoUninitialize();
    return result;
}
