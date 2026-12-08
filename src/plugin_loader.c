#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include "plugin_loader.h"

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

    return get_plugin();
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

    return get_plugin();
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