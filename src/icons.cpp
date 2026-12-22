#include "icons.hpp"
#include <algorithm>
#include <array>

namespace neutron {
namespace {
// The subset keeps the original Remix Icon codepoints from the ff0l catalog.
constexpr ImWchar codepoints[]{
    0xf3b1,0xed3c,0xecb4,0xf0a4,0xed55,0xee74,0xf0d1,0xef93,0xf044,0xec0d,0xf2d4,
    0xec37,0xf372,0xf0e5,0xeeaa,0xea41,0xf0a0,0xef7c,0xed26,0xf160,0xf20e,0xec17,
    0xea20,0xf103,0xeb7a,0xea4e,0xea12,0xeb98,0xec29,0xeecd,0xeeb2,0xefc4,
    0xf0b2,0xedce,0xed27,0xf530,0xf186,0xee0e,0xef09,0xf25f,0xf3b3
};
static_assert(std::size(codepoints)==static_cast<int>(Icon::Focus)+1);
struct Shape {
    ImVec2 extent, uv0, uv1;
};
std::array<Shape,std::size(codepoints)> shapes{};
ImFont* face=nullptr;
}
bool loadIconFont(void* bytes,int length) {
    static ImVector<ImWchar> ranges;
    ranges.clear();
    ImFontGlyphRangesBuilder builder;
    for (auto glyph:codepoints) builder.AddChar(glyph);
    builder.BuildRanges(&ranges);
    ImFontConfig config;
    config.FontDataOwnedByAtlas=false;
    config.RasterizerDensity=4;
    config.OversampleH=config.OversampleV=1;
    face=ImGui::GetIO().Fonts->AddFontFromMemoryTTF(bytes,length,16.f,&config,ranges.Data);
    return face!=nullptr;
}

bool finishIcons() {
    const auto texel=face->ContainerAtlas->TexUvScale;
    for (size_t i=0;i<shapes.size();++i) {
        const auto* g=face->FindGlyphNoFallback(codepoints[i]);
        if (!g || !g->Visible) return false;
        // Size by ink bounds, preserving optical centering for narrow and wide marks.
        const float width=g->X1-g->X0, height=g->Y1-g->Y0;
        const float scale=.5f/std::max(width,height);
        shapes[i]={{(width+1.5f)*scale,(height+1.5f)*scale},
            {g->U0-3*texel.x,g->V0-3*texel.y},{g->U1+3*texel.x,g->V1+3*texel.y}};
    }
    return true;
}

void icon(ImDrawList* dl,Icon type,ImVec2 center,float size,ImU32 color) {
    if (size<=0 || (color & IM_COL32_A_MASK)==0) return;
    const auto& icon=shapes[static_cast<size_t>(type)];
    // The center of mass of the star is 55% down its ink box.
    if (type==Icon::Star) center.y-=size*.048f;
    const float dx=icon.extent.x*size,dy=icon.extent.y*size;
    dl->PrimReserve(6,4);
    dl->PrimRectUV({center.x-dx,center.y-dy},{center.x+dx,center.y+dy},icon.uv0,icon.uv1,color);
}
} // namespace neutron
