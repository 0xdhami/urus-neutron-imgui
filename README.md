# NEUTRON

NEUTRON is a standalone Windows UI demo built with C++17, Dear ImGui and Direct3D 11. It features a curved navigation rail, expandable glass panels, animated stripes, keyboard search and customizable colors.

![NEUTRON ImGui menu showing the curved navigation rail and purple controls on glass panels](docs/neutron-menu.png)

The controls update local demo state. Settings and favorites last until you close the app. The project includes Dear ImGui, the fonts, interface icons and the background image. The compiled executable runs offline on its own.

## Build and run

Use Windows x64, Visual Studio with the **Desktop development with C++** workload and Windows SDK, and CMake 3.21 or newer with support for your installed Visual Studio version.

Run these commands in PowerShell from the project root.

```powershell
cmake -S . -B build -A x64 -DNEUTRON_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\NEUTRON.exe
```

## Controls

| Action | Control |
| --- | --- |
| Move the panel | Drag the header |
| Change sections | Click a label or icon on the curved rail |
| Adjust a setting | Click its gear or card heading |
| Turn a card on or off | Click its switch |
| See more cards | Use the wheel or drag the slim scrollbar on the right |
| Find a feature | Press Ctrl+F and type a feature, section or tag. Choose with the arrow keys and Enter, or click the result |
| Jump to a section | Press Ctrl+F and choose a section with the search field empty |
| Favorite a card | Right-click its heading or click the solid star under its switch. You can also star search results. Saved stars use the accent color. Open saved cards from the star beside Search |
| Set a binding | Open Activation binding, click the current key and press a key. Backspace clears it |
| Review recent changes | Click the bell |
| Show or hide the panel | Insert |
| Change between fullscreen and windowed mode | F11 |
| Dismiss a popup, cancel key capture or exit | Esc |

## Appearance

1. Open **Appearance** in the lower right. Choose **Original**, **Large** or **Fit**. The default is Large, approximately 1053 × 705 at 1920 × 1080. Original uses 780 × 522 at that resolution.
2. Click a color preset or **Custom accent** for live color adjustment. This controls the selection marker, switches, tags and diagonal highlights.
3. Choose **Glass tint** to color the background separately. Drag in the square to change saturation and brightness, use the rainbow strip for hue and the bottom strip for intensity. Esc returns to Appearance.
4. Press **+** to keep a swatch. Right-click one to remove it. The eyedropper samples the background scene.
5. Toggle **Animated stripes**, **Hover glow** and **Header logo** independently. **Reset** restores the original colors, default size, centered position and all three switches.

## Tests and rendering

The integration test simulates input, checks each expandable card at five screen sizes and samples motion at 60, 120, 144, 240 and 360 Hz. To save a 1080p screenshot or measure offscreen rendering throughput, use

```powershell
.\build\Release\NEUTRON.exe --capture preview.png
.\build\Release\NEUTRON.exe --benchmark timing.txt
```

Set the environment variables `NEUTRON_WIDTH` and `NEUTRON_HEIGHT` before capture to test different resolutions. The benchmark uses the desktop dimensions and waits for GPU completion after 32 warmup frames and a batch of 240 timed frames. It excludes display presentation. Normal operation synchronizes with the monitor and uses a one-frame DXGI queue when supported.

## Source and reference

The card catalog lives in [src/catalog.hpp](src/catalog.hpp). [src/menu.cpp](src/menu.cpp) controls the panel and navigation. [src/cards.cpp](src/cards.cpp) handles reflow and stripe animation. [src/tools.cpp](src/tools.cpp) implements Search, Favorites and Appearance. [src/widgets.cpp](src/widgets.cpp), [src/details.cpp](src/details.cpp) and [src/color.cpp](src/color.cpp) implement the controls. The renderer uses a 4× glyph atlas, fractional positioning and 16 coverage samples per output pixel.

The rail moves for 328 ms past a fixed marker. Cards enter 100 ms apart. Expansion lasts about 530 ms and collapse takes about 340 ms. Animations use elapsed time to keep their duration consistent across refresh rates.

## Credits

The interface and animation timings were modeled on *URUS ImGui Menu | Glass Panels & Smooth Animations*. The [background image](assets/scene.png) was assembled from frames of that recording.

- [Dear ImGui v1.91.9b](https://github.com/ocornut/imgui/releases/tag/v1.91.9b) is included under the [MIT license](vendor/imgui/LICENSE.txt).
- [Figtree](https://github.com/erikdkennedy/figtree) is embedded at weight 450 under the [SIL Open Font License](assets/OFL.txt).
- The interface uses a 42-glyph subset of Remix Icon 4.9 from the [ff0l icon library](https://github.com/ff0l/ff0l-icon-library), under the [Remix Icon License](assets/Remix-LICENSE.txt).
