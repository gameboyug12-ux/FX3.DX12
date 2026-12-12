# XWe UI suite (0.5.7_s)

Header-only renderer-neutral widget layer: `include/XWe/UI.hpp`.

## Available widgets
- Context and Style, cursor positioning, panels and labels
- Button, checkbox, float slider
- Radio button, progress bar, separator
- Focus-managed text input (UTF-8 input events supplied by host)
- Combo/dropdown (host controls expanded/open state)
- Tab bar
- Typed facade classes: XWeButton, XWeLabel, XWeCheckbox, XWeFloatSlider,
  XWePanel, XWeProgressBar, XWeRadioButton, XWeSeparator, XWeTextInput,
  XWeComboBox and XWeTabBar
- DrawData callback and universal C ABI bridge (`renderUniversal`)

## Frame/input contract
Call Context::begin once per frame, draw controls in stable order, then pass
Context::end() to render/renderUniversal. Coordinates are framebuffer pixels.
The host supplies mouse position, held/pressed edge, UTF-8 text events and
backspace. It is responsible for focus selection, key-to-text conversion,
keyboard navigation, accessibility, clipboard, IME composition and event
routing. For radio groups, caller clears the other booleans when one returns
activated. Combo's open flag is caller-controlled; the caller toggles it when
the combo header is clicked.

Example:
```cpp
XWe::UI::Context ui;
XWe::UI::XWePanel panel("Settings", {12,12,360,420});
XWe::UI::XWeCheckbox vsync("VSync");
XWe::UI::XWeFloatSlider exposure("Exposure",0.f,4.f);
XWe::UI::XWeTextInput name("Profile");
XWe::UI::XWeProgressBar loading;
bool enabled=true, focused=false; float value=1.f, progress=0.4f;
std::string profile="Default";
ui.begin(width,height,input);
panel.begin(ui);
vsync.draw(ui,enabled);
exposure.draw(ui,value);
name.draw(ui,profile,focused);
loading.draw(ui,progress);
ui.separator();
ui.label("Renderer status");
auto& draw=ui.end();
XWe::UI::renderUniversal(draw,backendApi,deviceHandle);
```

## Scope/limitations (honest status)
This is the widget/draw-list foundation and ABI bridge, not a polished turnkey
ImGui-equivalent suite. There is no retained tree/layout engine, automatic
focus manager, keyboard navigation, accessibility, clipboard/IME, popup/window
manager, docking, table/tree/list virtualization, image widget, or built-in
font atlas/text rasterizer. Text is emitted as UTF-8 draw commands; backend
providers must render glyphs. Universal ABI providers for D3D12/Vulkan/Metal
must implement the submit callback and native pass/resource handling. The
legacy D3D12 demo currently rasterizes primitive geometry only; labels/text
are not yet drawn. No platform build or runtime tests were executed for this
commit.
