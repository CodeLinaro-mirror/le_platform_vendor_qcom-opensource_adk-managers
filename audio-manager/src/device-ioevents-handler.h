/*
 * Copyright (c) 2018, The Linux Foundation. All rights reserved.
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
 *  @file    device-ioevents-handler.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef AUDIOMANAGER_SRC_DEVICE_IOEVENTS_HANDLER_H_
#define AUDIOMANAGER_SRC_DEVICE_IOEVENTS_HANDLER_H_

#include <list>
#ifdef HAVE_SYSTEMD
#    include <systemd/sd-bus.h>
#endif
#include "audio-manager.h"

using adk::msg::AdkMessage;

class DeviceController;

class IOEventsHandler {
 public:
    IOEventsHandler(adk::audiomanager::IAudioManager &, DeviceController &device_controller);
    ~IOEventsHandler();
    void Init();
    void AddIPCListeners();

    void SourceUpdated();
    void SinksUpdated();

 private:
    adk::audiomanager::IAudioManager &audio_manager_;
    DeviceController &device_controller_;

#ifdef HAVE_SYSTEMD
    sd_bus *dbus_conn_;
    static int property_get_available_sources(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_get_available_sinks(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_get_selected_source(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_set_source(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_get_selected_sinks(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
    static int property_set_sinks(sd_bus *bus, const char *path, const char *interface,
        const char *property, sd_bus_message *reply, void *userdata, sd_bus_error *error);
#endif
    void HandleSourceSet(const AdkMessage &command);
    void HandleSourceNext(const AdkMessage &command);
    void HandleSourcePrev(const AdkMessage &command);
};
#endif  //AUDIOMANAGER_SRC_DEVICE_IOEVENTS_HANDLER_H_
