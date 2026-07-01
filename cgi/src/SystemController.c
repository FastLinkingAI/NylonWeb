#include "SystemController.h"
#include "UciUtil.h"

#define SYSTEM_PACKAGE "system"

static void respondWithSystem(Response *response, int code) {
    cJSON *body = cJSON_CreateObject();
    cJSON_AddItemToObject(body, "system", NylonUci_PackageToJson(SYSTEM_PACKAGE));
    cREST_set_json_response(response, code, body);
}

void systemGetHandler(Request *request, Response *response) {
    (void)request;
    respondWithSystem(response, 200);
}

void systemPutHandler(Request *request, Response *response) {
    systemPatchHandler(request, response);
}

void systemPostHandler(Request *request, Response *response) {
    (void)request;
    cREST_set_error_response(response, 405, "POST is not supported on /system, use PATCH to update settings.");
}

void systemDeleteHandler(Request *request, Response *response) {
    (void)request;
    cREST_set_error_response(response, 405, "DELETE is not supported on /system.");
}

void systemPatchHandler(Request *request, Response *response) {
    const char *section = NULL;
    cJSON *field = NULL;
    int updated = 0;

    if (NULL == request->json) {
        cREST_set_error_response(response, 400, "Request body must be JSON.");
        return;
    }

    section = NylonUci_JsonGetString(request->json, "section", "@system[0]");

    cJSON_ArrayForEach(field, request->json) {
        if (NULL == field->string || 0 == strcmp(field->string, "section")) {
            continue;
        }
        if (cJSON_IsString(field) && NylonUci_SetField(SYSTEM_PACKAGE, section, field->string, field->valuestring)) {
            updated++;
        }
    }

    if (updated > 0) {
        respondWithSystem(response, 200);
    } else {
        cREST_set_error_response(response, 400, "No valid fields were updated.");
    }
}
