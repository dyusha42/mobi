#include "osm_map.h"
#include "imgui.h"
#include "implot.h"

#include <curl/curl.h>
#include <stb_image.h>

#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>
#include <filesystem>
#include <algorithm>

#include "stb_image.h"

namespace fs = std::filesystem;

static const double PI  = 3.14159265358979323846;
static const double RAD = PI / 180.0;
static const double DEG = 180.0 / PI;

double lon2x(double lon, int z) {
    return (lon + 180.0) / 360.0 * (double)(1 << z);
}

double lat2y(double lat, int z) {
    return (1.0 - std::log(std::tan(lat * RAD) + 1.0 / std::cos(lat * RAD)) / PI)
           / 2.0 * (double)(1 << z);
}

double x2lon(double x, int z) {
    return x / (double)(1 << z) * 360.0 - 180.0;
}

double y2lat(double y, int z) {
    double n = PI - 2.0 * PI * y / (double)(1 << z);
    return DEG * std::atan(0.5 * (std::exp(n) - std::exp(-n)));
}

static size_t curlWrite(void* data, size_t size, size_t nmemb, void* userp) {
    size_t total = size * nmemb;
    auto& blob = *static_cast<std::vector<unsigned char>*>(userp);
    auto* ptr  = static_cast<unsigned char*>(data);
    blob.insert(blob.end(), ptr, ptr + total);
    return total;
}

OsmMap::OsmMap() {
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

OsmMap::~OsmMap() {
    for (auto& [key, tile] : m_cache) {
        if (tile.tex_id) glDeleteTextures(1, &tile.tex_id);
    }
    curl_global_cleanup();
}

std::string OsmMap::cachePath(int z, int x, int y) {
    return "tiles/" + std::to_string(z) + "/"
         + std::to_string(x) + "/"
         + std::to_string(y) + ".png";
}

void OsmMap::ensureDir(const std::string& path) {
    fs::path p(path);
    fs::create_directories(p.parent_path());
}

std::vector<unsigned char> OsmMap::fetchTile(int z, int x, int y) {
    std::vector<unsigned char> blob;

    std::string cpath = cachePath(z, x, y);
    if (fs::exists(cpath)) {
        std::ifstream f(cpath, std::ios::binary);
        blob.assign(std::istreambuf_iterator<char>(f), {});
        std::cout << "[OSM] Из кэша: " << cpath << "\n";
        return blob;
    }

    std::ostringstream url;
    url << "https://tile.openstreetmap.org/"
        << z << "/" << x << "/" << y << ".png";

    CURL* curl = curl_easy_init();
    if (!curl) return blob;

    curl_easy_setopt(curl, CURLOPT_URL,            url.str().c_str());
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS,     1L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT,      "gps-server/1.0");
    curl_easy_setopt(curl, CURLOPT_TIMEOUT,        5L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA,      (void*)&blob);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION,  curlWrite);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res == CURLE_OK && !blob.empty()) {
        ensureDir(cpath);
        std::ofstream f(cpath, std::ios::binary);
        f.write(reinterpret_cast<const char*>(blob.data()), blob.size());
        std::cout << "[OSM] Загружен: " << url.str() << "\n";
    } else {
        std::cerr << "[OSM] Ошибка загрузки: " << url.str() << "\n";
    }

    return blob;
}

GLuint OsmMap::createTexture(unsigned char* data, int w, int h) {
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, data);
    return id;
}

Tile& OsmMap::loadTile(int z, int x, int y) {
    std::string key = std::to_string(z) + "/" +
                      std::to_string(x) + "/" +
                      std::to_string(y);

    std::lock_guard<std::mutex> lk(m_cache_mutex);

    auto it = m_cache.find(key);
    if (it != m_cache.end() && it->second.loaded) {
        return it->second;
    }

    Tile& tile  = m_cache[key];
    tile.z = z; tile.x = x; tile.y = y;

    auto blob = fetchTile(z, x, y);
    if (blob.empty()) {
        tile.loaded = false;
        return tile;
    }

    int w = 256, h = 256, channels = 0;
    unsigned char* pixels = stbi_load_from_memory(
        blob.data(), (int)blob.size(),
        &w, &h, &channels, STBI_rgb_alpha
    );

    if (pixels) {
        tile.tex_id = createTexture(pixels, w, h);
        tile.width  = w;
        tile.height = h;
        tile.loaded = true;
        stbi_image_free(pixels);
    }

    return tile;
}

void OsmMap::draw(float win_w, float win_h) {
    int tiles_x = (int)std::ceil(win_w / 256.0f) + 2;
    int tiles_y = (int)std::ceil(win_h / 256.0f) + 2;

    double cx = lon2x(m_center_lon, m_zoom);
    double cy = lat2y(m_center_lat, m_zoom);

    int center_tx = (int)cx;
    int center_ty = (int)cy;

    double frac_x = cx - center_tx;
    double frac_y = cy - center_ty;

    int half_x = tiles_x / 2;
    int half_y = tiles_y / 2;

    int N = 1 << m_zoom;
    static const ImPlotAxisFlags axFlags =
        ImPlotAxisFlags_NoLabel    | ImPlotAxisFlags_NoGridLines |
        ImPlotAxisFlags_NoTickMarks| ImPlotAxisFlags_NoTickLabels|
        ImPlotAxisFlags_NoMenus    | ImPlotAxisFlags_NoHighlight;

    float plot_w = win_w / 256.0f;
    float plot_h = win_h / 256.0f;

    ImPlot::SetNextAxesLimits(
        cx - plot_w / 2.0, cx + plot_w / 2.0,
        cy - plot_h / 2.0, cy + plot_h / 2.0,
        ImGuiCond_Always
    );

    if (ImPlot::BeginPlot("##map", ImVec2(win_w, win_h),
            ImPlotFlags_NoLegend | ImPlotFlags_NoMouseText |
            ImPlotFlags_Equal))
    {
        ImPlot::SetupAxes(nullptr, nullptr, axFlags, axFlags | ImPlotAxisFlags_Invert);

        for (int dy = -half_y; dy <= half_y; dy++) {
            for (int dx = -half_x; dx <= half_x; dx++) {
                int tx = center_tx + dx;
                int ty = center_ty + dy;

                if (tx < 0 || tx >= N || ty < 0 || ty >= N) continue;

                Tile& tile = loadTile(m_zoom, tx, ty);
                if (!tile.loaded) continue;

                ImVec2 bmin((float)tx,       (float)ty);
                ImVec2 bmax((float)(tx + 1), (float)(ty + 1));

                ImVec2 uv0(0, 1);
                ImVec2 uv1(1, 0);
                ImVec4 tint(1, 1, 1, 1);

                ImPlot::PlotImage("##tile", (ImTextureID)(intptr_t)tile.tex_id,
                                  bmin, bmax, uv0, uv1, tint);
            }
        }

        double marker_x = cx;
        double marker_y = cy;
        
        ImPlotSpec spec;
        spec.Marker          = ImPlotMarker_Circle;
        spec.MarkerSize      = 8.0f;
        spec.MarkerFillColor = ImVec4(1.0f, 0.2f, 0.2f, 1.0f);
        spec.MarkerLineColor = ImVec4(1.0f, 0.2f, 0.2f, 0.5f);

        ImPlot::PlotScatter("##marker", &marker_x, &marker_y, 1, spec);

        ImPlot::EndPlot();
    }
}