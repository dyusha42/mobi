#pragma once
#include <string>
#include <vector>
#include <mutex>
#include <atomic>
#include <deque>

struct CellInfo {
    std::string type;
    std::string mcc, mnc;
    bool registered = false;
    // LTE
    int pci=0, tac=0, earfcn=0, band=0;
    int rsrp=0, rsrq=0, rssi=0, rssnr=0, cqi=0, ta=0, asu=0;
    // GSM
    int lac=0, bsic=0, arfcn=0, dbm=0;
    // NR
    int nrarfcn=0, ssRsrp=0, ssRsrq=0, ssSinr=0;
};

struct Location {
    double latitude  = 0.0;
    double longitude = 0.0;
    double altitude  = 0.0;
    float  accuracy  = 0.0f;
    long long time   = 0;
    std::string last_update = "No data";
    bool has_data = false;
    std::vector<CellInfo> cells;
};

struct PciHistory {
    int pci = 0;
    std::vector<float> times;
    std::vector<float> rsrp;
    std::vector<float> rssi;
    std::vector<float> sinr;
    static const int MAX = 100;

    void add(float t, float _rsrp, float _rssi, float _sinr) {
        if ((int)times.size() >= MAX) {
            times.erase(times.begin());
            rsrp.erase(rsrp.begin());
            rssi.erase(rssi.begin());
            sinr.erase(sinr.begin());
        }
        times.push_back(t);
        rsrp.push_back(_rsrp);
        rssi.push_back(_rssi);
        sinr.push_back(_sinr);
    }
};

struct HistoryPoint { float lat, lon; };
static const int MAX_COORD_HISTORY = 30;

extern std::mutex         g_location_mutex;
extern std::mutex         g_history_mutex;
extern std::atomic<bool>  g_running;

extern Location           g_location;

extern std::vector<PciHistory> g_pci_histories;

extern std::deque<HistoryPoint> g_coord_history;
