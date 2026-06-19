#include <stdio.h>
#include <dlfcn.h>

#include "plugin_loader.h"

static void *plugin_handle = NULL;

ISAPlugin *load_plugin(const char *path)
{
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
}

void unload_plugin(void)
{
    if (plugin_handle != NULL) {
        dlclose(plugin_handle);
        plugin_handle = NULL;
    }
}