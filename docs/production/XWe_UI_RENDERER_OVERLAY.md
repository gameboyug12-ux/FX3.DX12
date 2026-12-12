# XWe::UI — renderer overlay primitives (0.5.7_s)

A lightweight immediate-mode UI draw-list API is provided in `include/XWe/UI.hpp`.
It is graphics-API agnostic: it produces ordered `DrawCommand`s; the renderer's
D3D12/Metal/Vulkan implementation consumes the list and rasterizes rectangles,
borders, lines and text using its own overlay pipeline/font atlas.

## Frame flow

```cpp
#include <XWe/UI.hpp>
XWe::UI::Context ui;
XWe::UI::Input input{/*mouse*/{mx,my}, mouseDown, mousePressed};
ui.begin(frameWidth, frameHeight, input);
ui.panel({12,12,300,220}, "Renderer");
ui.label("Backend: D3D12");
if (ui.button("Reload shaders")) reloadShaders();
ui.checkbox("VSync", vsync);
ui.sliderFloat("Exposure", exposure, 0.0f, 4.0f);
XWe::UI::render(ui.end(), rendererSubmitUiDrawList, rendererUserData);
```

The callback is the backend integration seam and must translate draw commands
into GPU overlay batches; text requires a font atlas/glyph renderer. UI input
coordinates are framebuffer pixels. `mouse_pressed` is a one-frame edge;
`mouse_down` is held state. The widgets are deliberately renderer-neutral.

This is a UI draw-list/widget foundation, not a fully wired native D3D12 or
Metal overlay: this repository's current ABI-v2 does not expose draw primitives,
font resources, input routing, or overlay-pass insertion. Backend adapters must
implement the callback and schedule it after scene rendering and before present.

## Typed widget classes

The header also provides final typed wrappers, suitable for member fields:

```cpp
XWe::UI::Context ui;
XWe::UI::XWePanel panel("Renderer", {12,12,300,220});
XWe::UI::XWeLabel backendLabel("Backend: D3D12");
XWe::UI::XWeButton reloadButton("Reload shaders");
XWe::UI::XWeCheckbox vsyncCheck("VSync");
XWe::UI::XWeFloatSlider exposureSlider("Exposure", 0.f, 4.f);

ui.begin(w, h, input);
panel.begin(ui);
backendLabel.draw(ui);
if (reloadButton.draw(ui)) reloadShaders();
vsyncCheck.draw(ui, vsync);
exposureSlider.draw(ui, exposure);
XWe::UI::render(ui.end(), submitUiDrawList, renderer);
```

These wrappers own their label strings and forward widget behavior to Context;
they do not imply native GPU rendering without a backend draw-list consumer.

## Current D3D12 renderer integration

The legacy standalone `FX3_BUILD_RENDERER` path now instantiates the typed
`XWePanel`, `XWeLabel`, `XWeButton`, `XWeCheckbox`, and `XWeFloatSlider`
objects inside `src/Renderer.cpp`. It builds a solid-color D3D12 overlay PSO,
converts filled-rectangle and border draw commands to pixel-space triangles,
streams them through a mapped upload vertex buffer, and draws them after the
scene mesh and before the swapchain transition/present. Mouse position and
left-button edge/hold state are routed to the UI context.

**Current limitation:** text draw commands are not rasterized yet (there is no
font atlas/glyph pipeline), so labels/titles are absent visually; the panel and
widget geometry is rendered. The demo button has no application action. The
overlay is integrated in the legacy standalone renderer path, not the ABI-v2
backend abstraction. Build and runtime validation still require Windows/MSVC and
D3D12; no test build was performed here.

## Universal renderer UI ABI

A separate stable C ABI v1 is now available in `include/XWe/UIRenderABI.h`.
It intentionally does not enlarge or break the existing RHI ABI-v2 function table.
Backend plugins implement `XWeUiBackendApi::submit_draw_list(device, list)`;
the shared validator/dispatcher checks the ABI and command payload before calling
the backend. `XWe::UI::renderUniversal(drawData, backendApi, deviceHandle)`
marshals the typed C++ widget draw-list to the POD C ABI. The backend adapter
owns native batching, GPU resources, render-pass insertion, clipping and glyph
rendering. This is a cross-backend submission contract, not yet an implemented
D3D12/Vulkan/Metal ABI UI provider: those providers must implement the callback.
