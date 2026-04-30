#include "common.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

std::mutex         g_location_mutex;
std::mutex         g_history_mutex;
std::atomic<bool>  g_running(true);

Location                g_location;
std::vector<PciHistory> g_pci_histories;
std::deque<HistoryPoint> g_coord_history;
