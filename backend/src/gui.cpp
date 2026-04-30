// gui.cpp
#include "gui.h"
#include "osm_map.h"

#include "imgui.h"
#include "implot.h"
#include "implot_internal.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

#include <SDL.h>
#include <GL/glew.h>

#include <iostream>
#include <cmath>
#include <sstream>
#include <algorithm>

static void centerText(const std::string& text) {
    float w  = ImGui::GetWindowWidth();
    float tw = ImGui::CalcTextSize(text.c_str()).x;
    ImGui::SetCursorPosX((w - tw) / 2.0f);
    ImGui::TextUnformatted(text.c_str());
}

static void centerTextColored(ImVec4 col, const std::string& text) {
    float w  = ImGui::GetWindowWidth();
    float tw = ImGui::CalcTextSize(text.c_str()).x;
    ImGui::SetCursorPosX((w - tw) / 2.0f);
    ImGui::TextColored(col, "%s", text.c_str());
}

static ImVec4 rsrpColor(int rsrp) {
    if (rsrp >= -80)  return {0.2f, 1.0f,  0.2f, 1.0f};
    if (rsrp >= -95)  return {1.0f, 0.85f, 0.0f, 1.0f};
    if (rsrp >= -110) return {1.0f, 0.5f,  0.0f, 1.0f};
    return {1.0f, 0.2f, 0.2f, 1.0f};
}

static void drawBackground(ImDrawList* draw, ImVec2 wpos, ImVec2 wsize) {
    float time   = (float)ImGui::GetTime();
    ImU32 color1 = ImGui::ColorConvertFloat4ToU32({0.12f,0.03f,0.04f,0.5f});
    ImU32 color2 = ImGui::ColorConvertFloat4ToU32({0.08f,0.02f,0.03f,0.3f});

    float cx = wpos.x + wsize.x / 2.0f;
    float cy = wpos.y + wsize.y / 2.0f;
    float rot = time * 0.05f;
    float sc  = 200.0f;

    auto rp = [&](float x, float y) -> ImVec2 {
        return { cx + (x * cosf(rot) - y * sinf(rot)) * sc,
                 cy + (x * sinf(rot) + y * cosf(rot)) * sc };
    };

    for (int i = 0; i < 8; i++) {
        float a = (float)i * 3.14159f * 2.0f / 8.0f;
        draw->AddLine(rp(0,0), rp(cosf(a)*0.9f, sinf(a)*0.9f), color1, 2.0f);
        float a2 = a + 0.3f, a3 = a - 0.3f;
        ImVec2 mid = rp(cosf(a)*0.5f, sinf(a)*0.5f);
        draw->AddLine(mid, rp(cosf(a2)*0.5f, sinf(a2)*0.5f), color2, 1.5f);
        draw->AddLine(mid, rp(cosf(a3)*0.5f, sinf(a3)*0.5f), color2, 1.5f);
    }

    auto corner = [&](float ox, float oy, float dx, float dy) {
        ImVec2 c = {wpos.x + ox, wpos.y + oy};
        for (int i = 0; i < 5; i++) {
            float len = 40.0f + i * 25.0f;
            ImVec2 p1 = {c.x + dx*(len-20), c.y + dy*(len-20)};
            ImVec2 p2 = {c.x + dx*len,      c.y + dy*len};
            draw->AddLine(p1, p2, color2, 2.0f - (float)i*0.3f);
        }
    };
    corner(0,       0,        1,  1);
    corner(wsize.x, 0,       -1,  1);
    corner(0,       wsize.y,  1, -1);
    corner(wsize.x, wsize.y, -1, -1);
}

static void drawGpsWindow(const Location& snap, ImDrawList* draw,
                          float winW, double last_data_time)
{
    char buf[256];

    {
        double elapsed = ImGui::GetTime() - last_data_time;
        float pulse = (elapsed < 3.0)
            ? (float)((sin(ImGui::GetTime() * 6.0) + 1.0) / 2.0) : 0.8f;

        ImVec2 cursor = ImGui::GetCursorScreenPos();
        float  cx = winW / 2.0f;
        float  cy = cursor.y + 14;

        draw->AddCircle(
            {ImGui::GetWindowPos().x + cx, cy}, 14.0f,
            ImGui::ColorConvertFloat4ToU32({0.3f, 0.9f, 0.3f, pulse}), 32, 2.0f);
        draw->AddCircleFilled(
            {ImGui::GetWindowPos().x + cx, cy}, 7.0f,
            ImGui::ColorConvertFloat4ToU32({0.3f, 0.9f, 0.3f, 1.0f}));
        ImGui::Dummy({0, 32});
    }

    centerTextColored({0.3f,0.9f,0.3f,1.0f}, "STATUS: DATA RECEIVED");
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    snprintf(buf,sizeof(buf),"Latitude:   %.6f deg", snap.latitude);  centerText(buf);
    snprintf(buf,sizeof(buf),"Longitude:  %.6f deg", snap.longitude); centerText(buf);
    snprintf(buf,sizeof(buf),"Altitude:   %.2f m",   snap.altitude);  centerText(buf);
    snprintf(buf,sizeof(buf),"Accuracy:   %.1f m",   snap.accuracy);  centerText(buf);
    snprintf(buf,sizeof(buf),"Time:       %s",       snap.last_update.c_str()); centerText(buf);

    ImGui::Spacing();

    float boxW = 340.0f;
    ImGui::SetCursorPosX((winW - boxW) / 2.0f);
    snprintf(buf, sizeof(buf), "[%.6f,  %.6f]", snap.latitude, snap.longitude);

    ImVec2 boxPos = ImGui::GetCursorScreenPos();
    bool clicked = ImGui::InvisibleButton("coords_copy", {boxW, 36});
    bool hovered = ImGui::IsItemHovered();

    static double lastCopyTime = -10.0;
    bool justCopied = (ImGui::GetTime() - lastCopyTime) < 1.0;
    if (clicked) { SDL_SetClipboardText(buf); lastCopyTime = ImGui::GetTime(); }

    ImU32 bgCol = hovered ?
        ImGui::ColorConvertFloat4ToU32({0.05f,0.02f,0.025f,1.0f}) :
        ImGui::ColorConvertFloat4ToU32({0.02f,0.008f,0.01f,1.0f});
    if (justCopied) bgCol = ImGui::ColorConvertFloat4ToU32({0.08f,0.04f,0.02f,1.0f});

    ImU32 borderCol = hovered ?
        ImGui::ColorConvertFloat4ToU32({0.5f,0.18f,0.22f,1.0f}) :
        ImGui::ColorConvertFloat4ToU32({0.15f,0.05f,0.06f,0.8f});
    if (justCopied) borderCol = ImGui::ColorConvertFloat4ToU32({0.3f,0.6f,0.3f,1.0f});

    draw->AddRectFilled(boxPos, {boxPos.x+boxW, boxPos.y+36}, bgCol, 4.0f);
    draw->AddRect      (boxPos, {boxPos.x+boxW, boxPos.y+36}, borderCol, 4.0f);

    float tw = ImGui::CalcTextSize(buf).x;
    float th = ImGui::CalcTextSize(buf).y;
    ImU32 txtCol = justCopied ?
        ImGui::ColorConvertFloat4ToU32({0.4f,0.9f,0.4f,1.0f}) :
        ImGui::ColorConvertFloat4ToU32({0.65f,0.25f,0.30f,1.0f});
    draw->AddText({boxPos.x+(boxW-tw)/2.0f, boxPos.y+(36-th)/2.0f}, txtCol, buf);

    if (hovered && !justCopied) ImGui::SetTooltip("Click to copy");
    if (justCopied)
        draw->AddText({boxPos.x+boxW+10, boxPos.y+(36-th)/2.0f},
            ImGui::ColorConvertFloat4ToU32({0.4f,0.9f,0.4f,1.0f}), "Copied!");
}

static void drawRadarAndTrack(ImDrawList* draw, float winW,
                              const std::deque<HistoryPoint>& hist)
{
    float radarSize = 130.0f;
    float histW     = 280.0f;
    float totalW    = radarSize + 20.0f + histW;
    float startX    = (winW - totalW) / 2.0f;
    float sectionY  = ImGui::GetCursorPosY();

    ImGui::SetCursorPos({startX, sectionY});
    ImGui::BeginChild("radar", {radarSize, radarSize}, false);
    {
        ImVec2 p  = ImGui::GetWindowPos();
        float  cx = p.x + radarSize/2.0f;
        float  cy = p.y + radarSize/2.0f;
        float  r  = radarSize/2.0f - 6.0f;

        draw->AddCircleFilled({cx,cy}, r,
            ImGui::ColorConvertFloat4ToU32({0.06f,0.025f,0.03f,1.0f}));
        for (float fr : {1.0f, 0.66f, 0.33f})
            draw->AddCircle({cx,cy}, r*fr,
                ImGui::ColorConvertFloat4ToU32({0.45f,0.12f,0.15f,0.6f}), 64);
        draw->AddLine({cx-r,cy},{cx+r,cy},
            ImGui::ColorConvertFloat4ToU32({0.40f,0.10f,0.12f,0.4f}));
        draw->AddLine({cx,cy-r},{cx,cy+r},
            ImGui::ColorConvertFloat4ToU32({0.40f,0.10f,0.12f,0.4f}));

        double angle = fmod(ImGui::GetTime()*1.5, 2.0*3.14159);
        draw->AddLine({cx,cy},
            {cx+r*(float)cos(angle), cy+r*(float)sin(angle)},
            ImGui::ColorConvertFloat4ToU32({0.75f,0.20f,0.25f,0.95f}), 2.0f);
        draw->AddCircleFilled({cx,cy}, 5.0f,
            ImGui::ColorConvertFloat4ToU32({0.80f,0.25f,0.30f,1.0f}));

        float lw = ImGui::CalcTextSize("RADAR").x;
        draw->AddText({cx-lw/2.0f, p.y+radarSize-16.0f},
            ImGui::ColorConvertFloat4ToU32({0.55f,0.15f,0.18f,0.9f}), "RADAR");
    }
    ImGui::EndChild();

    ImGui::SetCursorPos({startX+radarSize+20.0f, sectionY});
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.055f,0.022f,0.028f,1.0f));
    ImGui::BeginChild("history", {histW, radarSize}, true);
    {
        ImGui::TextColored({0.70f,0.25f,0.30f,1.0f},
            "Coord history (%d pts):", (int)hist.size());
        ImGui::Separator();

        if (hist.size() < 2) {
            ImGui::TextColored({0.50f,0.15f,0.18f,1.0f}, "  Need 2+ points...");
        } else {
            float minLat=hist[0].lat, maxLat=hist[0].lat;
            float minLon=hist[0].lon, maxLon=hist[0].lon;
            for (auto& h : hist) {
                minLat=std::min(minLat,h.lat); maxLat=std::max(maxLat,h.lat);
                minLon=std::min(minLon,h.lon); maxLon=std::max(maxLon,h.lon);
            }
            ImVec2 p0 = ImGui::GetCursorScreenPos();
            float pw = histW-20.0f, ph = radarSize-55.0f;
            float dLat = maxLat-minLat+0.0001f;
            float dLon = maxLon-minLon+0.0001f;

            for (size_t i = 1; i < hist.size(); i++) {
                float x1=p0.x+((hist[i-1].lon-minLon)/dLon)*pw;
                float y1=p0.y+ph-((hist[i-1].lat-minLat)/dLat)*ph;
                float x2=p0.x+((hist[i].lon-minLon)/dLon)*pw;
                float y2=p0.y+ph-((hist[i].lat-minLat)/dLat)*ph;
                float alpha=0.4f+0.6f*((float)i/hist.size());
                draw->AddLine({x1,y1},{x2,y2},
                    ImGui::ColorConvertFloat4ToU32(
                        {0.75f,0.18f+0.12f*alpha,0.22f,alpha}),2.0f);
            }
            auto& last=hist.back();
            float lx=p0.x+((last.lon-minLon)/dLon)*pw;
            float ly=p0.y+ph-((last.lat-minLat)/dLat)*ph;
            draw->AddCircleFilled({lx,ly},5.0f,
                ImGui::ColorConvertFloat4ToU32({0.85f,0.30f,0.35f,1.0f}));
            ImGui::Dummy({pw,ph});
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
}

static void drawSignalCharts(const std::vector<PciHistory>& histories, float winW)
{
    static const ImVec4 colors[] = {
        {0.3f, 0.8f, 1.0f, 1.0f},
        {1.0f, 0.85f, 0.0f, 1.0f},
        {0.4f, 1.0f, 0.4f, 1.0f},
        {1.0f, 0.5f, 0.2f, 1.0f},
        {0.8f, 0.3f, 0.8f, 1.0f},
        {0.3f, 1.0f, 0.8f, 1.0f}
    };
    int nColors = (int)(sizeof(colors) / sizeof(colors[0]));

    float chartW = winW - 40.0f;
    float chartH = 160.0f;

    ImGui::SetCursorPosX(20.0f);
    if (ImPlot::BeginPlot("RSRP (dBm) per PCI", ImVec2(chartW, chartH))) {
        ImPlot::SetupAxes("Time (s)", "dBm");
        ImPlot::SetupAxisLimits(ImAxis_Y1, -140, -40, ImPlotCond_Once);

        for (int i = 0; i < (int)histories.size(); i++) {
            const auto& h = histories[i];
            if (h.times.empty()) continue;
        
            char label[32];
            snprintf(label, sizeof(label), "PCI %d", h.pci);
            
            ImPlot::PlotLine(label, h.times.data(), h.rsrp.data(), (int)h.times.size());
        }
        ImPlot::EndPlot();
    }

    ImGui::Spacing();

    ImGui::SetCursorPosX(20.0f);
    if (ImPlot::BeginPlot("RSSI (dBm) per PCI", ImVec2(chartW * 0.5f - 5.0f, chartH))) {
        ImPlot::SetupAxes("Time (s)", "dBm");
        ImPlot::SetupAxisLimits(ImAxis_Y1, -120, -40, ImPlotCond_Once);

        for (int i = 0; i < (int)histories.size(); i++) {
            const auto& h = histories[i];
            if (h.times.empty()) continue;

            char label[32];
            snprintf(label, sizeof(label), "PCI %d", h.pci);
            
            ImPlot::PlotLine(label, h.times.data(), h.rssi.data(), (int)h.times.size());
        }
        ImPlot::EndPlot();
    }

    ImGui::SameLine();

    if (ImPlot::BeginPlot("SINR (dB) per PCI", ImVec2(chartW * 0.5f - 5.0f, chartH))) {
        ImPlot::SetupAxes("Time (s)", "dB");
        ImPlot::SetupAxisLimits(ImAxis_Y1, -20, 30, ImPlotCond_Once);

        for (int i = 0; i < (int)histories.size(); i++) {
            const auto& h = histories[i];
            if (h.times.empty()) continue;

            char label[32];
            snprintf(label, sizeof(label), "PCI %d", h.pci);
            
            ImPlot::PlotLine(label, h.times.data(), h.sinr.data(), (int)h.times.size());
        }
        ImPlot::EndPlot();
    }
}

static void drawCellTowers(const Location& snap, float winW) {
    char buf[256];
    snprintf(buf, sizeof(buf), "Cell towers (%zu):", snap.cells.size());
    centerText(buf);
    ImGui::Spacing();

    for (size_t i = 0; i < snap.cells.size(); i++) {
        const auto& c = snap.cells[i];
        ImGui::PushID((int)i);

        ImVec4 tc = {0.40f,0.10f,0.12f,1.0f};
        if (c.type=="LTE") tc={0.55f,0.15f,0.18f,1.0f};
        if (c.type=="NR")  tc={0.60f,0.20f,0.15f,1.0f};
        if (c.type=="GSM") tc={0.45f,0.12f,0.15f,1.0f};

        snprintf(buf,sizeof(buf),"[%s]  MCC:%s MNC:%s  %s",
            c.type.c_str(),c.mcc.c_str(),c.mnc.c_str(),
            c.registered?"(registered)":"");
        float tw=ImGui::CalcTextSize(buf).x;
        ImGui::SetCursorPosX((winW-tw)/2.0f);
        ImGui::TextColored(tc,"%s",buf);

        if (c.type=="LTE") {
            snprintf(buf,sizeof(buf),"PCI:%d  TAC:%d  EARFCN:%d  Band:%d",
                     c.pci,c.tac,c.earfcn,c.band);
            float tw2=ImGui::CalcTextSize(buf).x;
            ImGui::SetCursorPosX((winW-tw2)/2.0f);
            ImGui::Text("%s",buf);

            snprintf(buf,sizeof(buf),"RSRP:%d dBm",c.rsrp);
            float bw=ImGui::CalcTextSize(buf).x+85.0f;
            ImGui::SetCursorPosX((winW-bw)/2.0f);
            ImGui::TextColored(rsrpColor(c.rsrp),"RSRP:%d dBm",c.rsrp);
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram,rsrpColor(c.rsrp));
            ImGui::ProgressBar(
                std::max(0.0f,std::min(1.0f,(float)(c.rsrp+140)/96.0f)),
                {80.0f,14.0f},"");
            ImGui::PopStyleColor();

            snprintf(buf,sizeof(buf),"RSRQ:%d  RSSI:%d  RSSNR:%d  TA:%d",
                     c.rsrq,c.rssi,c.rssnr,c.ta);
            float tw3=ImGui::CalcTextSize(buf).x;
            ImGui::SetCursorPosX((winW-tw3)/2.0f);
            ImGui::Text("%s",buf);

        } else if (c.type=="GSM") {
            snprintf(buf,sizeof(buf),"LAC:%d  BSIC:%d  ARFCN:%d",
                     c.lac,c.bsic,c.arfcn);
            float tw2=ImGui::CalcTextSize(buf).x;
            ImGui::SetCursorPosX((winW-tw2)/2.0f);
            ImGui::Text("%s",buf);

            snprintf(buf,sizeof(buf),"dBm:%d",c.dbm);
            float bw=ImGui::CalcTextSize(buf).x+85.0f;
            ImGui::SetCursorPosX((winW-bw)/2.0f);
            ImGui::TextColored(rsrpColor(c.dbm),"dBm:%d",c.dbm);
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram,rsrpColor(c.dbm));
            ImGui::ProgressBar(
                std::max(0.0f,std::min(1.0f,(float)(c.dbm+140)/96.0f)),
                {80.0f,14.0f},"");
            ImGui::PopStyleColor();

        } else if (c.type=="NR") {
            snprintf(buf,sizeof(buf),"PCI:%d  TAC:%d  NRARFCN:%d  Band:%d",
                     c.pci,c.tac,c.nrarfcn,c.band);
            float tw2=ImGui::CalcTextSize(buf).x;
            ImGui::SetCursorPosX((winW-tw2)/2.0f);
            ImGui::Text("%s",buf);

            snprintf(buf,sizeof(buf),"SS-RSRP:%d dBm",c.ssRsrp);
            float bw=ImGui::CalcTextSize(buf).x+85.0f;
            ImGui::SetCursorPosX((winW-bw)/2.0f);
            ImGui::TextColored(rsrpColor(c.ssRsrp),"SS-RSRP:%d dBm",c.ssRsrp);
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram,rsrpColor(c.ssRsrp));
            ImGui::ProgressBar(
                std::max(0.0f,std::min(1.0f,(float)(c.ssRsrp+140)/96.0f)),
                {80.0f,14.0f},"");
            ImGui::PopStyleColor();

            snprintf(buf,sizeof(buf),"SS-RSRQ:%d  SS-SINR:%d",
                     c.ssRsrq,c.ssSinr);
            float tw3=ImGui::CalcTextSize(buf).x;
            ImGui::SetCursorPosX((winW-tw3)/2.0f);
            ImGui::Text("%s",buf);
        }

        ImGui::Spacing();
        ImGui::PopID();
    }
}

void run_gui() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::cerr << "SDL_Init error: " << SDL_GetError() << "\n";
        g_running = false;
        return;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window* window = SDL_CreateWindow(
        "GPS Location Server",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1400, 900,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );

    SDL_GLContext gl_ctx = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_ctx);
    SDL_GL_SetSwapInterval(1);
    glewInit();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();

    ImGuiIO& io = ImGui::GetIO();

    ImGui::StyleColorsDark();

    ImGuiStyle& style = ImGui::GetStyle();
    style.Colors[ImGuiCol_WindowBg]      = {0.035f,0.015f,0.018f,1.0f};
    style.Colors[ImGuiCol_ChildBg]       = {0.025f,0.010f,0.012f,1.0f};
    style.Colors[ImGuiCol_Border]        = {0.12f, 0.04f, 0.05f, 0.5f};
    style.Colors[ImGuiCol_Separator]     = {0.15f, 0.04f, 0.05f, 1.0f};
    style.Colors[ImGuiCol_FrameBg]       = {0.05f, 0.02f, 0.025f,1.0f};
    style.Colors[ImGuiCol_Button]        = {0.10f, 0.03f, 0.04f, 1.0f};
    style.Colors[ImGuiCol_ButtonHovered] = {0.18f, 0.05f, 0.06f, 1.0f};
    style.Colors[ImGuiCol_ButtonActive]  = {0.28f, 0.08f, 0.10f, 1.0f};
    style.Colors[ImGuiCol_Header]        = {0.10f, 0.03f, 0.04f, 1.0f};
    style.Colors[ImGuiCol_PlotHistogram] = {0.45f, 0.10f, 0.12f, 1.0f};
    style.Colors[ImGuiCol_Text]          = {0.85f, 0.80f, 0.80f, 1.0f};
    style.Colors[ImGuiCol_TitleBgActive] = {0.06f, 0.02f, 0.025f,1.0f};

    ImGui_ImplSDL2_InitForOpenGL(window, gl_ctx);
    ImGui_ImplOpenGL3_Init("#version 130");

    OsmMap osm_map;
    static int osm_zoom = 14;

    double last_data_time = -999.0;
    static long long last_time_seen = 0;
    static double last_lat = 0.0;
    static double last_lon = 0.0;
    static bool first_fix = true;

    while (g_running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT) g_running = false;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        Location snap;
        std::vector<PciHistory> hist_snap;
        std::deque<HistoryPoint> coord_snap;

        {
            std::lock_guard<std::mutex> lk(g_location_mutex);
            snap = g_location;
        }
        {
            std::lock_guard<std::mutex> lk(g_history_mutex);
            hist_snap  = g_pci_histories;
            coord_snap = g_coord_history;
        }

        if (snap.has_data) {
            bool changed =
                first_fix ||
                snap.time != last_time_seen ||
                snap.latitude != last_lat ||
                snap.longitude != last_lon;

            if (changed) {
                first_fix = false;
                last_time_seen = snap.time;
                last_lat = snap.latitude;
                last_lon = snap.longitude;
                last_data_time = ImGui::GetTime();
            }

            osm_map.setCenter(snap.latitude, snap.longitude);
        }
        osm_map.setZoom(osm_zoom);

        ImGui::SetNextWindowPos({0,0}, ImGuiCond_Always);
        ImGui::SetNextWindowSize({700,(float)io.DisplaySize.y}, ImGuiCond_Always);
        ImGui::Begin("GPS Monitor", nullptr,
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

        float winW = ImGui::GetWindowWidth();
        ImDrawList* draw = ImGui::GetWindowDrawList();
        drawBackground(draw, ImGui::GetWindowPos(), ImGui::GetWindowSize());

        if (!snap.has_data) {
            ImGui::Spacing(); ImGui::Spacing();
            centerTextColored({0.5f,0.15f,0.18f,1.0f},
                "Waiting data from Android...");
        } else {
            drawGpsWindow(snap, draw, winW, last_data_time);
            ImGui::Spacing();
            ImGui::Separator();
            drawRadarAndTrack(draw, winW, coord_snap);
            ImGui::Spacing();
            ImGui::Separator();
            centerTextColored({0.70f,0.25f,0.30f,1.0f}, "=== SIGNAL CHARTS ===");
            ImGui::Spacing();
            drawSignalCharts(hist_snap, winW);
            ImGui::Spacing();
            ImGui::Separator();
            drawCellTowers(snap, winW);
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::SetCursorPosX((winW - 80.0f) / 2.0f);
        if (ImGui::Button("Exit", {80.0f, 0})) g_running = false;

        ImGui::End();

        ImGui::SetNextWindowPos({700,0}, ImGuiCond_Always);
        ImGui::SetNextWindowSize({(float)io.DisplaySize.x - 700,
                                  (float)io.DisplaySize.y}, ImGuiCond_Always);
        ImGui::Begin("OpenStreetMap", nullptr,
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse);

        ImGui::Text("Zoom:"); ImGui::SameLine();
        if (ImGui::Button("-")) osm_zoom = std::max(1,  osm_zoom - 1);
        ImGui::SameLine();
        ImGui::Text("%d", osm_zoom);
        ImGui::SameLine();
        if (ImGui::Button("+")) osm_zoom = std::min(18, osm_zoom + 1);

        if (snap.has_data) {
            ImGui::SameLine();
            ImGui::Text("  Lat:%.4f  Lon:%.4f",
                snap.latitude, snap.longitude);
        }

        float map_w = ImGui::GetContentRegionAvail().x;
        float map_h = ImGui::GetContentRegionAvail().y;

        if (snap.has_data && map_w > 10 && map_h > 10) {
            osm_map.draw(map_w, map_h);
        } else {
            ImGui::TextColored({0.5f,0.15f,0.18f,1.0f},
                "Waiting for GPS data to show map...");
        }

        ImGui::End();

        ImGui::Render();
        glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
        glClearColor(0.035f, 0.015f, 0.018f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl_ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();
}