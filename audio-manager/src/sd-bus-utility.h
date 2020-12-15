/*
 * Copyright (c) 2019-2020, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 *       copyright notice, this list of conditions and the following
 *       disclaimer in the documentation and/or other materials provided
 *       with the distribution.
 *     * Neither the name of The Linux Foundation nor the names of its
 *       contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*************************************************************
 *  @file    sd-bus-utility.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#ifndef AUDIO_MANAGER_SRC_SD_BUS_UTILITY_H_
#define AUDIO_MANAGER_SRC_SD_BUS_UTILITY_H_

#include <systemdq/sd-bus.h>
#include <iostream>
#include <vector>
#include "adk/log.h"

template <typename T>
int append_property(sd_bus_message *msg, const char *name,
    const char *type, const T value) {
    int r = sd_bus_message_open_container(msg, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0)
        return r;

    r = sd_bus_message_append(msg, "s", name);
    if (r < 0)
        return r;

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_VARIANT, type);
    if (r < 0)
        return r;

    r = sd_bus_message_append(msg, type, value);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    return r;
}

template <typename T>
int append_array_property(sd_bus_message *msg,
    const char *name, const char *type, const std::vector<T> &list) {
    int r = sd_bus_message_open_container(msg, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0)
        return r;

    r = sd_bus_message_append(msg, "s", name);
    if (r < 0)
        return r;

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_VARIANT, type);
    if (r < 0)
        return r;

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_ARRAY, "s");
    if (r < 0)
        return r;

    for (auto it = list.begin(); it != list.end(); it++) {
        r = sd_bus_message_append(msg, "s", ((*it).c_str()));
        if (r < 0)
            return r;
    }

    r = sd_bus_message_close_container(msg);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    return r;
}

template <char... Args>
struct dbus_type_to_str {
    static constexpr const char value[] = {Args..., '\0'};
};

template <char... Args>
constexpr const char dbus_type_to_str<Args...>::value[];

std::string sdbusGetObjPath(sd_bus_message *msg) {
    const char *s;
    if (sd_bus_message_read(msg, dbus_type_to_str<SD_BUS_TYPE_OBJECT_PATH>::value, &s) < 0) {
        return {};
    }
    return std::string{s};
}

std::string sdbusGetString(sd_bus_message *msg) {
    char *s;
    if (sd_bus_message_read_basic(msg, SD_BUS_TYPE_STRING, &s) < 0) {
        return {};
    }
    return std::string{s};
}

std::vector<std::string> sdbusGetVectorOfStringsFromVariant(sd_bus_message *msg) {
    int r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_VARIANT,
        dbus_type_to_str<SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_STRING>::value);
    if (r < 0) {
        return {};
    }

    r = sd_bus_message_enter_container(msg, SD_BUS_TYPE_ARRAY,
        dbus_type_to_str<SD_BUS_TYPE_STRING>::value);
    if (r < 0) {
        sd_bus_message_exit_container(msg);  // Variant
        return {};
    }

    std::vector<std::string> list;
    for (;;) {
        const char *s;
        r = sd_bus_message_read(msg, dbus_type_to_str<SD_BUS_TYPE_STRING>::value, &s);
        if (r < 0) {
            break;
        }
        if (r == 0) {
            break;
        }
        list.emplace_back(std::move(std::string(s)));
    }
    sd_bus_message_exit_container(msg);  // Array
    sd_bus_message_exit_container(msg);  // Variant
    return list;
}

#endif /* AUDIO_MANAGER_SRC_SD_BUS_UTILITY_H_ */
