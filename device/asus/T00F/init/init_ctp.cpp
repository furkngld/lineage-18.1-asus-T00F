/*
** Copyright 2016, The CyanogenMod Project
**
** Licensed under the Apache License, Version 2.0 (the "License");
** you may not use this file except in compliance with the License.
** You may obtain a copy of the License at
**
**     http://www.apache.org/licenses/LICENSE-2.0
**
** Unless required by applicable law or agreed to in writing, software
** distributed under the License is distributed on an "AS IS" BASIS,
** WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
** See the License for the specific language governing permissions and
** limitations under the License.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#define _REALLY_INCLUDE_SYS__SYSTEM_PROPERTIES_H_
#include <sys/_system_properties.h>

#include "property_service.h"
#include "vendor_init.h"

#define PHONE_INFO "/factory/SSN"
#define PROJECT_ID_PATH "/sys/module/intel_mid_sfi/parameters/project_id"

/* Serial number */
#define SERIAL_PROP "ro.serialno"
#define SERIAL_OFFSET 0x00
#define SERIAL_LENGTH 17

static void property_override(const char *prop, const char *value)
{
    prop_info *pi = (prop_info *) __system_property_find(prop);
    if (pi)
        __system_property_update(pi, value, strlen(value));
    else
        __system_property_add(prop, strlen(prop), value, strlen(value));
}

static int read_file2(const char *fname, char *data, int max_size)
{
    int fd, rc;

    if (max_size < 1)
        return 0;

    fd = open(fname, O_RDONLY);
    if (fd < 0) {
        return 0;
    }

    rc = read(fd, data, max_size -1);
    if ((rc > 0) && (rc < max_size ))
        data[rc] = '\0';
    else
        data[0] = '\0';
    data[strcspn(data, "\n")] = 0;
    close(fd);

    return 1;
}

static void get_serial()
{
    char const *path = PHONE_INFO;
    char buf[SERIAL_LENGTH + 1];

    if (read_file2(path, buf, sizeof(buf))) {
        if (strlen(buf) > 0) {
            property_override(SERIAL_PROP, buf);
        }
    }
}

static void set_model_from_project_id()
{
    char buf[16];
    if (!read_file2(PROJECT_ID_PATH, buf, sizeof(buf)) || buf[0] == '\0') {
        return;
    }

    long proj_id = strtol(buf, NULL, 0);
    const char *model = NULL;
    const char *variant = NULL;

    switch (proj_id) {
        case 0: /* PROJ_ID_A500CG */
        case 1: /* PROJ_ID_A500CG_ID */
            model = "ASUS Zenfone 5 (T00F)";
            variant = "T00F";
            break;
        case 2: /* PROJ_ID_A501CG_ID */
        case 3: /* PROJ_ID_A501CG_BZ */
        case 4: /* PROJ_ID_A501CG */
            model = "ASUS Zenfone 5 (T00J)";
            variant = "T00J";
            break;
        case 13: /* PROJ_ID_A502CG */
            model = "ASUS Zenfone 5 (T00K)";
            variant = "T00K";
            break;
        case 5: /* PROJ_ID_A601CG */
        case 7: /* PROJ_ID_A600CG */
            model = "ASUS Zenfone 6 (T00G)";
            variant = "T00G";
            break;
        default:
            return;
    }

    static const char *model_props[] = {
        "ro.product.model",
        "ro.product.system.model",
        "ro.product.vendor.model",
        "ro.product.odm.model",
        "ro.product.product.model",
        "ro.product.system_ext.model",
    };
    for (size_t i = 0; i < sizeof(model_props) / sizeof(model_props[0]); ++i) {
        property_override(model_props[i], model);
    }
    property_override("ro.vendor.asus.variant", variant);
}

void vendor_load_properties()
{
    get_serial();
    set_model_from_project_id();
}
