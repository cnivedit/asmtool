#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#include <dirent.h>
#endif

#include "plugin_loader.h"

#define MANIFEST_EXTENSION ".plugin"

typedef struct {
    char name[128];
    char description[256];
    char architecture[128];
    char library[512];
    char assembly_syntax[128];
    char binary_format[128];
    char endianness[32];
    uint32_t abi_version;
    uint32_t address_bits;
    uint32_t instruction_alignment;
} PluginManifest;

static void trim(char *text)
{
    char *start = text;
    while (isspace((unsigned char)*start)) {
        start++;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }

    size_t length = strlen(text);
    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        text[--length] = '\0';
    }
}

static int parse_manifest(const char *path, PluginManifest *manifest)
{
    memset(manifest, 0, sizeof(*manifest));
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return -1;
    }

    char line[1024];
    while (fgets(line, sizeof(line), file) != NULL) {
        trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        char *separator = strchr(line, '=');
        if (separator == NULL) {
            continue;
        }
        *separator = '\0';
        char *key = line;
        char *value = separator + 1;
        trim(key);
        trim(value);

        if (strcmp(key, "name") == 0) {
            snprintf(manifest->name, sizeof(manifest->name), "%s", value);
        } else if (strcmp(key, "description") == 0) {
            snprintf(manifest->description, sizeof(manifest->description), "%s", value);
        } else if (strcmp(key, "architecture") == 0) {
            snprintf(manifest->architecture, sizeof(manifest->architecture), "%s", value);
        } else if (strcmp(key, "library") == 0) {
            snprintf(manifest->library, sizeof(manifest->library), "%s", value);
        } else if (strcmp(key, "assembly_syntax") == 0) {
            snprintf(manifest->assembly_syntax, sizeof(manifest->assembly_syntax),
                     "%s", value);
        } else if (strcmp(key, "binary_format") == 0) {
            snprintf(manifest->binary_format, sizeof(manifest->binary_format),
                     "%s", value);
        } else if (strcmp(key, "endianness") == 0) {
            snprintf(manifest->endianness, sizeof(manifest->endianness),
                     "%s", value);
        } else if (strcmp(key, "abi_version") == 0) {
            manifest->abi_version = (uint32_t)strtoul(value, NULL, 10);
        } else if (strcmp(key, "address_bits") == 0) {
            manifest->address_bits = (uint32_t)strtoul(value, NULL, 10);
        } else if (strcmp(key, "instruction_alignment") == 0) {
            manifest->instruction_alignment =
                (uint32_t)strtoul(value, NULL, 10);
        }
    }

    fclose(file);
    return manifest->name[0] != '\0' && manifest->library[0] != '\0'
        ? 0 : -1;
}

static void manifest_library_path(const char *manifest_path,
                                  const char *library,
                                  char *output,
                                  size_t output_size)
{
    const char *slash = strrchr(manifest_path, '/');
#ifdef _WIN32
    const char *backslash = strrchr(manifest_path, '\\');
    if (backslash != NULL && (slash == NULL || backslash > slash)) {
        slash = backslash;
    }
#endif
    if (slash == NULL || strchr(library, '/') != NULL
#ifdef _WIN32
        || strchr(library, '\\') != NULL
#endif
    ) {
        snprintf(output, output_size, "%s", library);
    } else {
        size_t directory_length = (size_t)(slash - manifest_path);
        snprintf(output, output_size, "%.*s/%s",
                 (int)directory_length, manifest_path, library);
    }
}

#ifdef _WIN32
static HMODULE plugin_handle = NULL;
#else
static void *plugin_handle = NULL;
#endif

ISAPlugin *load_plugin(const char *path)
{
#ifdef _WIN32
    plugin_handle = LoadLibraryA(path);

    if (plugin_handle == NULL) {
        fprintf(stderr,
                "LoadLibrary failed: %lu\n",
                GetLastError());
        return NULL;
    }

    ISAPlugin *(*get_plugin)(void);
    get_plugin =
        (ISAPlugin *(*)(void))GetProcAddress(
            plugin_handle,
            "get_plugin");

    if (get_plugin == NULL) {
        fprintf(stderr,
                "GetProcAddress failed: %lu\n",
                GetLastError());
        FreeLibrary(plugin_handle);
        plugin_handle = NULL;
        return NULL;
    }

    ISAPlugin *plugin = get_plugin();
    if (plugin == NULL) {
        fprintf(stderr, "Plugin returned no interface\n");
        FreeLibrary(plugin_handle);
        plugin_handle = NULL;
        return NULL;
    }
    if (plugin->info.abi_version != ASMTOOL_PLUGIN_ABI_VERSION) {
        fprintf(stderr, "Unsupported plugin ABI version: %u\n",
                plugin->info.abi_version);
        FreeLibrary(plugin_handle);
        plugin_handle = NULL;
        return NULL;
    }
    return plugin;
#else
    plugin_handle = dlopen(path, RTLD_NOW);

    if (plugin_handle == NULL) {
        fprintf(stderr,
                "dlopen failed: %s\n",
                dlerror());
        return NULL;
    }

    ISAPlugin *(*get_plugin)(void);

    get_plugin =
        dlsym(plugin_handle,
              "get_plugin");

    if (get_plugin == NULL) {
        fprintf(stderr,
                "dlsym failed: %s\n",
                dlerror());

        dlclose(plugin_handle);
        plugin_handle = NULL;

        return NULL;
    }

    ISAPlugin *plugin = get_plugin();
    if (plugin == NULL) {
        fprintf(stderr, "Plugin returned no interface\n");
        dlclose(plugin_handle);
        plugin_handle = NULL;
        return NULL;
    }
    if (plugin->info.abi_version != ASMTOOL_PLUGIN_ABI_VERSION) {
        fprintf(stderr, "Unsupported plugin ABI version: %u\n",
                plugin->info.abi_version);
        dlclose(plugin_handle);
        plugin_handle = NULL;
        return NULL;
    }
    return plugin;
#endif
}

void unload_plugin(void)
{
    if (plugin_handle != NULL) {
#ifdef _WIN32
        FreeLibrary(plugin_handle);
#else
        dlclose(plugin_handle);
#endif
        plugin_handle = NULL;
    }
}

int list_plugins(const char *directory)
{
#ifndef _WIN32
    DIR *dir = opendir(directory);
    if (dir == NULL) {
        perror("Could not open plugin directory");
        return -1;
    }

    int result = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        size_t length = strlen(entry->d_name);
        if (length < strlen(MANIFEST_EXTENSION) ||
            strcmp(entry->d_name + length - strlen(MANIFEST_EXTENSION),
                   MANIFEST_EXTENSION) != 0) {
            continue;
        }

        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", directory, entry->d_name);
        PluginManifest manifest;
        if (parse_manifest(path, &manifest) != 0) {
            fprintf(stderr, "Invalid plugin manifest: %s\n", path);
            result = -1;
            continue;
        }

        printf("%s", manifest.name);
        if (manifest.architecture[0] != '\0') {
            printf(" - %s", manifest.architecture);
        }
        if (manifest.description[0] != '\0') {
            printf(": %s", manifest.description);
        }
        putchar('\n');
    }
    closedir(dir);
    return result;
#else
    (void)directory;
    fprintf(stderr, "Automatic plugin discovery is not yet implemented on Windows\n");
    return -1;
#endif
}

ISAPlugin *resolve_plugin(const char *name_or_path, const char *directory)
{
#ifndef _WIN32
    DIR *dir = opendir(directory);
    if (dir == NULL) {
        return load_plugin(name_or_path);
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        size_t length = strlen(entry->d_name);
        if (length < strlen(MANIFEST_EXTENSION) ||
            strcmp(entry->d_name + length - strlen(MANIFEST_EXTENSION),
                   MANIFEST_EXTENSION) != 0) {
            continue;
        }

        char manifest_path[1024];
        snprintf(manifest_path, sizeof(manifest_path),
                 "%s/%s", directory, entry->d_name);
        PluginManifest manifest;
        if (parse_manifest(manifest_path, &manifest) == 0 &&
            strcmp(manifest.name, name_or_path) == 0) {
            char library_path[1024];
            manifest_library_path(manifest_path, manifest.library,
                                  library_path, sizeof(library_path));
            closedir(dir);
            ISAPlugin *plugin = load_plugin(library_path);
            if (plugin != NULL &&
                plugin->info.abi_version != ASMTOOL_PLUGIN_ABI_VERSION) {
                fprintf(stderr, "Unsupported plugin ABI version: %u\n",
                        plugin->info.abi_version);
                unload_plugin();
                return NULL;
            }
            return plugin;
        }
    }
    closedir(dir);
#else
    (void)directory;
#endif
    return load_plugin(name_or_path);
}