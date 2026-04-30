#include "db.h"
#include <libpq-fe.h>
#include <iostream>
#include <sstream>

static PGconn* g_conn = nullptr;

bool db_init() {
    std::string info =
        std::string("host=")     + DB_HOST +
        " port="     + DB_PORT   +
        " dbname="   + DB_NAME   +
        " user="     + DB_USER   +
        " password=" + DB_PASS;

    g_conn = PQconnectdb(info.c_str());

    if (PQstatus(g_conn) != CONNECTION_OK) {
        std::cerr << "[DB] Ошибка подключения: " << PQerrorMessage(g_conn) << "\n";
        PQfinish(g_conn);
        g_conn = nullptr;
        return false;
    }

    std::cout << "[DB] Подключение успешно!\n";

    const char* create_gps =
        "CREATE TABLE IF NOT EXISTS gps_data ("
        "  id        SERIAL PRIMARY KEY,"
        "  lat       REAL,"
        "  lon       REAL,"
        "  alt       REAL,"
        "  accuracy  REAL,"
        "  timestamp BIGINT"
        ");";

    PGresult* res = PQexec(g_conn, create_gps);
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        std::cerr << "[DB] Ошибка создания таблицы gps_data: "
                  << PQerrorMessage(g_conn) << "\n";
        PQclear(res);
        return false;
    }
    PQclear(res);

    const char* create_cells =
        "CREATE TABLE IF NOT EXISTS cell_data ("
        "  id         SERIAL PRIMARY KEY,"
        "  gps_id     INTEGER REFERENCES gps_data(id),"
        "  type       VARCHAR(8),"
        "  mcc        VARCHAR(8),"
        "  mnc        VARCHAR(8),"
        "  pci        INTEGER,"
        "  tac        INTEGER,"
        "  rsrp       INTEGER,"
        "  rsrq       INTEGER,"
        "  rssi       INTEGER,"
        "  rssnr      INTEGER,"
        "  dbm        INTEGER,"
        "  ss_rsrp    INTEGER,"
        "  ss_rsrq    INTEGER,"
        "  ss_sinr    INTEGER,"
        "  registered BOOLEAN"
        ");";

    res = PQexec(g_conn, create_cells);
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        std::cerr << "[DB] Ошибка создания таблицы cell_data: "
                  << PQerrorMessage(g_conn) << "\n";
        PQclear(res);
        return false;
    }
    PQclear(res);

    std::cout << "[DB] Таблицы готовы.\n";
    return true;
}

void db_insert(const Location& loc) {
    if (!g_conn) return;

    std::string lat_s  = std::to_string(loc.latitude);
    std::string lon_s  = std::to_string(loc.longitude);
    std::string alt_s  = std::to_string(loc.altitude);
    std::string acc_s  = std::to_string(loc.accuracy);
    std::string time_s = std::to_string(loc.time);

    const char* gps_params[] = {
        lat_s.c_str(), lon_s.c_str(), alt_s.c_str(),
        acc_s.c_str(), time_s.c_str()
    };

    PGresult* res = PQexecParams(
        g_conn,
        "INSERT INTO gps_data (lat, lon, alt, accuracy, timestamp) "
        "VALUES ($1, $2, $3, $4, $5) RETURNING id",
        5, NULL, gps_params, NULL, NULL, 0
    );

    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        std::cerr << "[DB] Ошибка вставки GPS: " << PQerrorMessage(g_conn) << "\n";
        PQclear(res);
        return;
    }

    std::string gps_id_str = PQgetvalue(res, 0, 0);
    PQclear(res);

    for (const auto& c : loc.cells) {
        std::string type_s   = c.type;
        std::string mcc_s    = c.mcc;
        std::string mnc_s    = c.mnc;
        std::string pci_s    = std::to_string(c.pci);
        std::string tac_s    = std::to_string(c.tac);
        std::string rsrp_s   = std::to_string(c.rsrp);
        std::string rsrq_s   = std::to_string(c.rsrq);
        std::string rssi_s   = std::to_string(c.rssi);
        std::string rssnr_s  = std::to_string(c.rssnr);
        std::string dbm_s    = std::to_string(c.dbm);
        std::string ssrsrp_s = std::to_string(c.ssRsrp);
        std::string ssrsrq_s = std::to_string(c.ssRsrq);
        std::string sssinr_s = std::to_string(c.ssSinr);
        std::string reg_s    = c.registered ? "true" : "false";

        const char* cell_params[] = {
            gps_id_str.c_str(),
            type_s.c_str(), mcc_s.c_str(), mnc_s.c_str(),
            pci_s.c_str(), tac_s.c_str(),
            rsrp_s.c_str(), rsrq_s.c_str(), rssi_s.c_str(), rssnr_s.c_str(),
            dbm_s.c_str(),
            ssrsrp_s.c_str(), ssrsrq_s.c_str(), sssinr_s.c_str(),
            reg_s.c_str()
        };

        PGresult* cres = PQexecParams(
            g_conn,
            "INSERT INTO cell_data "
            "(gps_id, type, mcc, mnc, pci, tac, rsrp, rsrq, rssi, rssnr, "
            " dbm, ss_rsrp, ss_rsrq, ss_sinr, registered) "
            "VALUES ($1,$2,$3,$4,$5,$6,$7,$8,$9,$10,$11,$12,$13,$14,$15)",
            15, NULL, cell_params, NULL, NULL, 0
        );

        if (PQresultStatus(cres) != PGRES_COMMAND_OK) {
            std::cerr << "[DB] Ошибка вставки cell: " << PQerrorMessage(g_conn) << "\n";
        }
        PQclear(cres);
    }

    std::cout << "[DB] Данные вставлены (gps_id=" << gps_id_str << ")\n";
}

void db_close() {
    if (g_conn) {
        PQfinish(g_conn);
        g_conn = nullptr;
        std::cout << "[DB] Соединение закрыто.\n";
    }
}
