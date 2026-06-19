#ifndef PLUGIN_LOADER_H
#define PLUGIN_LOADER_H

#include "plugin.h"

ISAPlugin *load_plugin(const char *path);
void unload_plugin(void);

#endif