#include "WifiController.h"
#include "UciUtil.h"

#define WIRELESS_PACKAGE "wireless"

static void respondWithWifi(Response *response, int code) {
    cJSON *body = cJSON_CreateObject();
    cJSON_AddItemToObject(body, "wireless", NylonUci_PackageToJson(WIRELESS_PACKAGE));
    cREST_set_json_response(response, code, body);
}

void wifiGetHandler(Request *request, Response *response) {
    (void)request;
    respondWithWifi(response, 200);
}

void wifiPutHandler(Request *request, Response *response) {
    wifiPatchHandler(request, response);
}

void wifiPostHandler(Request *request, Response *response) {
    (void)request;
    cREST_set_error_response(response, 405, "POST is not supported on /wifi, use PATCH to update a radio or SSID.");
}

void wifiDeleteHandler(Request *request, Response *response) {
    (void)request;
    cREST_set_error_response(response, 405, "DELETE is not supported on /wifi.");
}

void wifiPatchHandler(Request *request, Response *response) {
    const char *section = NULL;
    cJSON *field = NULL;
    int updated = 0;

    if (NULL == request->json) {
        cREST_set_error_response(response, 400, "Request body must be JSON.");
        return;
    }

    section = NylonUci_JsonGetString(request->json, "section", NULL);
    if (NULL == section) {
        cREST_set_error_response(response, 400, "Missing \"section\" field (e.g. \"default_radio0\").");
        return;
    }

    cJSON_ArrayForEach(field, request->json) {
        if (NULL == field->string || 0 == strcmp(field->string, "section")) {
            continue;
        }
        if (cJSON_IsString(field) && NylonUci_SetField(WIRELESS_PACKAGE, section, field->string, field->valuestring)) {
            updated++;
        }
    }

    if (updated > 0) {
        respondWithWifi(response, 200);
    } else {
        cREST_set_error_response(response, 400, "No valid fields were updated.");
    }
}
