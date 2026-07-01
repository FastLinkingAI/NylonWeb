#include "FirewallController.h"
#include "UciUtil.h"

#define FIREWALL_PACKAGE "firewall"

static void respondWithFirewall(Response *response, int code) {
    cJSON *body = cJSON_CreateObject();
    cJSON_AddItemToObject(body, "firewall", NylonUci_PackageToJson(FIREWALL_PACKAGE));
    cREST_set_json_response(response, code, body);
}

void firewallGetHandler(Request *request, Response *response) {
    (void)request;
    respondWithFirewall(response, 200);
}

void firewallPutHandler(Request *request, Response *response) {
    firewallPatchHandler(request, response);
}

void firewallPostHandler(Request *request, Response *response) {
    char newName[64];
    const char *type = NULL;

    if (NULL == request->json) {
        cREST_set_error_response(response, 400, "Request body must be JSON.");
        return;
    }

    type = NylonUci_JsonGetString(request->json, "type", "rule");

    if (NylonUci_AddEntry(FIREWALL_PACKAGE, type, request->json, newName, sizeof(newName))) {
        respondWithFirewall(response, 201);
    } else {
        cREST_set_error_response(response, 500, "Failed to add firewall rule.");
    }
}

void firewallDeleteHandler(Request *request, Response *response) {
    const char *section = cREST_get_param(request, "section");

    if (NULL == section) {
        cREST_set_error_response(response, 400, "Missing \"section\" query parameter.");
        return;
    }

    if (NylonUci_DeleteEntry(FIREWALL_PACKAGE, section)) {
        respondWithFirewall(response, 200);
    } else {
        cREST_set_error_response(response, 404, "Section not found.");
    }
}

void firewallPatchHandler(Request *request, Response *response) {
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
        if (NULL == field->string || 0 == strcmp(field->string, "section") || 0 == strcmp(field->string, "type")) {
            continue;
        }
        if (cJSON_IsString(field) && NylonUci_SetField(FIREWALL_PACKAGE, section, field->string, field->valuestring)) {
            updated++;
        }
    }

    if (updated > 0) {
        respondWithFirewall(response, 200);
    } else {
        cREST_set_error_response(response, 400, "No valid fields were updated.");
    }
}
