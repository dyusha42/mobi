#include "server.h"
#include "db.h"

#include <zmq.hpp>
#include <nlohmann/json.hpp>

#include <iostream>
#include <fstream>
#include <chrono>
#include <ctime>

static void save_to_json(const Location& loc) {
    nlohmann::json root = nlohmann::json::array();
    {
        std::ifstream in("locations.json");
        if (in.is_open()) {
            try { in >> root; } catch (...) { root = nlohmann::json::array(); }
        }
    }

    nlohmann::json entry;
    entry["lat"]      = loc.latitude;
    entry["lon"]      = loc.longitude;
    entry["alt"]      = loc.altitude;
    entry["accuracy"] = loc.accuracy;
    entry["time"]     = loc.time;

    nlohmann::json cells_arr = nlohmann::json::array();
    for (const auto& c : loc.cells) {
        nlohmann::json cj;
        cj["type"]       = c.type;
        cj["mcc"]        = c.mcc;
        cj["mnc"]        = c.mnc;
        cj["registered"] = c.registered;

        if (c.type == "LTE") {
            cj["pci"]=c.pci; cj["tac"]=c.tac; cj["earfcn"]=c.earfcn; cj["band"]=c.band;
            cj["rsrp"]=c.rsrp; cj["rsrq"]=c.rsrq; cj["rssi"]=c.rssi;
            cj["rssnr"]=c.rssnr; cj["cqi"]=c.cqi; cj["ta"]=c.ta; cj["asu"]=c.asu;
        } else if (c.type == "GSM") {
            cj["lac"]=c.lac; cj["bsic"]=c.bsic; cj["arfcn"]=c.arfcn;
            cj["dbm"]=c.dbm; cj["rssi"]=c.rssi; cj["ta"]=c.ta;
        } else if (c.type == "NR") {
            cj["pci"]=c.pci; cj["tac"]=c.tac; cj["nrarfcn"]=c.nrarfcn; cj["band"]=c.band;
            cj["ssRsrp"]=c.ssRsrp; cj["ssRsrq"]=c.ssRsrq; cj["ssSinr"]=c.ssSinr;
        }
        cells_arr.push_back(cj);
    }
    entry["cells"] = cells_arr;
    root.push_back(entry);

    std::ofstream out("locations.json");
    out << root.dump(4);
}

void run_server(int port) {
    zmq::context_t context(1);
    zmq::socket_t  socket(context, zmq::socket_type::rep);
    socket.bind("tcp://*:" + std::to_string(port));

    std::cout << "[Server] Listening on port " << port << "...\n";

    while (g_running) {
        zmq::message_t request;
        zmq::pollitem_t items[] = { { socket, 0, ZMQ_POLLIN, 0 } };
        zmq::poll(items, 1, std::chrono::milliseconds(500));

        if (!(items[0].revents & ZMQ_POLLIN)) continue;

        auto result = socket.recv(request, zmq::recv_flags::none);
        if (!result) continue;

        std::string msg(static_cast<char*>(request.data()), request.size());
        std::cout << "[Server] Received: " << msg.substr(0, 80) << "...\n";

        try {
            auto json = nlohmann::json::parse(msg);

            Location new_loc;
            new_loc.latitude  = json.value("lat",      0.0);
            new_loc.longitude = json.value("lon",      0.0);
            new_loc.altitude  = json.value("alt",      0.0);
            new_loc.accuracy  = json.value("accuracy", 0.0f);
            new_loc.time      = json.value("time",     0LL);
            new_loc.has_data  = true;

            std::cout << "[Server] lat=" << new_loc.latitude
                      << " lon=" << new_loc.longitude
                      << " time=" << new_loc.time << "\n";

            auto tp = std::chrono::system_clock::from_time_t(new_loc.time / 1000);
            std::time_t t = std::chrono::system_clock::to_time_t(tp);
            char tbuf[64];
            std::strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", std::localtime(&t));
            new_loc.last_update = tbuf;

            if (json.contains("cells") && json["cells"].is_array()) {
                for (auto& c : json["cells"]) {
                    CellInfo ci;
                    ci.type       = c.value("type", "");
                    ci.mcc        = c.value("mcc",  "");
                    ci.mnc        = c.value("mnc",  "");
                    ci.registered = c.value("registered", false);

                    if (ci.type == "LTE") {
                        ci.pci=c.value("pci",0); ci.tac=c.value("tac",0);
                        ci.earfcn=c.value("earfcn",0); ci.band=c.value("band",0);
                        ci.rsrp=c.value("rsrp",0); ci.rsrq=c.value("rsrq",0);
                        ci.rssi=c.value("rssi",0); ci.rssnr=c.value("rssnr",0);
                        ci.cqi=c.value("cqi",0); ci.ta=c.value("ta",0); ci.asu=c.value("asu",0);
                    } else if (ci.type == "GSM") {
                        ci.lac=c.value("lac",0); ci.bsic=c.value("bsic",0);
                        ci.arfcn=c.value("arfcn",0); ci.dbm=c.value("dbm",0);
                        ci.rssi=c.value("rssi",0); ci.ta=c.value("ta",0);
                    } else if (ci.type == "NR") {
                        ci.pci=c.value("pci",0); ci.tac=c.value("tac",0);
                        ci.nrarfcn=c.value("nrarfcn",0); ci.band=c.value("band",0);
                        ci.ssRsrp=c.value("ssRsrp",0); ci.ssRsrq=c.value("ssRsrq",0);
                        ci.ssSinr=c.value("ssSinr",0);
                    }
                    new_loc.cells.push_back(ci);
                }
            }

            float cur_t = (float)(
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now().time_since_epoch()
                ).count() / 1000.0
            );

            {
                std::lock_guard<std::mutex> lk(g_location_mutex);
                g_location = new_loc;
            }

            {
                std::lock_guard<std::mutex> lk(g_history_mutex);

                g_coord_history.push_back({(float)new_loc.latitude, (float)new_loc.longitude});
                if ((int)g_coord_history.size() > MAX_COORD_HISTORY)
                    g_coord_history.pop_front();

                for (const auto& cell : new_loc.cells) {
                    if (cell.type != "LTE" && cell.type != "NR") continue;

                    PciHistory* hist = nullptr;
                    for (auto& h : g_pci_histories) {
                        if (h.pci == cell.pci) { hist = &h; break; }
                    }
                    if (!hist) {
                        g_pci_histories.push_back({});
                        hist = &g_pci_histories.back();
                        hist->pci = cell.pci;
                    }

                    float val_rsrp = (cell.type == "LTE") ? (float)cell.rsrp : (float)cell.ssRsrp;
                    float val_rssi = (cell.type == "LTE") ? (float)cell.rssi : 0.0f;
                    float val_sinr = (cell.type == "LTE") ? (float)cell.rssnr : (float)cell.ssSinr;

                    hist->add(cur_t, val_rsrp, val_rssi, val_sinr);
                }
            }

            save_to_json(new_loc);
            db_insert(new_loc);

            std::string reply = "OK";
            socket.send(zmq::buffer(reply), zmq::send_flags::none);

        } catch (const std::exception& e) {
            std::cerr << "[Server] Parse error: " << e.what() << "\n";
            std::string reply = "ERROR";
            socket.send(zmq::buffer(reply), zmq::send_flags::none);
        }
    }

    std::cout << "[Server] Thread finished.\n";
}