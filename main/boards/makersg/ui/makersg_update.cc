#include "makersg_update.h"

#include <cJSON.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <memory>

#include "board.h"

#define TAG "MakersgUpdate"

namespace makersg_update {

std::optional<Release> Fetch(bool vietnamese) {
    const std::string base = CONFIG_MAKERSG_UPDATE_URL;
    if (base.empty()) {
        return std::nullopt;
    }
    auto http = Board::GetInstance().GetNetwork()->CreateHttp(2);
    if (http == nullptr) {
        return std::nullopt;
    }
    http->SetTimeout(10000);
    if (auto opened = http->Open("GET", base + "/ota/" BOARD_NAME ".json"); !opened) {
        ESP_LOGW(TAG, "Cannot reach the update server: %s", opened.error().ToString().c_str());
        return std::nullopt;
    }
    const auto status = http->GetStatusCode();
    if (!status || *status != 200) {
        ESP_LOGW(TAG, "Update server answered %d", status ? *status : -1);
        http->Close();
        return std::nullopt;
    }
    const std::string body = http->ReadAll();
    http->Close();

    const std::unique_ptr<cJSON, decltype(&cJSON_Delete)> root(cJSON_Parse(body.c_str()), cJSON_Delete);
    const auto text = [&](const char* key) -> std::string {
        const cJSON* item = cJSON_GetObjectItem(root.get(), key);
        return cJSON_IsString(item) ? item->valuestring : "";
    };
    const cJSON* size = cJSON_GetObjectItem(root.get(), "size");
    Release release{text("version"), text("url"), cJSON_IsNumber(size) && size->valueint > 0 ? static_cast<size_t>(size->valueint) : 0,
                    text(vietnamese ? "notes_vi" : "notes_en")};
    // Chỉ nhận firmware nằm cùng nơi với file vừa đọc.
    if (release.version.empty() || release.size == 0 || release.url.rfind(base + "/", 0) != 0) {
        ESP_LOGW(TAG, "Ignoring a malformed update file");
        return std::nullopt;
    }
    ESP_LOGI(TAG, "Latest MakerSG release: %s", release.version.c_str());
    return release;
}

void RunTask(std::function<void()> work) {
    auto* boxed = new std::function<void()>(std::move(work));
    const auto entry = [](void* arg) {
        {
            const std::unique_ptr<std::function<void()>> run(static_cast<std::function<void()>*>(arg));
            (*run)();
        }
        vTaskDelete(nullptr);
    };
    if (xTaskCreate(entry, "makersg_update", 8192, boxed, 2, nullptr) != pdPASS) {
        ESP_LOGW(TAG, "Not enough memory for the update task");
        delete boxed;
    }
}

}  // namespace makersg_update
