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

#include <getopt.h>

#include <cstdio>
#include <cstdlib>
#include <string>

#include "UtilsPluginVersion.h"

#ifndef HELPERS_VERSION
#define HELPERS_VERSION "unknown"
#endif

static void displayUsage()
{
    printf("Usage: HelperTool [OPTIONS] <callsign> version\n");
    printf("       HelperTool --version\n");
    printf("\n");
    printf("Print the version (<version>-<commit sha>) of the plugin registered under <callsign>.\n");
    printf("\n");
    printf("  -h, --help             Print this help and exit\n");
    printf("  -V, --version          Print the version of HelperTool itself and exit\n");
    printf("  -c, --conf-dir=DIR     Plugin config directory (default: /etc/WPEFramework/plugins)\n");
    printf("  -l, --lib-dir=DIR      Plugin library directory (default: /usr/lib/wpeframework/plugins)\n");
    printf("\n");
    printf("Example: HelperTool DeviceInfo version\n");
}

static void displayVersion()
{
    printf("Version: " HELPERS_VERSION "\n");
}

int main(int argc, char* argv[])
{
    Utils::PluginVersion::Config cfg;
    bool confOverridden = false;
    bool libOverridden = false;

    static const struct option longopts[] = {
        { "help", no_argument, nullptr, 'h' },
        { "version", no_argument, nullptr, 'V' },
        { "conf-dir", required_argument, nullptr, 'c' },
        { "lib-dir", required_argument, nullptr, 'l' },
        { nullptr, 0, nullptr, 0 }
    };

    int c;
    while ((c = getopt_long(argc, argv, "hVc:l:", longopts, nullptr)) != -1) {
        switch (c) {
        case 'h':
            displayUsage();
            return EXIT_SUCCESS;
        case 'V':
            displayVersion();
            return EXIT_SUCCESS;
        case 'c':
            if (!confOverridden) {
                cfg.confDirs.clear();
                confOverridden = true;
            }
            cfg.confDirs.push_back(optarg);
            break;
        case 'l':
            if (!libOverridden) {
                cfg.libDirs.clear();
                libOverridden = true;
            }
            cfg.libDirs.push_back(optarg);
            break;
        default:
            displayUsage();
            return EXIT_FAILURE;
        }
    }

    if (argc - optind != 2 || std::string(argv[optind + 1]) != "version") {
        displayUsage();
        return EXIT_FAILURE;
    }

    const std::string callsign = argv[optind];
    std::string version;
    std::string error;
    if (!Utils::PluginVersion::GetVersion(callsign, version, error, cfg)) {
        fprintf(stderr, "Error: %s\n", error.c_str());
        return EXIT_FAILURE;
    }

    printf("Version: %s\n", version.c_str());
    return EXIT_SUCCESS;
}
