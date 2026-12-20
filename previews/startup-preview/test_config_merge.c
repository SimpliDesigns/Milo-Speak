#include "cJSON.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
int milo_config_merge(const char *, const char *, size_t, char **);
int main(void) {
  char *p = NULL;
  const char *saved = "{\"mode\":false,\"volume\":0,\"name\":\"\",\"note\":null,\"nested\":{\"custom\":7},\"custom\":123}";
  const char *defaults = "{\"mode\":true,\"volume\":25,\"name\":\"Milo\",\"note\":9,\"nested\":{\"new\":8},\"oldReleaseFeature\":true,\"newReleaseFeature\":true}";
  assert(milo_config_merge(saved,defaults,4096,&p)==1 && p);
  cJSON *j=cJSON_Parse(p);
  assert(cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(j,"mode")));
  assert(cJSON_GetObjectItemCaseSensitive(j,"volume")->valueint==0);
  assert(!*cJSON_GetObjectItemCaseSensitive(j,"name")->valuestring);
  assert(cJSON_IsNull(cJSON_GetObjectItemCaseSensitive(j,"note")));
  assert(!cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(j,"nested"),"new"));
  assert(cJSON_GetObjectItemCaseSensitive(j,"custom")->valueint==123);
  assert(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(j,"oldReleaseFeature")));
  assert(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(j,"newReleaseFeature")));
  char *again=NULL;
  assert(milo_config_merge(p,defaults,4096,&again)==0 && !again);
  cJSON_Delete(j); cJSON_free(p); p=NULL;
  assert(milo_config_merge("{broken",defaults,4096,&p)==-1 && !p);
  assert(milo_config_merge("{\"mode\":true,\"mode\":false}",defaults,4096,&p)==-1 && !p);
  assert(milo_config_merge(saved,defaults,40,&p)==-1 && !p);
  puts("Settings defaults are additive, skip-safe and idempotent.");
  return 0;
}
