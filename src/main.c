/**
 * @file main.c
 * @brief Main entry point for the NServer application.
 *
 * This file contains the main function and version printing utility.
 */

#include <stdio.h>  // Standard I/O library for printf function

/**
 * @brief Version string for the NServer application.
 */
#define NSERVER_VERSION "1.0.0"

/**
 * @brief Prints the version information of NServer.
 *
 * This function outputs the application name and version to the console.
 */
static void print_version(void) {
    printf("NServer %s\n", NSERVER_VERSION);
}

/**
 * @brief Main entry point of the NServer application.
 *
 * Initializes and starts the server, currently a placeholder implementation
 * for Phase 1: Foundation Implementation.
 *
 * @return int Exit status (0 for success).
 */
int main(void) {
    print_version();  // Print version information
    printf("NServer v%s started\n", NSERVER_VERSION);
    printf("Phase 1: Foundation Implementation\n");
    printf("This is a placeholder implementation.\n");
    return 0;  // Successful exit
}
