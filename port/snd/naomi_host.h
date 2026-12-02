/* naomi_host.h: what CvS2's aica.c and arm7.c ask of the host (its naomi_host.h), as the Ikaruga port gives it */
#ifndef NAOMI_HOST_H
#define NAOMI_HOST_H
#include <stddef.h>
#include <stdint.h>
#define SH4_RAM_SIZE 0x02000000u
#define host_ram_size SH4_RAM_SIZE
void host_log(const char *fmt, ...);
void *host_keep_block(size_t size);     /* snd_host.c: the AICA's RAM, the memfd mapped at 0xA0800000 */
#endif
