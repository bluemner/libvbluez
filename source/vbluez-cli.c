/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 *
 * Cli can be used to generate Locally Administered Address (LAA)
 */
#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <stdbool.h>
#include "vbluez-commands.h"

static void print_usage(const char *prog_name) {
    printf("Usage: %s [OPTIONS]\n\n", prog_name);
    printf("Options:\n");
    printf("  -c, --current     Output the current Bluetooth MAC address\n");
    printf("  -g, --generate    Generate and output a random Locally Administered Address (LAA)\n");
    printf("  -h, --help        Show this help message\n\n");
    printf("If no options are provided, both current and generated addresses are displayed.\n");
}

int main(int argc, char *argv[]) {
    bool show_current = false;
    bool show_generated = false;

    static struct option long_options[] = {
        {"current",  no_argument, 0, 'c'},
        {"generate", no_argument, 0, 'g'},
        {"help",     no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "cgh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'c':
                show_current = true;
                break;
            case 'g':
                show_generated = true;
                break;
            case 'h':
                print_usage(argv[0]);
                return EXIT_SUCCESS;
            default:
                print_usage(argv[0]);
                return EXIT_FAILURE;
        }
    }

    // Default behavior: show both if no flags are passed
    if (!show_current && !show_generated) {
        show_current = true;
        show_generated = true;
    }

    int exit_code = EXIT_SUCCESS;

    if (show_current) {
        macaddress_t current_mac = {0};
        if (vbluez_current_macaddress(current_mac) == 0) {
            printf("Current MAC:   %s\n", current_mac);
        } else {
            fprintf(stderr, "Error: Failed to retrieve current Bluetooth MAC address.\n");
            exit_code = EXIT_FAILURE;
        }
    }

    if (show_generated) {
        mac_t raw_mac = {0};
        macaddress_t generated_mac = {0};

        if (vbluez_macaddress_locally_administered_address(raw_mac) == 0 &&
            vbluez_generate_macaddress(raw_mac, generated_mac) == 0) {
            printf("Generated LAA: %s\n", generated_mac);
        } else {
            fprintf(stderr, "Error: Failed to generate Locally Administered Address.\n");
            exit_code = EXIT_FAILURE;
        }
    }

    return exit_code;
}