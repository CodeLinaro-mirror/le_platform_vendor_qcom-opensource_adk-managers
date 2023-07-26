/*
 * Copyright (c) 2021, The Linux Foundation. All rights reserved.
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
/*
 * Changes from Qualcomm Innovation Center are provided under the following license:
 *
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

/*************************************************************
 *  @file    sd-bus-utility.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#ifndef BT_MANAGER_SRC_SD_BUS_UTILITY_H_
#define BT_MANAGER_SRC_SD_BUS_UTILITY_H_

#include <systemd/sd-bus.h>

#include <iostream>
#include <vector>

#include "adk/log.h"
#include "device-bluetooth-handler.h"

#define LOGTAG "SD_BUS_UTILITY "

std::string sdbusGetObjPath(sd_bus_message *msg) {
  const char *s;
  int r = sd_bus_message_read(msg, adk::btmanager::dbus_type_to_str<SD_BUS_TYPE_OBJECT_PATH>::value, &s);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s\n", strerror(-r));
    return {};
  }
  return std::string{s};
}

std::string sdbusGetString(sd_bus_message *msg) {
  char *s;
  int r = sd_bus_message_read_basic(msg, SD_BUS_TYPE_STRING, &s);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s\n", strerror(-r));
    return {};
  }
  return std::string{s};
}

uint8_t sdbusGetUint8(sd_bus_message *msg) {
  uint8_t i = 0;
  int r = sd_bus_message_read_basic(msg, SD_BUS_TYPE_BYTE, &i);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s\n", strerror(-r));
  }
  return i;
}

uint32_t sdbusGetUint32(sd_bus_message *msg) {
  uint32_t i = 0;
  int r = sd_bus_message_read_basic(msg, SD_BUS_TYPE_UINT32, &i);
  if (r < 0) {
   ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s\n", strerror(-r));
  }
  return i;
}

uint64_t sdbusGetUint64(sd_bus_message *msg) {
  uint64_t i = 0;
  int r = sd_bus_message_read_basic(msg, SD_BUS_TYPE_UINT64, &i);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s\n", strerror(-r));
  }
  return i;
}

int16_t sdbusGetInt16(sd_bus_message *msg) {
  int16_t i = 0;
  int r = sd_bus_message_read_basic(msg, SD_BUS_TYPE_INT16, &i);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "Failed to parse response message:%s\n", strerror(-r));
  }
  return i;
}

std::string sdbusGetStringFromVariant(sd_bus_message *msg) {
  int r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_VARIANT, adk::btmanager::dbus_type_to_str<SD_BUS_TYPE_STRING>::value);

  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "read failed  %d and %s\n", r, strerror(-r));
    return {};
  }
  std::string s = sdbusGetString(msg);
  sd_bus_message_exit_container(msg);
  return s;
}

uint32_t sdbusGetUint32FromVariant(sd_bus_message *msg) {
  int r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_VARIANT, adk::btmanager::dbus_type_to_str<SD_BUS_TYPE_UINT32>::value);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "read failed  %d and %s\n", r, strerror(-r));
    return 0;
  }
  uint32_t i = sdbusGetUint32(msg);
  sd_bus_message_exit_container(msg);
  return i;
}

uint64_t sdbusGetUint64FromVariant(sd_bus_message *msg) {
  int r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_VARIANT, adk::btmanager::dbus_type_to_str<SD_BUS_TYPE_UINT64>::value);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "read failed  %d and %s\n", r, strerror(-r));
    return 0;
  }
  uint64_t i = sdbusGetUint64(msg);
  sd_bus_message_exit_container(msg);
  return i;
}

uint8_t sdbusGetByteFromVariant(sd_bus_message *msg) {
  int r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_VARIANT, adk::btmanager::dbus_type_to_str<SD_BUS_TYPE_BYTE>::value);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "read failed  %d and %s\n", r, strerror(-r));
    return 0;
  }
  uint8_t i = sdbusGetUint8(msg);
  sd_bus_message_exit_container(msg);
  return i;
}

int16_t sdbusGetInt16FromVariant(sd_bus_message *msg) {
  int r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_VARIANT, adk::btmanager::dbus_type_to_str<SD_BUS_TYPE_INT16>::value);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "read failed  %d and %s\n", r, strerror(-r));
    return 0;
  }
  int16_t i = sdbusGetInt16(msg);
  sd_bus_message_exit_container(msg);
  return i;
}

std::vector<std::string> sdbusGetVectorOfStringsFromVariant(
    sd_bus_message *msg) {
  int r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_VARIANT,
      adk::btmanager::dbus_type_to_str<SD_BUS_TYPE_ARRAY, SD_BUS_TYPE_STRING>::value);
  if (r < 0) {
    ADK_LOG_ERROR(LOGTAG "read failed  %d and %s\n", r, strerror(-r));
    return {};
  }

  r = sd_bus_message_enter_container(
      msg, SD_BUS_TYPE_ARRAY, adk::btmanager::dbus_type_to_str<SD_BUS_TYPE_STRING>::value);
  if (r < 0) {
    sd_bus_message_exit_container(msg);  // Variant
    return {};
  }

  std::vector<std::string> list;
  for (;;) {
    const char *s;
    r = sd_bus_message_read(msg, adk::btmanager::dbus_type_to_str<SD_BUS_TYPE_STRING>::value,
                            &s);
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

template <typename T>
int append_range_property(sd_bus_message *msg,
    const char *name, const char *type, T min, T max) {
    int r = sd_bus_message_open_container(msg, SD_BUS_TYPE_DICT_ENTRY, "sv");
    if (r < 0)
        return r;

    r = sd_bus_message_append(msg, "s", name);
    if (r < 0)
        return r;

    r = sd_bus_message_open_container(msg, SD_BUS_TYPE_VARIANT, "a{sv}");
    if (r < 0)
        return r;

    r = sd_bus_message_append(msg, "a{sv}", 2,
        "Min", type, min,
        "Min", type, max);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    if (r < 0)
        return r;

    r = sd_bus_message_close_container(msg);
    return r;
}
#endif /* BT_MANAGER_SRC_SD_BUS_UTILITY_H_ */
