#include "StatusController.h"
#include "UciUtil.h"

#include <stdio.h>

#define SYSTEM_PACKAGE "system"
#define WIRELESS_PACKAGE "wireless"
#define FIREWALL_PACKAGE "firewall"
#define DHCP_PACKAGE "dhcp"

static double readUptimeSeconds(void) {
    FILE *fp = fopen("/proc/uptime", "r");
    double uptime = 0.0;

    if (fp) {
        if (1 != fscanf(fp, "%lf", &uptime)) {
            uptime = 0.0;
        }
        fclose(fp);
    }
    return uptime;
}

static void readMemInfo(long *totalKb, long *freeKb, long *availableKb) {
    FILE *fp = fopen("/proc/meminfo", "r");
    char line[256];

    *totalKb = 0;
    *freeKb = 0;
    *availableKb = 0;

    if (NULL == fp) {
        return;
    }

    while (fgets(line, sizeof(line), fp)) {
        long value = 0;
        if (1 == sscanf(line, "MemTotal: %ld kB", &value)) {
            *totalKb = value;
        } else if (1 == sscanf(line, "MemFree: %ld kB", &value)) {
            *freeKb = value;
        } else if (1 == sscanf(line, "MemAvailable: %ld kB", &value)) {
            *availableKb = value;
        }
    }
    fclose(fp);
}

static int countSectionsOfType(const char *package, const char *type) {
    cJSON *sections = NylonUci_PackageToJson(package);
    cJSON *section = NULL;
    int count = 0;

    cJSON_ArrayForEach(section, sections) {
        cJSON *t = cJSON_GetObjectItemCaseSensitive(section, "type");
        if (t && cJSON_IsString(t) && 0 == strcmp(t->valuestring, type)) {
            count++;
        }
    }
    cJSON_Delete(sections);
    return count;
}

static int countEnabledWifi(void) {
    cJSON *sections = NylonUci_PackageToJson(WIRELESS_PACKAGE);
    cJSON *section = NULL;
    int count = 0;

    cJSON_ArrayForEach(section, sections) {
        cJSON *t = cJSON_GetObjectItemCaseSensitive(section, "type");
        cJSON *disabled = cJSON_GetObjectItemCaseSensitive(section, "disabled");

        if (t && cJSON_IsString(t) && 0 == strcmp(t->valuestring, "wifi-iface")) {
            if (NULL == disabled || (cJSON_IsString(disabled) && 0 == strcmp(disabled->valuestring, "0"))) {
                count++;
            }
        }
    }
    cJSON_Delete(sections);
    return count;
}

void statusGetHandler(Request *request, Response *response) {
    cJSON *body = cJSON_CreateObject();
    cJSON *systemSections = NylonUci_PackageToJson(SYSTEM_PACKAGE);
    const char *hostname = "NylonWeb-Router";
    long totalKb = 0;
    long freeKb = 0;
    long availableKb = 0;
    (void)request;

    if (cJSON_GetArraySize(systemSections) > 0) {
        cJSON *first = cJSON_GetArrayItem(systemSections, 0);
        cJSON *hn = cJSON_GetObjectItemCaseSensitive(first, "hostname");
        if (hn && cJSON_IsString(hn)) {
            hostname = hn->valuestring;
        }
    }

    readMemInfo(&totalKb, &freeKb, &availableKb);

    cJSON_AddStringToObject(body, "hostname", hostname);
    cJSON_AddNumberToObject(body, "uptime", readUptimeSeconds());
    cJSON_AddNumberToObject(body, "memTotalKb", (double)totalKb);
    cJSON_AddNumberToObject(body, "memFreeKb", (double)freeKb);
    cJSON_AddNumberToObject(body, "memAvailableKb", (double)availableKb);
    cJSON_AddNumberToObject(body, "wifiNetworks", countSectionsOfType(WIRELESS_PACKAGE, "wifi-iface"));
    cJSON_AddNumberToObject(body, "wifiNetworksEnabled", countEnabledWifi());
    cJSON_AddNumberToObject(body, "firewallRules", countSectionsOfType(FIREWALL_PACKAGE, "rule"));
    cJSON_AddNumberToObject(body, "connectedDevices", countSectionsOfType(DHCP_PACKAGE, "host"));

    cJSON_Delete(systemSections);
    cREST_set_json_response(response, 200, body);
}

void statusPutHandler(Request *request, Response *response) {
    (void)request;
    cREST_set_error_response(response, 405, "PUT is not supported on /status.");
}

void statusPostHandler(Request *request, Response *response) {
    (void)request;
    cREST_set_error_response(response, 405, "POST is not supported on /status.");
}

void statusDeleteHandler(Request *request, Response *response) {
    (void)request;
    cREST_set_error_response(response, 405, "DELETE is not supported on /status.");
}

void statusPatchHandler(Request *request, Response *response) {
    (void)request;
    cREST_set_error_response(response, 405, "PATCH is not supported on /status.");
}
