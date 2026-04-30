# GPS Location Server

Проект состоит из Android-приложения и backend-приложения на C++.

Android-приложение получает координаты и информацию о сотовой сети, отправляет их на сервер по ZeroMQ.  
C++ backend принимает данные, сохраняет их в PostgreSQL, отображает GUI с текущими координатами, графиками сигнала и картой OpenStreetMap.

Репозиторий: https://github.com/dyusha42/mobi


## Возможности

- получение GPS-координат с Android
- получение информации о сотах LTE / GSM / NR
- передача данных по ZeroMQ
- сохранение данных в PostgreSQL
- отображение текущих координат в GUI
- построение графиков сигнала по PCI
- отображение истории координат
- отображение OpenStreetMap карты
- кэширование тайлов OSM на диск

## Зависимости

### Backend
- CMake
- SDL2
- OpenGL
- GLEW
- ZeroMQ
- PostgreSQL libpq
- libcurl
- ImGui
- ImPlot
- nlohmann/json
- stb_image

### Android
- Android Studio
- Android SDK
- Kotlin
- Google Play Services Location
- Jeromq

## Установка зависимостей

### Ubuntu / WSL

```bash
sudo apt update
sudo apt install -y build-essential cmake pkg-config
sudo apt install -y libsdl2-dev libglew-dev libgl1-mesa-dev
sudo apt install -y libcurl4-openssl-dev libzmq3-dev libpq-dev
sudo apt install -y postgresql postgresql-contrib
```

Запуск PostgreSQL:

```bash
sudo service postgresql start
```

Создание базы данных:

```bash
sudo -u postgres psql
```

```sql
CREATE DATABASE gps_server_db;
\q
```

## Компиляция

```bash
mkdir -p build
cd build
cmake ..
make -j$(nproc)
```

## Запуск

### Backend

Из папки `build`:

```bash
./main
```

### Android

Открыть проект в Android Studio, запустить приложение на Android-эмуляторе или реальном устройстве, выдать разрешения на геолокацию и состояние телефона, затем запустить фоновый сервис на экране ZMQ Telemetry.

## Проверка базы данных

```bash
sudo -u postgres psql -d gps_server_db
```

```sql
\dt
SELECT * FROM gps_data LIMIT 10;
SELECT * FROM cell_data LIMIT 10;
```

## Архитектура ПО

### Android
- `ZmqActivity` — экран запуска фонового сервиса
- `BackgroundService` — получение координат и данных сети, формирование JSON, отправка на сервер

### Backend
- `main.cpp` — запуск серверного и GUI потоков
- `server.cpp` — приём JSON по ZeroMQ, парсинг данных, обновление состояния, запись в БД
- `db.cpp` — работа с PostgreSQL, создание таблиц, вставка данных
- `gui.cpp` — отображение координат, графиков, списка сот и карты
- `osm_map.cpp` — загрузка и отображение OSM-тайлов
- `common.h` — общие структуры данных и глобальное состояние

## Работа программы

1. Android получает GPS и данные о сотах
2. Android формирует JSON и отправляет его по ZeroMQ
3. C++ сервер принимает JSON
4. Сервер обновляет текущее состояние приложения
5. Сервер сохраняет данные в PostgreSQL
6. GUI отображает текущие координаты, графики сигнала и карту

## PostgreSQL

Используются две таблицы:

- `gps_data` — координаты и время
- `cell_data` — информация о сотах и параметрах сигнала

## OpenStreetMap

Карта отображается в отдельном окне GUI.  
Тайлы загружаются через curl и сохраняются в кэш:
tiles/zoom/x/y.png

Если тайл уже загружен, он берётся из кэша.

## Примечание

GUI отображает только текущее полученное значение.  
Из базы данных данные в GUI не загружаются.  
Графики сигнала строятся по мере поступления новых значений.

