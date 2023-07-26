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

#include <unistd.h>
#include <csignal>
#include <iostream>
#include <pthread.h>
#include <systemd/sd-daemon.h>
#include "device-bluetooth-handler.h"

#define LOGTAG "BTMAIN"

using adk::btmanager::BluetoothHandler;

int main(int argc, char* argv[]) {
    //Set thread priorities
    struct sched_param sp = {0};
    sp.sched_priority = 5;
    cpu_set_t cpuset;
    pthread_t thread = pthread_self();
    int ret = pthread_setschedparam(thread, SCHED_RR, &sp);
    if (ret != 0) {
        ADK_LOG_ERROR(LOGTAG "ERROR: cannot set sched params %d\n", ret);
    }
    CPU_ZERO(&cpuset);
    CPU_SET(1, &cpuset);
    CPU_SET(2, &cpuset);
    CPU_SET(3, &cpuset);
    ret = pthread_setaffinity_np(thread, sizeof(cpu_set_t), &cpuset);
    if (ret != 0) {
        ADK_LOG_ERROR(LOGTAG "ERROR: cannot set sched affinitiy %d\n", ret);
    }

    sigset_t signal_set;
    if (sigemptyset(&signal_set) < 0) {
        ADK_LOG_ERROR(LOGTAG "ERROR: Unable to create process signal mask\n");
        std::exit(EXIT_FAILURE);
    }
    if (sigaddset(&signal_set, SIGINT) < 0) {
        ADK_LOG_ERROR(LOGTAG "ERROR: Unable to add to process signal mask\n");
        std::exit(EXIT_FAILURE);
    }
    if (sigprocmask(SIG_BLOCK, &signal_set, nullptr) < 0) {
        ADK_LOG_ERROR(LOGTAG "ERROR: Unable to set process signal mask\n");
        std::exit(EXIT_FAILURE);
    }

    // Start Bt Handler service
    BluetoothHandler bluetooth_handler;
    int r = bluetooth_handler.Start();
    if (r == 1) {
        ADK_LOG_WARNING(LOGTAG "WARN: Bt handler disabled or no sources configured\n");
        std::exit(EXIT_SUCCESS);
    }

    sd_notify(0, "READY=1");

    // Main loop waiting for signals
    bool waiting_for_signals = true;
    while (waiting_for_signals) {
        // Block until a signal arrives
        int signal_number;
        int error = sigwait(&signal_set, &signal_number);

        // Check there was no error
        if (error) {
            ADK_LOG_WARNING(LOGTAG "WARN: Error %d while waiting for process signals\n", error);
            break;
        }

        // Check which signal it was
        switch (signal_number) {
            case SIGINT:
                // Exit loop, terminate gracefully
                waiting_for_signals = false;
                break;

            default:
                ADK_LOG_ERROR(LOGTAG "ERROR: Received unexpected process signal\n");
                waiting_for_signals = false;
                break;
        }
    }

    // Stop the service and cleanup
    bluetooth_handler.Stop();
    return 0;
}
