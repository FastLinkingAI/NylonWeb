#include "NetworkController.h"
#include "UciUtil.h"

#define NETWORK_PACKAGE "network"

static void respondWithNetwork(Response *response, int code) {
    cJSON *body = cJSON_CreateObject();
    cJSON_AddItemToObject(body, "network", NylonUci_PackageToJson(NETWORK_PACKAGE));
    cREST_set_json_response(response, code, body);
}

void networkGetHandler(Request *request, Response *response) {
    (void)request;
    respondWithNetwork(response, 200);
}

void networkPutHandler(Request *request, Response *response) {
    networkPatchHandler(request, response);
}

void networkPostHandler(Request *request, Response *response) {
    (void)request;
    cREST_set_error_response(response, 405, "POST is not supported on /network, use PATCH to update an interface.");
}

void networkDeleteHandler(Request *request, Response *response) {
    (void)request;
    cREST_set_error_response(response, 405, "DELETE is not supported on /network.");
}

void networkPatchHandler(Request *request, Response *response) {
    const char *section = NULL;
    cJSON *field = NULL;
    int updated = 0;

    if (NULL == request->json) {
        cREST_set_error_response(response, 400, "Request body must be JSON.");
        return;
    }

    section = NylonUci_JsonGetString(request->json, "section", NULL);
    if (NULL == section) {
        cREST_set_error_response(response, 400, "Missing \"section\" field (e.g. \"lan\" or \"wan\").");
        return;
    }

    cJSON_ArrayForEach(field, request->json) {
        if (NULL == field->string || 0 == strcmp(field->string, "section")) {
            continue;
        }
        if (cJSON_IsString(field) && NylonUci_SetField(NETWORK_PACKAGE, section, field->string, field->valuestring)) {
            updated++;
        }
    }

    if (updated > 0) {
        respondWithNetwork(response, 200);
    } else {
        cREST_set_error_response(response, 400, "No valid fields were updated.");
    }
}
