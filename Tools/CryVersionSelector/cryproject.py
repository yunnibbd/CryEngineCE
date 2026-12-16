#!/usr/bin/env python3

import cryplugin
import json
import os.path


class CryProject:
    def __init__(self):
        self.data = {}
        self.path = ''

    def load(self, path):
        file = open(path, 'r', encoding="utf-8")
        self.data = json.loads(file.read())
        file.close()

        self.path = path

    def save(self, path):
        file = open(path, 'w', encoding="utf-8")
        file.write(json.dumps(self.data, indent=4, sort_keys=True))
        file.close()

    def asset_dir(self):
        return self.data.get('content', {}).get('assets', [None])[0]

    def cmakelists_dir(self):
        return (self.data.get('content', {}).get('code') or [None])[0]

    def engine_id(self):
        return self.data.get('require', {}).get('engine')

    def validate_native_plugins(self):
        for plugin in self.plugins_list() or ():
            plugin_type = plugin.get("type", "EType::Native")
            if plugin_type not in ("EType::Native", "EPluginType::Native"):
                raise ValueError("Unsupported plug-in type {} in {}".format(plugin_type, self.path))

            if plugin.get("guid"):
                descriptor = cryplugin.CryPlugin()
                descriptor.load(cryplugin.find(self.engine_id(), plugin["guid"]))
                if not descriptor.isNative():
                    raise ValueError("Unsupported plug-in {} in {}".format(plugin["guid"], self.path))

    def name(self):
        return self.data.get('info', {}).get('name')

    def libs_list(self):
        return self.data.get('content', {}).get('libs')

    def plugins_list(self):
        return self.data.get('require', {}).get('plugins')

    def uses_game_sdk(self):
        libraries = (entry.get('shared', {}).get('any', '') for entry in self.libs_list() or ())
        plugins = (entry.get('path', '') for entry in self.plugins_list() or ())
        return any(os.path.splitext(os.path.basename(path.replace('\\', '/')))[0].lower() == 'crygamesdk'
                   for path in (*libraries, *plugins))

    def uses_windows_game_sdk(self):
        def is_sdk(path):
            return bool(path) and os.path.basename(path.replace('\\', '/')).lower() in ('crygamesdk', 'crygamesdk.dll')

        for entry in self.libs_list() or ():
            shared = (entry or {}).get('shared') or {}
            if is_sdk(shared.get('win_x64') or shared.get('any')):
                return True
        return any(plugin and ('Windows' in (plugin.get('platforms') or ['Windows'])) and is_sdk(plugin.get('path'))
                   for plugin in self.plugins_list() or ())

    def require_list(self):
        return self.data.get('require', [])

    def set_engine_id(self, engine_id):
        self.data['require']['engine'] = engine_id

    def set_plugin_list(self, plugins):
        self.data['require']['plugins'] = plugins
