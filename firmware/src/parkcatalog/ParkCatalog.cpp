#include "ParkCatalog.h"

ParkCatalog *ParkCatalog::m_instance = nullptr;

ParkCatalog *ParkCatalog::getInstance() {
    if (m_instance == nullptr) {
        m_instance = new ParkCatalog();
    }
    return m_instance;
}

void ParkCatalog::syncWithApi() {
    m_apiStatus = ApiStatus::Loading;

    m_http->useHTTP10(true); // No "chunked" answer, so the stream holds only JSON
    m_http->begin(m_url);

    const int httpCode = m_http->GET();

    Serial.printf("Queue-Times answered with code %d\n", httpCode);
    m_apiStatus = (httpCode == 200) ? ApiStatus::Online : ApiStatus::Offline;

    if (httpCode != 200) {
        Serial.printf("Failed to fetch parks data: %s\n", m_http->errorToString(httpCode).c_str());
        m_http->end();
        return;
    }

    JsonDocument filter;
    JsonObject parkFilter = filter[0]["parks"][0].to<JsonObject>();
    parkFilter["id"] = true;
    parkFilter["name"] = true;
    parkFilter["country"] = true;
    parkFilter["latitude"] = true;
    parkFilter["longitude"] = true;

    JsonDocument doc;
    Serial.printf("Before parsing: %u bytes free, largest block %u\n", ESP.getFreeHeap(), ESP.getMaxAllocHeap());
    DeserializationError error = deserializeJson(doc, m_http->getStream(), DeserializationOption::Filter(filter));
    m_http->end();

    if (error) {
        Serial.printf("Failed to parse JSON: %s\n", error.c_str());
        m_apiStatus = ApiStatus::Offline;
        return;
    }

    m_parks.clear();
    for (JsonObject company : doc.as<JsonArray>()) {
        for (JsonObject parkObj : company["parks"].as<JsonArray>()) {
            Park park;
            park.id = parkObj["id"];
            park.name = parkObj["name"].as<String>();
            park.country = parkObj["country"].as<String>();
            park.latitude = parkObj["latitude"];
            park.longitude = parkObj["longitude"];
            m_parks.push_back(park);
        }
    }

    Serial.printf("%d parks loaded, memory free: %d bytes\n", m_parks.size(), ESP.getFreeHeap());
}
