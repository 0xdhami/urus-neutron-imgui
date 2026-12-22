#pragma once

#include <imgui.h>

namespace neutron {

enum class Icon {
    Aim, Bolt, Eye, Run, Folder, Keyboard, Search, Bell, Help, Support, YouTube,
    Discord, TikTok, Gear, Chart, Grid, Ruler, Mouse, Filter, Sort, Clock, Storage,
    Warning, Shield, Check, ChevronDown, Plus, Close, Trash, Lock, Link, Palette,
    Save, Globe, Funnel, Dropper, Star, Heart, Pin, User, Focus
};

bool loadIconFont(void* bytes,int length);
bool finishIcons();
void icon(ImDrawList* dl, Icon type, ImVec2 center, float size, ImU32 color);

} // namespace neutron
