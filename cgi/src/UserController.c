#include "UserController.h"
#include "UciUtil.h"

#include <stdio.h>

#define USERS_PACKAGE "users"

static cJSON *findUserSection(const char *username) {
    cJSON *sections = NylonUci_PackageToJson(USERS_PACKAGE);
    cJSON *section = NULL;
    cJSON *found = NULL;

    if (NULL == username) {
        cJSON_Delete(sections);
        return NULL;
    }

    cJSON_ArrayForEach(section, sections) {
        cJSON *uname = cJSON_GetObjectItemCaseSensitive(section, "username");
        if (uname && cJSON_IsString(uname) && 0 == strcmp(uname->valuestring, username)) {
            found = cJSON_Duplicate(section, 1);
            break;
        }
    }

    cJSON_Delete(sections);
    return found;
}

void userGetHandler(Request *request, Response *response) {
    cJSON *sections = NylonUci_PackageToJson(USERS_PACKAGE);
    cJSON *section = NULL;
    cJSON *list = cJSON_CreateArray();
    cJSON *body = NULL;
    (void)request;

    cJSON_ArrayForEach(section, sections) {
        cJSON *entry = cJSON_CreateObject();
        cJSON *uname = cJSON_GetObjectItemCaseSensitive(section, "username");
        cJSON *role = cJSON_GetObjectItemCaseSensitive(section, "role");

        cJSON_AddStringToObject(entry, "username", (uname && cJSON_IsString(uname)) ? uname->valuestring : "");
        cJSON_AddStringToObject(entry, "role", (role && cJSON_IsString(role)) ? role->valuestring : "");
        cJSON_AddItemToArray(list, entry);
    }
    cJSON_Delete(sections);

    body = cJSON_CreateObject();
    cJSON_AddItemToObject(body, "users", list);
    cREST_set_json_response(response, 200, body);
}

void userPutHandler(Request *request, Response *response) {
    (void)request;
    cREST_set_error_response(response, 405, "PUT is not supported on /user.");
}

void userPostHandler(Request *request, Response *response) {
    const char *username = NULL;
    const char *password = NULL;
    cJSON *user = NULL;

    if (NULL == request->json) {
        cREST_set_error_response(response, 400, "Request body must be JSON.");
        return;
    }

    username = NylonUci_JsonGetString(request->json, "username", NULL);
    password = NylonUci_JsonGetString(request->json, "password", NULL);

    if (NULL == username || NULL == password) {
        cREST_set_error_response(response, 400, "\"username\" and \"password\" are required.");
        return;
    }

    user = findUserSection(username);

    if (user) {
        cJSON *storedPassword = cJSON_GetObjectItemCaseSensitive(user, "password");
        if (storedPassword && cJSON_IsString(storedPassword) && 0 == strcmp(storedPassword->valuestring, password)) {
            cJSON *body = cJSON_CreateObject();
            char token[128];

            snprintf(token, sizeof(token), "nylonweb-%s-session", username);
            cJSON_AddBoolToObject(body, "success", 1);
            cJSON_AddStringToObject(body, "token", token);
            cJSON_AddStringToObject(body, "username", username);

            cJSON_Delete(user);
            cREST_set_json_response(response, 200, body);
            return;
        }
        cJSON_Delete(user);
    }

    cREST_set_error_response(response, 401, "Invalid username or password.");
}

void userDeleteHandler(Request *request, Response *response) {
    (void)request;
    cREST_set_error_response(response, 405, "DELETE is not supported on /user.");
}

void userPatchHandler(Request *request, Response *response) {
    const char *username = NULL;
    const char *password = NULL;
    const char *newPassword = NULL;
    cJSON *user = NULL;

    if (NULL == request->json) {
        cREST_set_error_response(response, 400, "Request body must be JSON.");
        return;
    }

    username = NylonUci_JsonGetString(request->json, "username", NULL);
    password = NylonUci_JsonGetString(request->json, "password", NULL);
    newPassword = NylonUci_JsonGetString(request->json, "newPassword", NULL);

    if (NULL == username || NULL == password || NULL == newPassword) {
        cREST_set_error_response(response, 400, "\"username\", \"password\" and \"newPassword\" are required.");
        return;
    }

    user = findUserSection(username);

    if (user) {
        cJSON *storedPassword = cJSON_GetObjectItemCaseSensitive(user, "password");
        cJSON *ref = cJSON_GetObjectItemCaseSensitive(user, "ref");

        if (storedPassword && cJSON_IsString(storedPassword) && 0 == strcmp(storedPassword->valuestring, password) &&
            ref && cJSON_IsString(ref)) {
            if (NylonUci_SetField(USERS_PACKAGE, ref->valuestring, "password", newPassword)) {
                cJSON *body = cJSON_CreateObject();
                cJSON_AddBoolToObject(body, "success", 1);
                cJSON_Delete(user);
                cREST_set_json_response(response, 200, body);
                return;
            }
        }
        cJSON_Delete(user);
    }

    cREST_set_error_response(response, 401, "Invalid username or current password.");
}
