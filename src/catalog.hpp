#pragma once

#include <array>

namespace neutron {

struct CardInfo {
    const char* title;
    const char* tag;
    const char* description;
    bool enabled;
    bool warning = false;
    bool gear = true;
};

struct PageInfo {
    const char* name;
    const char* description;
    const char* subtab;
    std::array<CardInfo, 10> cards;
};

// Card positions remain stable across tabs so each setting has one identity.
inline constexpr std::array<PageInfo, 6> pages{{
    {"Aimbot", "Targeting and aim assistance features.", "Targeting", {{
        {"Aim assistance", "Primary module", "Enable and configure this module for the current profile.", true},
        {"Adaptive smoothing", "Adaptive", "Tune how the module responds as conditions change.", true},
        {"Visible targets only", "Filter", "Choose the conditions this module checks before running.", true},
        {"Target priority", "Priority", "Configure which targets, weapons or profiles take precedence.", false},
        {"Distance filter", "Range", "Set the maximum distance for assistance.", true},
        {"Activation binding", "Input", "Assign the key and select Hold or Toggle.", true},
        {"Tracking speed", "Targeting", "Adjust how quickly tracking follows the selected target.", true},
        {"Target switching", "Targeting", "Set the delay before switching to another target.", true, false, false},
        {"Release delay", "Input", "Set how quickly assistance releases after the activation key is let go.", true, false, false},
        {"Target reacquisition", "Recovery", "Set how readily tracking resumes after the target leaves the capture area and returns.", false, false, false}
    }}},
    {"Triggerbot", "Control fire assistance and activation.", "Timing", {{
        {"Fire assist", "Primary module", "Enable and configure this module for the current profile.", true},
        {"Adaptive delay", "Adaptive", "Tune the delay and respect weapon cooldown.", false},
        {"Confirm target visibility", "Filter", "Choose the conditions this module checks before running.", true},
        {"Prioritize headshots", "Use with caution", "Headshot priority narrows target selection.", false, true},
        {"Distance filter", "Range", "Set the maximum distance for assistance.", true},
        {"Activation binding", "Input", "Assign the key and select Hold or Toggle.", true},
        {"Burst timing", "Timing", "Adjust spacing between activations during a burst.", true},
        {"Cooldown window", "Timing", "Set a minimum pause after each activation before the next one can begin.", true, false, false},
        {"Input debounce", "Input", "Ignore repeated inputs that arrive too close together.", false, false, false},
        {"Re-arm delay", "Recovery", "Delay the next activation when the configured target leaves the capture area.", true, false, false}
    }}},
    {"Visuals", "Player overlays and visual features.", "Overlay", {{
        {"Player overlay", "Primary module", "Choose what the player overlay displays.", true},
        {"Adaptive sizing", "Adaptive", "Tune overlay appearance as targets move.", true},
        {"Visible players only", "Filter", "Choose the conditions this module checks before running.", true},
        {"Highlight local target", "Priority", "Configure which targets, weapons or profiles take precedence.", false},
        {"Render limit", "Range", "Set how far the player overlay reaches.", true},
        {"Activation binding", "Input", "Assign the key and select Hold or Toggle.", false},
        {"Label scale", "Overlay", "Adjust the scale of names and distance labels in the player overlay.", true},
        {"Health bar size", "Overlay", "Set the thickness of the health indicator next to each player.", true, false, false},
        {"Edge indicators", "Display", "Show arrows for players outside the current view. Adjust their distance from the screen edge.", true, false, false},
        {"Distance fade", "Display", "Fade player overlays gradually near the render limit.", false, false, false}
    }}},
    {"Movement", "Movement and equipment features.", "Weapon", {{
        {"Weapon adjustments", "Primary module", "Enable and configure this module for the current profile.", false},
        {"Adaptive compensation", "Adaptive", "Tune how the module responds as conditions change.", false},
        {"Only while aiming", "Filter", "Choose the conditions this module checks before running.", true},
        {"Remember weapon profile", "Priority", "Configure which targets, weapons or profiles take precedence.", true},
        {"Zoom limit", "Range", "Set the zoom limit for this weapon profile.", true},
        {"Activation binding", "Input", "Assign the key and select Hold or Toggle.", true},
        {"Zoom speed", "Weapon", "Adjust the transition speed when aiming.", true},
        {"Weapon switching", "Weapon", "Set how quickly a new weapon profile takes effect.", true, false, false},
        {"Release delay", "Input", "Set the delay after releasing the activation key.", false, false, false},
        {"Restore zoom", "Recovery", "Return to the previous zoom level after switching weapons.", true, false, false}
    }}},
    {"Profiles", "Manage features for each profile.", "Switching", {{
        {"Profile automation", "Primary module", "Choose a profile and the modules it includes.", true},
        {"Automatic switching", "Adaptive", "Tune how the module responds as conditions change.", false},
        {"Remember last profile", "Filter", "Restore the last profile and confirm resets.", true},
        {"Favorite profiles first", "Priority", "Configure which targets, weapons or profiles take precedence.", true},
        {"Profile priority", "Range", "Set the priority of this profile.", true},
        {"Activation binding", "Input", "Assign the key and select Hold or Toggle.", true},
        {"Switch delay", "Switching", "Wait before switching when the active weapon or context changes.", true},
        {"Profile blending", "Switching", "Adjust how gradually shared values settle when moving between profiles.", true, false, false},
        {"Auto-save interval", "Storage", "Set how often edits to the current profile are saved.", false, false, false},
        {"Profile history", "Storage", "Keep a history of recent profile changes so earlier settings are easier to find.", true, false, false}
    }}},
    {"Hotkeys", "Configure activation keys and input behavior.", "Bindings", {{
        {"Quick activation", "Activation", "Choose when shortcuts are active.", true},
        {"Hold response", "Response", "Adjust how the interface responds to held input.", true},
        {"Check input state", "Filter", "Choose which modules accept shortcut input.", false},
        {"Prefer primary binding", "Priority", "Set which input takes precedence when bindings overlap.", true},
        {"Activation threshold", "Input", "Set the threshold for analog input.", false},
        {"Activation binding", "Keybind", "Assign the key and select Hold or Toggle.", false},
        {"Key repeat", "Timing", "Adjust the interval between repeated inputs.", false},
        {"Chord window", "Timing", "Set how closely keys must be pressed to count as one shortcut.", true, false, false},
        {"Release delay", "Input", "Set the delay after releasing the activation key.", true, false, false},
        {"Input debounce", "Input", "Ignore repeated inputs that arrive too close together.", true, false, false}
    }}}
}};

} // namespace neutron
