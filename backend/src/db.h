#pragma once
#include "common.h"
#include <string>

#define DB_HOST     "localhost"
#define DB_PORT     "5432"
#define DB_NAME     "gps_server_db"
#define DB_USER     "postgres"
#define DB_PASS     "postgres"

bool db_init();

void db_insert(const Location& loc);

void db_close();
