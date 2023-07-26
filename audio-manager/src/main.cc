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
/*
 * Changes from Qualcomm Innovation Center are provided under the following license:
 *
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include <unistd.h>
#include <csignal>
#include <iostream>
#include "adk/log.h"
#include "audio-manager.h"
#ifdef HAVE_SYSTEMD
#    include <systemd/sd-daemon.h>
#endif

using adk::audiomanager::AudioManager;
int main(int argc, char* argv[]) {
    // Instantiate a AudioManagerService
    sigset_t signal_set;
    if (sigemptyset(&signal_set) < 0) {
        ADK_LOG_ERROR("ERROR: Unable to create process signal mask\n");
        std::exit(EXIT_FAILURE);
    }
    if (sigaddset(&signal_set, SIGINT) < 0) {
        ADK_LOG_ERROR("ERROR: Unable to add to process signal mask\n");
        std::exit(EXIT_FAILURE);
    }
    if (sigprocmask(SIG_BLOCK, &signal_set, nullptr) < 0) {
        ADK_LOG_ERROR("ERROR: Unable to set process signal mask\n");
        std::exit(EXIT_FAILURE);
    }

    // Create the Audio manager object and start the service
    AudioManager audio_manager;
    audio_manager.Start();
#ifdef HAVE_SYSTEMD
    sd_notify(0, "READY=1");
#endif

    bool success;
    // Main loop waiting for signals
    bool waiting_for_signals = true;
    while (waiting_for_signals) {
        // Block until a signal arrives
        int signal_number;
        int error = sigwait(&signal_set, &signal_number);

        // Check there was no error
        if (error) {
            ADK_LOG_WARNING("WARN: Error %d while waiting for process signals\n", error);
            success = false;
            break;
        }

        // Check which signal it was
        switch (signal_number) {
            case SIGINT:
                // Exit loop, terminate gracefully
                waiting_for_signals = false;
                break;

            default:
                ADK_LOG_ERROR("ERROR: Received unexpected process signal\n");
                waiting_for_signals = false;
                success = false;
                break;
        }
    }

    // Stop the service and cleanup
    audio_manager.Stop();
    return 0;
}
