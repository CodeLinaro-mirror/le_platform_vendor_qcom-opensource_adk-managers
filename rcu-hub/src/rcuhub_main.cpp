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
#include <getopt.h>
#include <sys/stat.h>
#include <thread>
#include <iostream>
#include "rcuhub_io_mon_vlsp.h"
#include "rcuhub_io_mon_ir.h"
#include "rcuhub_io_mon_spdif.h"
#include "rcuhub_geni_fw_loader.h"

rcuhub::VLSPIo *rcuhub::VLSPIo::_instance = nullptr;
rcuhub::IrIo *rcuhub::IrIo::_instance = nullptr;
rcuhub::SPDIFIo *rcuhub::SPDIFIo::_instance = nullptr;


void stress_loop()
{
    while (1)
        ;

}

struct options_s {
    bool debug;
    bool verbose;
    char * outfile;
    int vlsp_cid;
    int poll_timeout;
    int log_level;
} rcuhub_global_option;

/*----------------------------------------------------------------------------*/
/* print out usage help text */
/*----------------------------------------------------------------------------*/
void help(char *argv)
{
    printf ("QCS405 RCU Hub (%s %s)\n\n", __DATE__, __TIME__);
    printf ("Usage: %s [options]\n", argv);
    printf ("\noption flags:\n");
//    printf ("    -v\t--verbose\t\tverbose mode\n");
    printf ("    -h\t--help\t\t\t\tprints out this message\n");
//    printf ("    -d\t--debug\t\t\tUse default arguments for debugging\n");
    printf ("\noptional arguments:\n");
    printf ("   flag\tlong option\t  \t\tdescription\n");
    printf ("   ====\t===========\t  \t\t===========\n");
    printf ("    -o\t--outfile={file path}\t\tA file to output VLSP event v1 log\n");
    printf ("    -c\t--channel={default=0}\t\tVLSP event channel number to log\n");
    printf ("    -t\t--timeout={default=60000000}\tEvent polling timeout period (usec)\n");
    printf ("    -l\t--level={0/1/2/3, default=2}\tLogging level (0=off)\n");
}

bool file_exists(char * outfile)
{
    struct stat sts;
    return ((stat (outfile, &sts) == -1) && (errno == ENOENT)) ? false : true;
}

int parse_options(int argc, char *argv[])
{
    rcuhub_global_option.debug          = false;
    rcuhub_global_option.verbose        = false;
    rcuhub_global_option.outfile       = NULL;
    rcuhub_global_option.vlsp_cid       = 0;
    rcuhub_global_option.poll_timeout   = 60000000;
    rcuhub_global_option.log_level      = RCUHUB_LOG_LEVEL_INF;

    while (1)
    {
        static struct option long_options[] =
        {
            {"outfile",     required_argument,      NULL, 'o'},
            {"channel",     required_argument,      NULL, 'c'},
            {"timeout",     required_argument,      NULL, 't'},
            {"level",       required_argument,      NULL, 'l'},
            {"verbose",     no_argument,            NULL, 'v'},
            {"help",        no_argument,            NULL, 'h'},
            {"debug",       no_argument,            NULL, 'd'},
            {0, 0, 0, 0}
        };
        /* getopt_long stores the option index here. */
        int option_index = 0;
        int c = getopt_long (argc, argv, "o:c:t:l:vhd", long_options, &option_index);
        if (c == -1)
            break;

        switch (c)
        {
            case 'd':
                rcuhub_global_option.debug = true;
                break;

            case 'v':
                rcuhub_global_option.verbose = true;
                break;

            case 'o':
                rcuhub_global_option.outfile = optarg;
                break;

            case 'c':
                rcuhub_global_option.vlsp_cid = strtol(optarg, NULL, 0);
                break;

            case 't':
                rcuhub_global_option.poll_timeout = strtol(optarg, NULL, 0);
                break;

            case 'l':
                rcuhub_global_option.log_level = strtol(optarg, NULL, 0);
                break;

            default:
                printf ("%s: Unrecognized option: %c\n\n", argv[0], optopt);

            /* fall through */
            case 'h':
            case '?':
                help(argv[0]);
                return -1;
        } /* end of main switch() */
    } /* end of argument parser loop */

    printf("* Arguments\n");
    printf("  =========\n");
//    printf("  - debug = '%s'\n", rcuhub_global_option.debug ? "true":"false");
//    printf("  - verbose = '%s'\n", rcuhub_global_option.verbose ? "true":"false");
    printf("  - outfile = '%s'\n", rcuhub_global_option.outfile);
    printf("  - vlsp channel id = %d\n", rcuhub_global_option.vlsp_cid);
    printf("  - event poll period = %d\n", rcuhub_global_option.poll_timeout);
    printf("  - log level = %d\n", rcuhub_global_option.log_level);

    return 0;
}

int main(int argc, const char *argv[])
{
    std::cout << "RCU_HUB" << std::endl;

    if (parse_options(argc, (char **)argv) != 0)
        return -1;

    rcuhub::GeniFwLoader loader;
    loader.load(rcuhub::GeniFWFactory::DUMMY);

    rcuhub::SPDIFIo *spdif = rcuhub::SPDIFIo::instance();
    rcuhub::VLSPIo *vlsp = rcuhub::VLSPIo::instance();
    rcuhub::IrIo *ir = rcuhub::IrIo::instance();

    std::thread spdif_run   { &rcuhub::SPDIFIo::loop, spdif };
    std::thread vlsp_run    { &rcuhub::VLSPIo::loop, vlsp };
    std::thread ir_run      { &rcuhub::IrIo::loop, ir };
    std::thread stress_run  { &stress_loop };

    vlsp->set_poll_period(rcuhub_global_option.poll_timeout);
    vlsp->set_log_level(rcuhub_global_option.log_level);
    if (rcuhub_global_option.outfile != NULL)
        vlsp->config_logger(rcuhub_global_option.outfile, rcuhub_global_option.vlsp_cid);

    vlsp_run.join();
    ir_run.join();
    spdif_run.join();
    stress_run.join();

    return 0;
}
