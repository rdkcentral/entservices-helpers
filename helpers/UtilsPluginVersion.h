/**
* If not stated otherwise in this file or this component's LICENSE
* file the following copyright and licenses apply:
*
* Copyright 2026 RDK Management
*
* Licensed under the Apache License, Version 2.0 (the "License");
* you may not use this file except in compliance with the License.
* You may obtain a copy of the License at
*
* http://www.apache.org/licenses/LICENSE-2.0
*
* Unless required by applicable law or agreed to in writing, software
* distributed under the License is distributed on an "AS IS" BASIS,
* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
* See the License for the specific language governing permissions and
* limitations under the License.
**/

/*
 * Plugin version lookup by callsign.
 *
 * Producer side (each plugin repo, in Module.cpp, next to MODULE_NAME_DECLARATION):
 *
 *     MODULE_NAME_DECLARATION(BUILD_REFERENCE)
 *     HELPERS_PLUGIN_VERSION_DECLARATION(PLUGIN_VERSION)
 *
 * with -DPLUGIN_VERSION=<major.minor.patch> and -DBUILD_REFERENCE=<commit sha> passed by CMake.
 *
 * Consumer side (any process, no Thunder dependency, link with -ldl):
 *
 *     Utils::PluginVersion::Info info;
 *     std::string error;
 *     if (Utils::PluginVersion::GetInfo("DeviceInfo", info, error)) {
 *         printf("%s\n", info.Version().c_str());   // e.g. 1.0.3-63fa97fe6327002d4abbc51f2951fccc2503190e
 *     }
 *
 * The callsign is resolved to its plugin library through the Thunder plugin config files,
 * the library is loaded and the exported ModuleBuildRef() / HelpersModuleVersion() symbols are read.
 */

#pragma once

#include <dirent.h>
#include <dlfcn.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#define HELPERS_PLUGIN_VERSION_STRINGIFY_(x) #x
#define HELPERS_PLUGIN_VERSION_STRINGIFY(x) HELPERS_PLUGIN_VERSION_STRINGIFY_(x)

#define HELPERS_PLUGIN_VERSION_DECLARATION(version)                                            \
    extern "C" __attribute__((visibility("default"))) const char* HelpersModuleVersion()       \
    {                                                                                          \
        return HELPERS_PLUGIN_VERSION_STRINGIFY(version);                                      \
    }

namespace Utils {
namespace PluginVersion {

    struct Config {
        std::vector<std::string> confDirs { "/etc/WPEFramework/plugins" };
        std::vector<std::string> libDirs { "/usr/lib/wpeframework/plugins", "/usr/lib" };
        std::string libPrefix { "libWPEFramework" };
    };

    struct Info {
        std::string callsign;
        std::string library;
        std::string module;
        std::string buildRef;
        std::string version; // empty when the plugin does not export HelpersModuleVersion()

        // "<version>-<buildRef>", or just "<buildRef>" when no explicit version is exported
        std::string Version() const
        {
            return version.empty() ? buildRef : (buildRef.empty() ? version : version + "-" + buildRef);
        }
    };

    namespace Detail {

        inline std::string Lower(std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return s;
        }

        inline bool FileExists(const std::string& path)
        {
            std::ifstream f(path.c_str());
            return f.good();
        }

        inline bool ReadFile(const std::string& path, std::string& out)
        {
            std::ifstream f(path.c_str());
            if (!f.good()) {
                return false;
            }
            std::stringstream ss;
            ss << f.rdbuf();
            out = ss.str();
            return true;
        }

        // Returns the string value of a key found at the top level (depth 1) of a JSON object.
        // Nested objects such as configuration.root.locator are skipped on purpose.
        inline bool TopLevelString(const std::string& json, const std::string& key, std::string& value)
        {
            int depth = 0;
            const size_t n = json.size();
            for (size_t i = 0; i < n; ++i) {
                const char c = json[i];
                if (c == '{' || c == '[') {
                    ++depth;
                } else if (c == '}' || c == ']') {
                    --depth;
                } else if (c == '"') {
                    std::string token;
                    for (++i; i < n && json[i] != '"'; ++i) {
                        if (json[i] == '\\' && i + 1 < n) {
                            ++i;
                        }
                        token += json[i];
                    }
                    if (depth == 1 && token == key) {
                        size_t j = i + 1;
                        while (j < n && std::isspace(static_cast<unsigned char>(json[j]))) {
                            ++j;
                        }
                        if (j >= n || json[j] != ':') {
                            continue;
                        }
                        ++j;
                        while (j < n && std::isspace(static_cast<unsigned char>(json[j]))) {
                            ++j;
                        }
                        if (j >= n || json[j] != '"') {
                            return false;
                        }
                        value.clear();
                        for (++j; j < n && json[j] != '"'; ++j) {
                            if (json[j] == '\\' && j + 1 < n) {
                                ++j;
                            }
                            value += json[j];
                        }
                        return true;
                    }
                }
            }
            return false;
        }

        inline bool EndsWith(const std::string& s, const std::string& suffix)
        {
            return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
        }

        // Finds the plugin config whose callsign (or file name) matches and returns its top level locator.
        inline bool FindLocator(const Config& cfg, const std::string& callsign, std::string& locator)
        {
            const std::string wanted = Lower(callsign);
            for (const std::string& dir : cfg.confDirs) {
                DIR* d = opendir(dir.c_str());
                if (nullptr == d) {
                    continue;
                }
                std::vector<std::string> files;
                for (struct dirent* e = readdir(d); nullptr != e; e = readdir(d)) {
                    const std::string name = e->d_name;
                    if (EndsWith(name, ".json")) {
                        files.push_back(name);
                    }
                }
                closedir(d);

                for (const std::string& name : files) {
                    std::string content;
                    if (!ReadFile(dir + "/" + name, content)) {
                        continue;
                    }
                    std::string fileCallsign;
                    const bool hasCallsign = TopLevelString(content, "callsign", fileCallsign);
                    const std::string stem = name.substr(0, name.size() - 5);
                    if ((hasCallsign && Lower(fileCallsign) == wanted) || (!hasCallsign && Lower(stem) == wanted)) {
                        return TopLevelString(content, "locator", locator);
                    }
                }
            }
            return false;
        }

        inline std::string ResolveLibrary(const Config& cfg, const std::string& callsign, std::string& error)
        {
            std::vector<std::string> candidates;
            std::string locator;
            if (FindLocator(cfg, callsign, locator) && !locator.empty()) {
                candidates.push_back(locator);
            }
            // Thunder's default naming when the config carries no locator
            candidates.push_back(cfg.libPrefix + callsign + ".so");

            for (const std::string& candidate : candidates) {
                if (!candidate.empty() && candidate[0] == '/') {
                    if (FileExists(candidate)) {
                        return candidate;
                    }
                    continue;
                }
                for (const std::string& dir : cfg.libDirs) {
                    const std::string path = dir + "/" + candidate;
                    if (FileExists(path)) {
                        return path;
                    }
                }
            }
            error = "no plugin library found for callsign '" + callsign + "'";
            return std::string();
        }

    } // namespace Detail

    // Loads the plugin library behind 'callsign' and fills 'info'. On failure returns false and sets 'error'.
    inline bool GetInfo(const std::string& callsign, Info& info, std::string& error, const Config& cfg = Config())
    {
        if (callsign.empty()) {
            error = "empty callsign";
            return false;
        }

        const std::string path = Detail::ResolveLibrary(cfg, callsign, error);
        if (path.empty()) {
            return false;
        }

        void* handle = dlopen(path.c_str(), RTLD_LAZY | RTLD_LOCAL);
        if (nullptr == handle) {
            const char* dlErr = dlerror();
            error = "failed to load '" + path + "': " + (nullptr != dlErr ? dlErr : "unknown error");
            return false;
        }

        typedef const char* (*StringFn)();
        StringFn buildRef = reinterpret_cast<StringFn>(dlsym(handle, "ModuleBuildRef"));
        StringFn module = reinterpret_cast<StringFn>(dlsym(handle, "ModuleName"));
        StringFn version = reinterpret_cast<StringFn>(dlsym(handle, "HelpersModuleVersion"));

        bool ok = false;
        if (nullptr == buildRef) {
            error = "'" + path + "' does not export ModuleBuildRef(), not a Thunder plugin library";
        } else {
            // copy everything before the library is unloaded
            const char* ref = buildRef();
            const char* name = (nullptr != module) ? module() : nullptr;
            const char* ver = (nullptr != version) ? version() : nullptr;

            info.callsign = callsign;
            info.library = path;
            info.buildRef = (nullptr != ref) ? ref : "";
            info.module = (nullptr != name) ? name : "";
            info.version = (nullptr != ver) ? ver : "";
            ok = true;
        }

        dlclose(handle);
        return ok;
    }

    // Convenience wrapper returning "<version>-<buildRef>".
    inline bool GetVersion(const std::string& callsign, std::string& version, std::string& error, const Config& cfg = Config())
    {
        Info info;
        if (!GetInfo(callsign, info, error, cfg)) {
            return false;
        }
        version = info.Version();
        return true;
    }

} // namespace PluginVersion
} // namespace Utils
