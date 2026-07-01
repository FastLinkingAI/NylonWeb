#include "UciUtil.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define UCI_CONFDIR "/etc/config"
#define UCI_EXPR_SIZE 512
#define UCI_VALUE_SIZE 512
#define UCI_REF_SIZE 128

static struct uci_context *open_context(void) {
    struct uci_context *ctx = uci_alloc_context();
    if (ctx) {
        uci_set_confdir(ctx, UCI_CONFDIR);
    }
    return ctx;
}

static cJSON *option_to_json(struct uci_option *option) {
    if (UCI_TYPE_STRING == option->type) {
        return cJSON_CreateString(option->v.string ? option->v.string : "");
    }

    {
        cJSON *array = cJSON_CreateArray();
        struct uci_element *item = NULL;
        uci_foreach_element(&option->v.list, item) {
            cJSON_AddItemToArray(array, cJSON_CreateString(item->name ? item->name : ""));
        }
        return array;
    }
}

/* Anonymous uci sections don't have a stable, human readable name - they
 * only have a "@type[index]" address. This returns that index (position
 * among sections of the same type). */
static int type_index_of(struct uci_package *pkg, struct uci_section *target) {
    int index = 0;
    struct uci_element *element = NULL;

    uci_foreach_element(&pkg->sections, element) {
        struct uci_section *section = uci_to_section(element);
        if (section == target) {
            return index;
        }
        if (0 == strcmp(section->type, target->type)) {
            index++;
        }
    }
    return index;
}

cJSON *NylonUci_PackageToJson(const char *package) {
    struct uci_context *ctx = open_context();
    struct uci_package *pkg = NULL;
    cJSON *result = cJSON_CreateArray();
    struct uci_element *element = NULL;

    if (NULL == ctx) {
        return result;
    }

    if (UCI_OK != uci_load(ctx, package, &pkg) || NULL == pkg) {
        uci_free_context(ctx);
        return result;
    }

    uci_foreach_element(&pkg->sections, element) {
        struct uci_section *section = uci_to_section(element);
        struct uci_element *optElement = NULL;
        cJSON *sectionObj = cJSON_CreateObject();
        char ref[UCI_REF_SIZE];

        if (section->anonymous) {
            snprintf(ref, sizeof(ref), "@%s[%d]", section->type, type_index_of(pkg, section));
        } else {
            snprintf(ref, sizeof(ref), "%s", section->e.name);
        }

        cJSON_AddStringToObject(sectionObj, "name", section->e.name);
        cJSON_AddStringToObject(sectionObj, "ref", ref);
        cJSON_AddStringToObject(sectionObj, "type", section->type);
        cJSON_AddBoolToObject(sectionObj, "anonymous", section->anonymous ? 1 : 0);
        cJSON_AddNumberToObject(sectionObj, "index", type_index_of(pkg, section));

        uci_foreach_element(&section->options, optElement) {
            struct uci_option *option = uci_to_option(optElement);
            cJSON_AddItemToObject(sectionObj, option->e.name, option_to_json(option));
        }

        cJSON_AddItemToArray(result, sectionObj);
    }

    uci_unload(ctx, pkg);
    uci_free_context(ctx);
    return result;
}

int NylonUci_SetField(const char *package, const char *section, const char *option, const char *value) {
    struct uci_context *ctx = open_context();
    struct uci_ptr ptr;
    char expr[UCI_EXPR_SIZE];
    int ok = 0;

    if (NULL == ctx || NULL == package || NULL == section || NULL == option) {
        if (ctx) {
            uci_free_context(ctx);
        }
        return 0;
    }

    snprintf(expr, sizeof(expr), "%s.%s.%s=%s", package, section, option, value ? value : "");

    memset(&ptr, 0x00, sizeof(ptr));
    if (UCI_OK == uci_lookup_ptr(ctx, &ptr, expr, true) && (ptr.flags & UCI_LOOKUP_COMPLETE)) {
        if (UCI_OK == uci_set(ctx, &ptr)) {
            uci_save(ctx, ptr.p);
            uci_commit(ctx, &ptr.p, false);
            ok = 1;
        }
    }

    uci_free_context(ctx);
    return ok;
}

int NylonUci_AddEntry(const char *package, const char *type, cJSON *fields, char *out_name, size_t out_name_size) {
    struct uci_context *ctx = open_context();
    struct uci_package *pkg = NULL;
    struct uci_section *section = NULL;
    int ok = 0;

    if (NULL == ctx || NULL == package || NULL == type) {
        if (ctx) {
            uci_free_context(ctx);
        }
        return 0;
    }

    if (UCI_OK != uci_load(ctx, package, &pkg) || NULL == pkg) {
        uci_free_context(ctx);
        return 0;
    }

    if (UCI_OK == uci_add_section(ctx, pkg, type, &section)) {
        char section_name[UCI_REF_SIZE];
        cJSON *field = NULL;

        strncpy(section_name, section->e.name, sizeof(section_name) - 1);
        section_name[sizeof(section_name) - 1] = '\0';

        if (fields) {
            cJSON_ArrayForEach(field, fields) {
                char expr[UCI_EXPR_SIZE];
                char value[UCI_VALUE_SIZE];
                struct uci_ptr fieldPtr;

                if (NULL == field->string) {
                    continue;
                }
                if (0 == strcmp(field->string, "section") || 0 == strcmp(field->string, "type")) {
                    continue;
                }

                if (cJSON_IsString(field)) {
                    snprintf(value, sizeof(value), "%s", field->valuestring ? field->valuestring : "");
                } else if (cJSON_IsNumber(field)) {
                    snprintf(value, sizeof(value), "%.0f", field->valuedouble);
                } else if (cJSON_IsBool(field)) {
                    snprintf(value, sizeof(value), "%s", cJSON_IsTrue(field) ? "1" : "0");
                } else {
                    continue;
                }

                snprintf(expr, sizeof(expr), "%s.%s.%s=%s", package, section_name, field->string, value);

                memset(&fieldPtr, 0x00, sizeof(fieldPtr));
                if (UCI_OK == uci_lookup_ptr(ctx, &fieldPtr, expr, true) && (fieldPtr.flags & UCI_LOOKUP_COMPLETE)) {
                    uci_set(ctx, &fieldPtr);
                }
            }
        }

        uci_save(ctx, pkg);
        uci_commit(ctx, &pkg, false);

        if (out_name && out_name_size > 0) {
            strncpy(out_name, section_name, out_name_size - 1);
            out_name[out_name_size - 1] = '\0';
        }
        ok = 1;
    }

    if (pkg) {
        uci_unload(ctx, pkg);
    }
    uci_free_context(ctx);
    return ok;
}

int NylonUci_DeleteEntry(const char *package, const char *section) {
    struct uci_context *ctx = open_context();
    struct uci_ptr ptr;
    char expr[UCI_EXPR_SIZE];
    int ok = 0;

    if (NULL == ctx || NULL == package || NULL == section) {
        if (ctx) {
            uci_free_context(ctx);
        }
        return 0;
    }

    snprintf(expr, sizeof(expr), "%s.%s", package, section);

    memset(&ptr, 0x00, sizeof(ptr));
    if (UCI_OK == uci_lookup_ptr(ctx, &ptr, expr, true) && (ptr.flags & UCI_LOOKUP_COMPLETE)) {
        if (UCI_OK == uci_delete(ctx, &ptr)) {
            uci_save(ctx, ptr.p);
            uci_commit(ctx, &ptr.p, false);
            ok = 1;
        }
    }

    uci_free_context(ctx);
    return ok;
}

const char *NylonUci_JsonGetString(cJSON *object, const char *key, const char *fallback) {
    cJSON *item = NULL;

    if (NULL == object || NULL == key) {
        return fallback;
    }

    item = cJSON_GetObjectItemCaseSensitive(object, key);
    if (item && cJSON_IsString(item)) {
        return item->valuestring;
    }

    return fallback;
}
