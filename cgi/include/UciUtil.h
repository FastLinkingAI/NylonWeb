#ifndef UciUtil_h__
#define UciUtil_h__

#include <uci.h>
#include <cjson/cJSON.h>
#include <stddef.h>

/* Reads a whole UCI package (e.g. "system", "network", "wireless") from
 * /etc/config and returns it as a cJSON array of section objects. Every
 * section carries "name" (internal uci name), "ref" (the string you can
 * feed back into NylonUci_SetField()/NylonUci_DeleteEntry() - either the
 * real section name, or "@type[index]" for anonymous sections), "type",
 * "anonymous" and "index", plus one JSON member per uci option. Never
 * returns NULL - an unknown/empty package yields an empty JSON array.
 * Caller owns the returned cJSON and must cJSON_Delete() it. */
extern cJSON *NylonUci_PackageToJson(const char *package);

/* Sets a single option on an existing section and commits it to disk.
 * "section" may be a real section name or a "@type[index]" reference as
 * returned by NylonUci_PackageToJson(). Returns 1 on success, 0 otherwise. */
extern int NylonUci_SetField(const char *package, const char *section, const char *option, const char *value);

/* Creates a new anonymous section of the given type, sets every string,
 * number or boolean member of "fields" as an option (the "section" and
 * "type" keys, if present, are ignored) and commits it to disk. On
 * success, the generated section name is copied into out_name and 1 is
 * returned; otherwise returns 0. */
extern int NylonUci_AddEntry(const char *package, const char *type, cJSON *fields, char *out_name, size_t out_name_size);

/* Deletes a section (by real name or "@type[index]" reference) and
 * commits the change to disk. Returns 1 on success, 0 otherwise. */
extern int NylonUci_DeleteEntry(const char *package, const char *section);

/* Convenience helper: returns the string value of "key" in the given
 * JSON object, or "fallback" if it is missing / not a string. */
extern const char *NylonUci_JsonGetString(cJSON *object, const char *key, const char *fallback);

#endif
