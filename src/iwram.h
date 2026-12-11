#ifndef ZORK_IWRAM_H
#define ZORK_IWRAM_H

// Variables marked IWRAM_DATA live in the GBA's fast internal RAM (gba.ld puts
// every .iwram section there). Host builds have no such memory and ignore it.
#if defined(__arm__) && !defined(__aarch64__)
#define IWRAM_DATA __attribute__((section(".iwram")))
#else
#define IWRAM_DATA
#endif

#endif
