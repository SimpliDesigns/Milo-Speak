// Add only absent top-level settings. Link with ESP-IDF json/cJSON.
#include "cJSON.h"
#include <stddef.h>
#include <string.h>

typedef enum { MILO_CONFIG_INVALID=-1, MILO_CONFIG_UNCHANGED=0, MILO_CONFIG_ADDED=1 } milo_config_result;
static int unique_keys(const cJSON *obj) {
    if (!cJSON_IsObject(obj)) return 0;
    for (const cJSON *a=obj->child; a; a=a->next) {
        if(!a->string || !a->string[0]) return 0;
        for(const cJSON *b=a->next; b; b=b->next)
            if(!b->string || !strcmp(a->string,b->string)) return 0;
    }
    return 1;
}
milo_config_result milo_config_merge(const char *saved, const char *release_defaults,
                                      size_t max_output_bytes, char **result) {
    if (!result) return MILO_CONFIG_INVALID;
    *result=NULL;
    if (!saved || !release_defaults || !max_output_bytes) return MILO_CONFIG_INVALID;
    cJSON *cfg=cJSON_ParseWithOpts(saved,NULL,1);
    cJSON *defaults=cJSON_ParseWithOpts(release_defaults,NULL,1);
    milo_config_result status=MILO_CONFIG_INVALID;
    if (!unique_keys(cfg) || !unique_keys(defaults)) goto done;
    status=MILO_CONFIG_UNCHANGED;
    for (const cJSON *a=defaults->child; a; a=a->next) {
        if(cJSON_GetObjectItemCaseSensitive(cfg,a->string)) continue;
        cJSON *copy=cJSON_Duplicate(a,1);
        if(!copy || !cJSON_AddItemToObject(cfg,a->string,copy)) {
            cJSON_Delete(copy);
            status=MILO_CONFIG_INVALID;
            goto done;
        }
        status=MILO_CONFIG_ADDED;
    }
    if(status==MILO_CONFIG_ADDED) {
        char *out=cJSON_PrintUnformatted(cfg);
        if(!out || strlen(out)>max_output_bytes) {
            cJSON_free(out);
            status=MILO_CONFIG_INVALID;
        } else *result=out;
    }
done:
    cJSON_Delete(defaults);
    cJSON_Delete(cfg);
    return status;
}

