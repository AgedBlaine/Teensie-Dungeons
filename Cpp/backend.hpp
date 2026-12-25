#pragma once
#include "render.hpp"
#include "sprite_sheets.hpp"
void loadUI() {
    ui::CreateContext();
    auto &io = ui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;
    static const ImWchar ranges[] = {0x20, 0xff, 0x2000, 0x206f, 0x2190, 0x2195, 0x2212, 0x2212, 0};
    ImFontConfig cfg;
    cfg.OversampleH = 2;
    io.Fonts->AddFontFromFileTTF("data/Art/Nunito.ttf", 19, &cfg, ranges);
    studioFont=io.Fonts->AddFontFromFileTTF("data/Art/Lilita.ttf",20,&cfg,ranges);
    auto editorConfig=cfg;
    editorConfig.RasterizerMultiply=2.3f;
    editorBody=io.Fonts->AddFontFromFileTTF("data/Art/Nunito.ttf",20,&editorConfig,ranges);
    title = io.Fonts->AddFontFromFileTTF("data/Art/Lilita.ttf", 43, &cfg, ranges);
    // Small counters need glyphs rasterized close to their physical screen size.
    static const ImWchar digits[] = {0x20,0x20,0x2f,0x39,0};
    cfg.OversampleH = cfg.OversampleV = 2;
    for(int i=0;i<numerals.size();++i)
        numerals[i]=io.Fonts->AddFontFromFileTTF("data/Art/Lilita.ttf",16.f+8*i,&cfg,digits);
    unsigned char *pixels;
    int w, h;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
    textures["font"] = LoadTextureFromImage({pixels, w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
    io.Fonts->SetTexID(textures["font"].id);
    for (auto &p : fs::directory_iterator("data/Art"))
        if (p.path().extension() == ".png") sheets::load(p.path());
    for (auto &[s, t] : textures)
        SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    auto &style = ui::GetStyle();
    style.FrameRounding = 6;
    style.WindowRounding = 12;
    style.WindowPadding = {14, 14};
    style.FramePadding = {9, 6};
    style.Colors[ImGuiCol_WindowBg] = {.14f, .115f, .205f, 1};
    for (int i : {ImGuiCol_Button, ImGuiCol_FrameBg, ImGuiCol_Header, ImGuiCol_TitleBgActive})
        style.Colors[i] = {.31f, .26f, .4f, 1};
    for (int i : {ImGuiCol_ButtonHovered, ImGuiCol_HeaderHovered, ImGuiCol_FrameBgHovered})
        style.Colors[i] = {.5f, .38f, .46f, 1};
    style.WindowRounding=20;
    style.FrameRounding=9;
    style.ChildRounding=14;
    style.PopupRounding=12;
    style.ScrollbarSize=14;
    style.GrabRounding=7;
    style.ItemSpacing={10,8};
    auto paint=[&](int id,Ink c){style.Colors[id]=ui::ColorConvertU32ToFloat4(c);};
    paint(ImGuiCol_WindowBg,rgb(0x302841));
    paint(ImGuiCol_PopupBg,rgb(0x302841));
    paint(ImGuiCol_Border,rgb(0x897399));
    paint(ImGuiCol_Text,cream);
    paint(ImGuiCol_TextDisabled,rgb(0xc8b8d3));
    paint(ImGuiCol_CheckMark,gold);
    paint(ImGuiCol_FrameBg,rgb(0x191629));
    paint(ImGuiCol_FrameBgHovered,rgb(0x433956));
    paint(ImGuiCol_FrameBgActive,rgb(0x493763));
    paint(ImGuiCol_Button,rgb(0x55496c));
    paint(ImGuiCol_ButtonHovered,rgb(0x786093));
    paint(ImGuiCol_ButtonActive,rgb(0x338276));
    paint(ImGuiCol_Header,rgb(0x276c78));
    paint(ImGuiCol_HeaderHovered,rgb(0x398894));
    paint(ImGuiCol_ScrollbarGrab,rgb(0xa087ab));
    paint(ImGuiCol_Separator,rgb(0x675672));
    ui::GetPlatformIO().Platform_GetClipboardTextFn = [](ImGuiContext *) { return GetClipboardText(); };
    ui::GetPlatformIO().Platform_SetClipboardTextFn = [](ImGuiContext *, const char *s) {
        SetClipboardText(s);
    };
}
float margin=0,padY=0;
R viewportBounds(){return {-margin,-padY,1440+2*margin,900+2*padY};}
#include "controllers.hpp"
void beginUI(P testMouse={-200,-200},bool testClick=false) {
    labelsOnScreen.clear();
    auto &io = ui::GetIO();
    io.DisplaySize = {1440, 900};
    dt = clamp(GetFrameTime(), .001f, .05f);
    now += dt;
    io.DeltaTime = dt;
    scale = min(GetScreenWidth() / 1440.f, GetScreenHeight() / 900.f);
    scale = max(scale, .01f);
    dx = (GetScreenWidth() - 1440 * scale) / 2;
    dy = (GetScreenHeight() - 900 * scale) / 2;
    mouse = testing ? testMouse : P{(GetMouseX() - dx) / scale, (GetMouseY() - dy) / scale};
    press = !testing && IsMouseButtonPressed(0);
    release = !testing && IsMouseButtonReleased(0);
    rightPress = !testing && IsMouseButtonPressed(1);
    // Keep button edges paired with the position sampled at event dispatch.
    if(!testing && IsWindowFocused() && !press && !release && !rightPress){
        double x,y;
        glfwGetCursorPos(glfwGetCurrentContext(),&x,&y);
        mouse={float((x-dx)/scale),float((y-dy)/scale)};
    }
    padUI::poll();
    padUI::stops.clear();
    io.AddMousePosEvent(mouse.x, mouse.y);
    for (int i = 0; i < 3; i++)
        io.AddMouseButtonEvent(i, testing ? testClick && i==0 : (padUI::active ? padUI::held(i) : IsMouseButtonDown(i)));
    io.AddMouseWheelEvent(0, padUI::active ? padUI::wheel : GetMouseWheelMove());
    for (int i = 0; i < 26; i++)
        io.AddKeyEvent(ImGuiKey(ImGuiKey_A + i), IsKeyDown(KEY_A + i));
    io.AddKeyEvent(ImGuiMod_Ctrl, IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL));
    io.AddKeyEvent(ImGuiMod_Shift, IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT));
    for (auto [a, b] : map<int, ImGuiKey>{{KEY_UP, ImGuiKey_UpArrow},
                                          {KEY_DOWN, ImGuiKey_DownArrow},
                                          {KEY_LEFT, ImGuiKey_LeftArrow},
                                          {KEY_RIGHT, ImGuiKey_RightArrow},
                                          {KEY_DELETE, ImGuiKey_Delete},
                                          {KEY_HOME, ImGuiKey_Home},
                                          {KEY_END, ImGuiKey_End},
                                          {KEY_ENTER, ImGuiKey_Enter},
                                          {KEY_BACKSPACE, ImGuiKey_Backspace},
                                          {KEY_TAB, ImGuiKey_Tab},
                                          {KEY_ESCAPE, ImGuiKey_Escape}})
        io.AddKeyEvent(b, IsKeyDown(a));
    while (int c = GetCharPressed())
        io.AddInputCharacter(c);
    padUI::typeKeys(io);
    ui::NewFrame();
    dl = ui::GetBackgroundDrawList();
    margin=dx/scale;padY=dy/scale;
    dl->PushClipRect({-margin,-padY},{1440+margin,900+padY},false);
    image(floorScene(),viewportBounds());
    box(viewportBounds(),rgb(0x100b22,176),0,0);
}
// Verification reads the rendered frame before swap. Reading afterwards can
// return the previous back buffer, and raylib 5.5 scales it twice on Windows.
Image verificationFrame{};
void endUI() {
    dl->PopClipRect();
    ui::Render();
    auto *draw = ui::GetDrawData();
    BeginDrawing();
    ClearBackground(BLACK);
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    for (auto *list : draw->CmdLists)
        for (auto &c : list->CmdBuffer) {
            if (c.UserCallback)
                continue;
            auto r = c.ClipRect;
            BeginScissorMode(int(dx + r.x * scale), int(dy + r.y * scale), int((r.z - r.x) * scale),
                             int((r.w - r.y) * scale));
            rlBegin(RL_TRIANGLES);
            rlSetTexture((unsigned)c.GetTexID());
            for (unsigned i = 0; i < c.ElemCount; i++) {
                auto &v = list->VtxBuffer[c.VtxOffset + list->IdxBuffer[c.IdxOffset + i]];
                rlColor4ub(v.col, v.col >> 8, v.col >> 16, v.col >> 24);
                rlTexCoord2f(v.uv.x, v.uv.y);
                rlVertex2f(dx + v.pos.x * scale, dy + v.pos.y * scale);
            }
            rlEnd();
            rlDrawRenderBatchActive();
            EndScissorMode();
        }
    rlSetTexture(0);
    rlEnableBackfaceCulling();
    bool capture=!testing && IsKeyPressed(KEY_F8);
    if(testing || capture){
        if(verificationFrame.data)UnloadImage(verificationFrame);
        int w=GetScreenWidth(),h=GetScreenHeight();
        verificationFrame={rlReadScreenPixels(w,h),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    }
    EndDrawing();
    if(capture)toast(ExportImage(verificationFrame,"preview.png")?"Saved preview.png":"Capture failed");
}
