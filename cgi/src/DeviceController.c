#include "DeviceController.h"
#include "UciUtil.h"

#define DHCP_PACKAGE "dhcp"

static cJSON *hostsOnly(void) {
    cJSON *sections = NylonUci_PackageToJson(DHCP_PACKAGE);
    cJSON *filtered = cJSON_CreateArray();
    cJSON *section = NULL;

    cJSON_ArrayForEach(section, sections) {
        cJSON *type = cJSON_GetObjectItemCaseSensitive(section, "type");
        if (type && cJSON_IsString(type) && 0 == strcmp(type->valuestring, "host")) {
            cJSON_AddItemToArray(filtered, cJSON_Duplicate(section, 1));
        }
    }
    cJSON_Delete(sections);
    return filtered;
}

static void respondWithDevices(Response *response, int code) {
    cJSON *body = cJSON_CreateObject();
    cJSON_AddItemToObject(body, "devices", hostsOnly());
    cREST_set_json_response(response, code, body);
}

void deviceGetHandler(Request *request, Response *response) {
    (void)request;
    respondWithDevices(response, 200);
}

void devicePutHandler(Request *request, Response *response) {
    devicePatchHandler(request, response);
}

void devicePostHandler(Request *request, Response *response) {
    char newName[64];

    if (NULL == request->json) {
        cREST_set_error_response(response, 400, "Request body must be JSON.");
        return;
    }

    if (NylonUci_AddEntry(DHCP_PACKAGE, "host", request->json, newName, sizeof(newName))) {
        respondWithDevices(response, 201);
    } else {
        cREST_set_error_response(response, 500, "Failed to add device.");
    }
}

void deviceDeleteHandler(Request *request, Response *response) {
    const char *section = cREST_get_param(request, "section");

    if (NULL == section) {
        cREST_set_error_response(response, 400, "Missing \"section\" query parameter.");
        return;
    }

    if (NylonUci_DeleteEntry(DHCP_PACKAGE, section)) {
        respondWithDevices(response, 200);
    } else {
        cREST_set_error_response(response, 404, "Device not found.");
    }
}

void devicePatchHandler(Request *request, Response *response) {
    const char *section = NULL;
    cJSON *field = NULL;
    int updated = 0;

    if (NULL == request->json) {
        cREST_set_error_response(response, 400, "Request body must be JSON.");
        return;
    }

    section = NylonUci_JsonGetString(request->json, "section", NULL);
    if (NULL == section) {
        cREST_set_error_response(response, 400, "Missing \"section\" field.");
        return;
    }

    cJSON_ArrayForEach(field, request->json) {
        if (NULL == field->string || 0 == strcmp(field->string, "section")) {
            continue;
        }
        if (cJSON_IsString(field) && NylonUci_SetField(DHCP_PACKAGE, section, field->string, field->valuestring)) {
            updated++;
        }
    }

    if (updated > 0) {
        respondWithDevices(response, 200);
    } else {
        cREST_set_error_response(response, 400, "No valid fields were updated.");
    }
}
