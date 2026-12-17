#ifndef PLUGIN_LOADER_H
#define PLUGIN_LOADER_H

#include "plugin.h"

ISAPlugin *load_plugin(const char *path);
void unload_plugin(void);
ISAPlugin *resolve_plugin(const char *name_or_path, const char *directory);
int list_plugins(const char *directory);

#endif
