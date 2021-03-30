/*
* Copyright (c) 2021 The Linux Foundation. All rights reserved.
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
#ifndef __RCU_SPDIF_IO_H
#define __RCU_SPDIF_IO_H

#include <iostream>
#include <iomanip>
#include <chrono>
#include <ctime>
#include "rcuhub_io_mon.h"

using namespace std;

#define SPDIF_SYSFS_IO_MONITOR_FILE       "/sys/devices/platform/soc/soc:qcom,msm-dai-q6-spdif-pri-tx/chstatus"

namespace rcuhub {
    class SPDIFIo : public IoMon {
    private:
        static SPDIFIo *_instance;

    protected:
        virtual const char *sysfs_name() { return SPDIF_SYSFS_IO_MONITOR_FILE; };
        virtual void handle(void *data, int len) {
            auto now = chrono::system_clock::to_time_t(chrono::system_clock::now());

            cout << "CSI updated : " << ctime(&now);

            for (int i = 0; i < len;) {
                cout << setfill('0') << setw(2) << hex << uppercase << \
                    (int)((unsigned char *)data)[i] << " ";

                if (!(++i % 24))
                    cout << endl;
            }

            cout << dec << endl;
        }

    public:
        SPDIFIo() : IoMon("SPDIF-Io") {}

        static SPDIFIo *instance() {
            if (!SPDIFIo::_instance)
                SPDIFIo::_instance = new SPDIFIo;

            return _instance;
        }
    };
};

#endif  // __RCU_SPDIF_IO_H
