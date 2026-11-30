/* User settings in ~/.sginet-properties */
#include "../include/cloudAPI.h"
#include "../include/x11-client.h"
#include <errno.h>

#define PROPERTIES_FILE ".sginet-properties"
#define PROP_LINE_MAX 1024

static void properties_path(char *path, size_t size) {
    const char *home = getenv("HOME");
    if (home == NULL || home[0] == '\0') home = "/tmp";
    snprintf(path, size, "%s/%s", home, PROPERTIES_FILE);
}

/* returns a pointer to the value if line is "key=value" (spaces around the key are ignored), else NULL */
static char *match_key(char *line, const char *key) {
    size_t len = strlen(key);
    while (*line == ' ' || *line == '\t') line++;
    if (strncmp(line, key, len) != 0) return NULL;
    line += len;
    while (*line == ' ' || *line == '\t') line++;
    if (*line != '=') return NULL;
    return line + 1;
}

int property_get_int(const char *key, int default_value) {
    char path[1024];
    char line[PROP_LINE_MAX];
    char *value;
    int result = default_value;
    FILE *f;

    properties_path(path, sizeof(path));
    f = fopen(path, "r");
    if (f == NULL) return default_value;
    while (fgets(line, sizeof(line), f) != NULL) {
        value = match_key(line, key);
        if (value != NULL) result = atoi(value); /* last one wins */
    }
    fclose(f);
    return result;
}

/* copies the value of key (trimmed) into buf, default_value if missing or empty. returns 1 if found */
int property_get_string(const char *key, char *buf, size_t size, const char *default_value) {
    char path[1024];
    char line[PROP_LINE_MAX];
    char *value, *end;
    int found = 0;
    FILE *f;

    if (size == 0) return 0;
    snprintf(buf, size, "%s", default_value != NULL ? default_value : "");
    properties_path(path, sizeof(path));
    f = fopen(path, "r");
    if (f == NULL) return 0;
    while (fgets(line, sizeof(line), f) != NULL) {
        value = match_key(line, key);
        if (value == NULL) continue;
        while (*value == ' ' || *value == '\t') value++;
        end = value + strlen(value);
        while (end > value && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' || end[-1] == '\n')) end--;
        *end = '\0';
        if (*value == '\0') continue;
        snprintf(buf, size, "%s", value); /* last one wins */
        found = 1;
    }
    fclose(f);
    return found;
}

/* written to a newly created file, so the user can see and change them */
static const struct {
    const char *key;
    int value;
} property_defaults[] = {
    { PROP_RESTORE_POSITION, 1 },
    { PROP_RESTORE_WIDTH, 1 },
};
#define NUM_PROPERTY_DEFAULTS (sizeof(property_defaults) / sizeof(property_defaults[0]))

/* rewrite the file with key=value replaced (or appended), via a temp file and rename() */
static int property_set_raw(const char *key, const char *value) {
    char path[1024];
    char tmp_path[1100];
    char line[PROP_LINE_MAX];
    FILE *in, *out;
    int written = 0;
    size_t len, i;

    properties_path(path, sizeof(path));
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

    out = fopen(tmp_path, "w");
    if (out == NULL) {
        if (debug) printf("[properties] cannot write %s: %s\n", tmp_path, strerror(errno));
        return -1;
    }
    in = fopen(path, "r");
    if (in != NULL) {
        while (fgets(line, sizeof(line), in) != NULL) {
            if (match_key(line, key) != NULL) {
                if (!written) fprintf(out, "%s=%s\n", key, value);
                written = 1; /* drop duplicates */
                continue;
            }
            fputs(line, out);
            len = strlen(line);
            if (len > 0 && line[len - 1] != '\n') fputc('\n', out);
        }
        fclose(in);
    } else {
        /* new file: start with the defaults */
        for (i = 0; i < NUM_PROPERTY_DEFAULTS; i++) {
            if (strcmp(property_defaults[i].key, key) == 0) continue;
            fprintf(out, "%s=%d\n", property_defaults[i].key, property_defaults[i].value);
        }
    }
    if (!written) fprintf(out, "%s=%s\n", key, value);
    if (fclose(out) != 0 || rename(tmp_path, path) != 0) {
        if (debug) printf("[properties] cannot save %s: %s\n", path, strerror(errno));
        unlink(tmp_path);
        return -1;
    }
    if (debug) printf("[properties] %s=%s\n", key, value);
    return 0;
}

int property_set_int(const char *key, int value) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", value);
    return property_set_raw(key, buf);
}

/* value is trimmed and cut at the first line break, so it stays on one line */
int property_set_string(const char *key, const char *value) {
    char buf[PROP_LINE_MAX];
    char *start, *end;

    snprintf(buf, sizeof(buf), "%s", value != NULL ? value : "");
    buf[strcspn(buf, "\r\n")] = '\0';
    start = buf;
    while (*start == ' ' || *start == '\t') start++;
    end = start + strlen(start);
    while (end > start && (end[-1] == ' ' || end[-1] == '\t')) end--;
    *end = '\0';
    return property_set_raw(key, start);
}
