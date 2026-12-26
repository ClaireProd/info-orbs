#ifndef PARK_CATALOG_H
#define PARK_CATALOG_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <vector>

enum class ApiStatus {
    Unknown,
    Paused,
    Loading,
    Online,
    Offline
};

struct Park {
    uint16_t id;
    String name;
    String country;
    float latitude;
    float longitude;
};

class ParkCatalog {
public:
    static ParkCatalog *getInstance();
    const std::vector<Park> &getParks() const { return m_parks; }
    void syncWithApi();
    ApiStatus getApiStatus() const {
        if (WiFi.status() != WL_CONNECTED && m_apiStatus != ApiStatus::Unknown) {
            return ApiStatus::Paused;
        }
        return m_apiStatus;
    }
    Park *findByID(uint16_t id) {
        for (auto &park : m_parks) {
            if (park.id == id) {
                return &park;
            }
        }
        return nullptr;
    }

private:
    ParkCatalog() = default;

    static ParkCatalog *m_instance;

    std::vector<Park> m_parks;
    ApiStatus m_apiStatus = ApiStatus::Unknown;

    HTTPClient *m_http = new HTTPClient();
    const String m_url = "https://queue-times.com/parks.json";
};

#endif // PARK_CATALOG_H
