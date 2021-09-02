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
#ifndef __RCU_GENI_FW_LOADER_H
#define __RCU_GENI_FW_LOADER_H

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/errno.h>
#include <stdio.h>
#include <string.h>
#include <iostream>
#include "rcuhub_geni_fw_skeleton.h"

#define SYSFS_RAM_SET_PATH          "/sys/devices/platform/soc/740000.qcom,msm-geni-ir/ram_image"
#define SYSFS_REG_SET_PATH          "/sys/devices/platform/soc/740000.qcom,msm-geni-ir/reg_image"
#define SYSFS_FW_CONFIG_SET_PATH    "/sys/devices/platform/soc/740000.qcom,msm-geni-ir/firmware_config"
#define SYSFS_PROTO_CONFIG_PATH     "/sys/class/rc/rc0/protocols"

using namespace std;


namespace rcuhub {

    struct GeniFWFactory {
    public:
        /* add new enumeration for custom firmware */
        enum firmware_type { NEC, RC5, DUMMY, /* add here */ };

        static struct GeniFirmware *get_firmware(firmware_type type) {
            switch (type) {
            case DUMMY:
                static GeniFirmwareSkeleton skfw;
                return &skfw;
            /* add cases for custom enum and return curstom firmware instance */
            default:
                return nullptr;
            }
        }
    };

    class GeniFwLoader {
    private:
        bool set_config(int reg_len, int ram_len) {
            char buf[128];
            int len, fd = open(SYSFS_FW_CONFIG_SET_PATH, O_WRONLY);
            if (fd < 0) {
                cout << "file open error : " << SYSFS_FW_CONFIG_SET_PATH << endl;
                return false;
            }
            len = snprintf(buf, 128, "reg_image_len=%d,ram_image_len=%d,low_active=1", reg_len, ram_len);
            write(fd, buf, len);
            close(fd);
            return true;
        }

        bool set_protocol(struct GeniFirmware *fw) {
            int fd = open(SYSFS_PROTO_CONFIG_PATH, O_WRONLY);
            if (fd < 0) {
                cout << "fail open error : " << SYSFS_PROTO_CONFIG_PATH << endl;
                return false;
            }
            write(fd, fw->get_protocol_name(), strlen(fw->get_protocol_name()));
            close(fd);
            return true;
        }

        bool load_one_data(const char *dest_file, unsigned int index, unsigned int reg, unsigned int data) {
            char buf[128];
            int len, fd;
            if ((fd = open(dest_file, O_WRONLY)) < 0) {
                cout << "file open error : " << dest_file << endl;
                return false;
            }
            len = snprintf(buf, 128, "index=%d,reg=0x%x,val=0x%x", index, reg, data);
            write(fd, buf, len);
            close(fd);
            return true;
        }

    public:
        void load(GeniFWFactory::firmware_type type) {
            int reg_len, ram_len;
            struct geni_fw_data *reg_image, *ram_image;

            GeniFirmware *fw = GeniFWFactory::get_firmware(type);
            reg_len = fw->get_reg_image(&reg_image);
            ram_len = fw->get_ram_image(&ram_image);

            set_config(reg_len, ram_len);

            for (int i = 0; i < reg_len; ++i) {
                load_one_data(SYSFS_REG_SET_PATH, i, reg_image[i].reg, reg_image[i].val);
            }

            for (int i = 0; i < ram_len; ++i) {
                load_one_data(SYSFS_RAM_SET_PATH, i, ram_image[i].reg, ram_image[i].val);
            }

            set_protocol(fw);
        }
    };
};

#endif  // __RCU_GENI_FW_LOADER_H
