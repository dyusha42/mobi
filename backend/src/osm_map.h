#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <GL/glew.h>

double lon2x(double lon, int z);
double lat2y(double lat, int z);
double x2lon(double x, int z);
double y2lat(double y, int z);

struct Tile {
    int z = 0, x = 0, y = 0;
    GLuint tex_id  = 0;
    bool   loaded  = false;
    int    width   = 256;
    int    height  = 256;
};

class OsmMap {
public:
    OsmMap();
    ~OsmMap();

    void setCenter(double lat, double lon) {
        m_center_lat = lat;
        m_center_lon = lon;
    }

    void setZoom(int z) { m_zoom = z; }
    int  getZoom() const { return m_zoom; }

    void draw(float win_w, float win_h);

private:
    double m_center_lat = 55.0;
    double m_center_lon = 82.9;
    int    m_zoom       = 14;

    std::unordered_map<std::string, Tile> m_cache;
    std::mutex m_cache_mutex;

    Tile& loadTile(int z, int x, int y);

    std::vector<unsigned char> fetchTile(int z, int x, int y);

    GLuint createTexture(unsigned char* data, int w, int h);

    std::string cachePath(int z, int x, int y);

    void ensureDir(const std::string& path);
};
