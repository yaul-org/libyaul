/*
 * Copyright (c) Israel Jacquez
 * See LICENSE for details.
 *
 * Israel Jacquez <mrkotfw@gmail.com>
 */

#ifndef _YAUL_KERNEL_FS_CDFS_H_
#define _YAUL_KERNEL_FS_CDFS_H_

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include <sys/cdefs.h>
#include <sys/types.h>

#include <cd-block.h>

#include <gamemath/uint32.h>

__BEGIN_DECLS

/* The maximum number of file list entries to read */
#define CDFS_FILELIST_ENTRIES_COUNT (4096)

/* CDFS limitations */
#define ISO_DIR_LEVEL_MAX       8
/* The longest name an entry holds, without its ";1": a file's name and extension are 30 characters together
 * with the '.' between them (ECMA-119 7.5.1), a directory's 31 (7.6.3) */
#define ISO_FILENAME_MAX_LENGTH 31

typedef uint32_t sector_t;

typedef union {
    /* Order matters to avoid GCC from padding */
    uint32_t buffer32[CDFS_SECTOR_SIZE / sizeof(uint32_t)];
    uint16_t buffer16[CDFS_SECTOR_SIZE / sizeof(uint16_t)];
    uint8_t buffer8[CDFS_SECTOR_SIZE];
} __packed sector_buffer_t;

static_assert(sizeof(sector_buffer_t) == CDFS_SECTOR_SIZE);

typedef void (*cdfs_sector_read_t)(sector_t sector, sector_buffer_t *sector_buffer);

typedef struct cdfs_config {
    cdfs_sector_read_t sector_read;

    sector_buffer_t *sectors;
    uint32_t sector_count;
} cdfs_config_t;

typedef enum cdfs_entry_type {
    CDFS_ENTRY_TYPE_INVALID   = 0,
    CDFS_ENTRY_TYPE_FILE      = 1,
    CDFS_ENTRY_TYPE_DIRECTORY = 2
} cdfs_entry_type_t;

typedef struct {
    cdfs_entry_type_t type;
    char name[ISO_FILENAME_MAX_LENGTH + 1];
    fad_t starting_fad;
    size_t size;
    uint16_t sector_count;
} __aligned(4) cdfs_filelist_entry_t;

static_assert(sizeof(cdfs_filelist_entry_t) == 48);

typedef struct {
    cdfs_filelist_entry_t *entries;
    uint32_t entries_pooled_count;
    uint32_t entries_count;
} cdfs_filelist_t;

typedef void (*cdfs_filelist_walk_t)(cdfs_filelist_t *filelist,
  const cdfs_filelist_entry_t *entry, void *args);

static inline uint32_t __always_inline
cdfs_sector_count_round(uint32_t length)
{
    return (uint32_pow2_round(length, 11) >> 11);
}

extern void cdfs_init(void);

extern void cdfs_config_set(const cdfs_config_t *config);

extern void cdfs_config_default_set(void);

extern void cdfs_filelist_init(cdfs_filelist_t *filelist,
  cdfs_filelist_entry_t *entries, int32_t count);

extern cdfs_filelist_entry_t *cdfs_entries_alloc(int32_t count);
extern void cdfs_entries_free(cdfs_filelist_entry_t *entries);

extern void cdfs_filelist_root_read(cdfs_filelist_t *filelist);
extern void cdfs_filelist_read(cdfs_filelist_t *filelist,
  const cdfs_filelist_entry_t root_entry);
extern void cdfs_filelist_walk(cdfs_filelist_t *filelist,
  const cdfs_filelist_entry_t *filelist_entry,
  cdfs_filelist_walk_t walker,
  void *args);

void cdfs_sector_read(sector_t sector, sector_buffer_t *sector_buffer);

__END_DECLS

#endif /* _YAUL_KERNEL_FS_CDFS_H_ */
