//-----------------------------------------
// NAME: Brandon Narine
// STUDENT NUMBER: 7894367
// COURSE: COMP 3430, SECTION: A01
// INSTRUCTOR: Saulo dos Santos
// ASSIGNMENT: assignment 3, QUESTION: question 1
//
// REMARKS: Reads a FAT32-formatted disk image and supports commands
//          like printing drive info, listing directories, and extracting files.
//
//-----------------------------------------

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>

#define _FILE_OFFSET_BITS 64
#define EOC_MARK 0x0FFFFFF8
#define BAD_CLUSTER 0x0FFFFFF7
#define FAT_ENTRY_MASK 0x0FFFFFFF
#define ATTR_READ_ONLY  0x01
#define ATTR_HIDDEN     0x02
#define ATTR_SYSTEM     0x04
#define ATTR_VOLUME_ID  0x08
#define ATTR_DIRECTORY  0x10
#define ATTR_ARCHIVE    0x20
#define ATTR_LONG_NAME  (ATTR_READ_ONLY | ATTR_HIDDEN | ATTR_SYSTEM | ATTR_VOLUME_ID)
#define ATTR_LONG_NAME_MASK (ATTR_LONG_NAME | ATTR_DIRECTORY | ATTR_ARCHIVE)

#pragma pack(push, 1)
typedef struct {
    uint8_t  BS_jmpBoot[3];
    uint8_t  BS_OEMName[8];
    uint16_t BPB_BytsPerSec;
    uint8_t  BPB_SecPerClus;
    uint16_t BPB_RsvdSecCnt;
    uint8_t  BPB_NumFATs;
    uint16_t BPB_RootEntCnt;
    uint16_t BPB_TotSec16;
    uint8_t  BPB_Media;
    uint16_t BPB_FATSz16;
    uint16_t BPB_SecPerTrk;
    uint16_t BPB_NumHeads;
    uint32_t BPB_HiddSec;
    uint32_t BPB_TotSec32;
    uint32_t BPB_FATSz32;
    uint16_t BPB_ExtFlags;
    uint16_t BPB_FSVer;
    uint32_t BPB_RootClus;
    uint16_t BPB_FSInfo;
    uint16_t BPB_BkBootSec;
    uint8_t  BPB_Reserved[12];
    uint8_t  BS_DrvNum;
    uint8_t  BS_Reserved1;
    uint8_t  BS_BootSig;
    uint32_t BS_VolID;
    uint8_t  BS_VolLab[11];
    uint8_t  BS_FilSysType[8];
} BootSector;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct {
    uint32_t FSI_LeadSig;
    uint8_t  FSI_Reserved1[480];
    uint32_t FSI_StrucSig;
    uint32_t FSI_Free_Count;
    uint32_t FSI_Nxt_Free;
    uint8_t  FSI_Reserved2[12];
    uint32_t FSI_TrailSig;
} FSInfo;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct {
    uint8_t  DIR_Name[11];
    uint8_t  DIR_Attr;
    uint8_t  DIR_NTRes;
    uint8_t  DIR_CrtTimeTenth;
    uint16_t DIR_CrtTime;
    uint16_t DIR_CrtDate;
    uint16_t DIR_LstAccDate;
    uint16_t DIR_FstClusHI;
    uint16_t DIR_WrtTime;
    uint16_t DIR_WrtDate;
    uint16_t DIR_FstClusLO;
    uint32_t DIR_FileSize;
} DirEntry;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct {
    uint8_t  LDIR_Ord;
    uint8_t  LDIR_Name1[10];
    uint8_t  LDIR_Attr;
    uint8_t  LDIR_Type;
    uint8_t  LDIR_Chksum;
    uint8_t  LDIR_Name2[12];
    uint16_t LDIR_FstClusLO;
    uint8_t  LDIR_Name3[4];
} LongDirEntry;
#pragma pack(pop)

// Open a disk image file, returning the file descriptor
int open_disk_image(const char *filename) {
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        perror("Error opening disk image");
        exit(EXIT_FAILURE);
    }
    return fd;
}

// Close the disk image file descriptor
void close_disk_image(int fd) {
    close(fd);
}

// Read exactly one sector at the given sector number into buffer
void read_sector(int fd, uint32_t sectorNum, uint8_t *buffer, uint16_t bytesPerSec) {
    off_t offset = (off_t)sectorNum * (off_t)bytesPerSec;
    if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
        perror("Error seeking to sector");
        exit(EXIT_FAILURE);
    }
    if (read(fd, buffer, bytesPerSec) != bytesPerSec) {
        perror("Error reading sector");
        exit(EXIT_FAILURE);
    }
}

// Format and print the drive information for the info command
void print_drive_info(const BootSector *bs, const FSInfo *fsi) {
    char oemName[9] = {0};
    char volLabel[12] = {0};
    strncpy(oemName, (char*)bs->BS_OEMName, 8);
    strncpy(volLabel, (char*)bs->BS_VolLab, 11);

    // Calculate bytes per cluster
    uint32_t clusterBytes = bs->BPB_SecPerClus * bs->BPB_BytsPerSec;

    uint32_t firstDataSector = bs->BPB_RsvdSecCnt + (bs->BPB_NumFATs * bs->BPB_FATSz32);
    uint32_t totalDataClusters = (bs->BPB_TotSec32 - firstDataSector) / bs->BPB_SecPerClus;

    // We cast to uint64_t to prevent overflow during the multiplication.
    uint32_t usableKB = ((uint64_t)totalDataClusters * clusterBytes) / 1024;
    uint32_t freeKB = ((uint64_t)fsi->FSI_Free_Count * clusterBytes) / 1024;
    uint32_t totalSpaceKB = ((uint64_t)bs->BPB_TotSec32 * bs->BPB_BytsPerSec) / 1024;

    printf("\n--------------------------------------------\n");
    printf("%-25s %s\n", "OEM Name:", oemName);
    printf("%-25s %s\n", "Drive Name:", volLabel);
    printf("%-25s %u KB\n", "Free Space:", freeKB);
    printf("%-25s %u KB\n", "Total space:", totalSpaceKB);
    printf("%-25s %u KB\n", "Usable Space:", usableKB);
    printf("%-25s %u\n", "Cluster Size (sectors):", bs->BPB_SecPerClus);
    printf("%-25s %u bytes\n", "Cluster Size (bytes):", clusterBytes);
    printf("--------------------------------------------\n\n");
}

// Read the FAT entry for a given cluster number
uint32_t read_fat_entry(int fd, uint32_t clusterNum, const BootSector *bs) {
    uint32_t fatOffset = clusterNum * 4;
    uint32_t fatSecNum = bs->BPB_RsvdSecCnt + (fatOffset / bs->BPB_BytsPerSec);
    uint32_t fatEntOffset = fatOffset % bs->BPB_BytsPerSec;

    uint8_t sectorBuf[bs->BPB_BytsPerSec];
    read_sector(fd, fatSecNum, sectorBuf, bs->BPB_BytsPerSec);

    uint32_t fatEntry;
    memcpy(&fatEntry, &sectorBuf[fatEntOffset], sizeof(uint32_t));

    return fatEntry & FAT_ENTRY_MASK;
}

// Check if a FAT entry value indicates end-of-chain
int is_end_of_chain(uint32_t fatEntry) {
    return fatEntry >= EOC_MARK;
}

// Check if a FAT entry value indicates a bad cluster
int is_bad_cluster(uint32_t fatEntry) {
    return fatEntry == BAD_CLUSTER;
}

// Convert a string to uppercase for case-insensitive path matching
void to_uppercase(char *str) {
    for (int i = 0; str[i]; i++) {
        if (str[i] >= 'a' && str[i] <= 'z') str[i] -= 32;
    }
}

// Read an entire cluster (multiple sectors) into a buffer
void read_cluster(int fd, uint32_t clusterNum, uint8_t *buffer, const BootSector *bs) {
    uint32_t dataSec = bs->BPB_RsvdSecCnt + (bs->BPB_NumFATs * bs->BPB_FATSz32);
    uint32_t firstSec = ((clusterNum - 2) * bs->BPB_SecPerClus) + dataSec;
    for (int i = 0; i < bs->BPB_SecPerClus; i++) {
        read_sector(fd, firstSec + i, buffer + (i * bs->BPB_BytsPerSec), bs->BPB_BytsPerSec);
    }
}



// Forward declaration for mutual recursion
void read_directory(int fd, uint32_t startCluster, const BootSector *bs, int depth);

// Format an 8.3 short filename into a null-terminated string
void format_short_name(const uint8_t *dirName, char *outBuffer) {
    int outIdx = 0;
    for (int i = 0; i < 8 && dirName[i] != ' '; i++) {
        outBuffer[outIdx++] = dirName[i];
    }
    if (dirName[8] != ' ') {
        outBuffer[outIdx++] = '.';
        for (int i = 8; i < 11 && dirName[i] != ' '; i++) {
            outBuffer[outIdx++] = dirName[i];
        }
    }
    outBuffer[outIdx] = '\0';
}

// Search a directory cluster chain for a specific short name
int find_in_chain(int fd, uint32_t startClus, const BootSector *bs, const char *target, DirEntry *out) {
    uint32_t clusBytes = bs->BPB_SecPerClus * bs->BPB_BytsPerSec;
    uint8_t *buf = malloc(clusBytes);
    uint32_t curClus = startClus;
    while (!is_end_of_chain(curClus) && !is_bad_cluster(curClus)) {
        read_cluster(fd, curClus, buf, bs);
        DirEntry *entries = (DirEntry *)buf;
        for (uint32_t i = 0; i < clusBytes / sizeof(DirEntry); i++) {
            if (entries[i].DIR_Name[0] == 0x00) { free(buf); return 0; }
            if (entries[i].DIR_Name[0] == 0xE5 || (entries[i].DIR_Attr & ATTR_LONG_NAME_MASK) == ATTR_LONG_NAME) continue;
            char name[13];
            format_short_name(entries[i].DIR_Name, name);
            if (strcmp(name, target) == 0) { *out = entries[i]; free(buf); return 1; }
        }
        curClus = read_fat_entry(fd, curClus, bs);
    }
    free(buf);
    return 0;
}

// Resolve a full path to its DirEntry by traversing directories
int resolve_path(int fd, const char *path, const BootSector *bs, DirEntry *result) {
    char pathCopy[256];
    strncpy(pathCopy, path, 255);
    pathCopy[255] = '\0';
    to_uppercase(pathCopy);
    uint32_t curClus = bs->BPB_RootClus;
    char *token = strtok(pathCopy, "/");
    while (token != NULL) {
        if (!find_in_chain(fd, curClus, bs, token, result)) return -1;
        token = strtok(NULL, "/");
        if (token != NULL) {
            if (!(result->DIR_Attr & ATTR_DIRECTORY)) return -1;
            curClus = ((uint32_t)result->DIR_FstClusHI << 16) | result->DIR_FstClusLO;
        }
    }
    return 0;
}

// Extract a file via its cluster chain and write to the local filesystem
int extract_file(int fd, const DirEntry *entry, const BootSector *bs, const char *outPath) {
    int outFd = open(outPath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (outFd < 0) return -1;
    uint32_t clusBytes = bs->BPB_SecPerClus * bs->BPB_BytsPerSec;
    uint8_t *buf = malloc(clusBytes);
    uint32_t curClus = ((uint32_t)entry->DIR_FstClusHI << 16) | entry->DIR_FstClusLO;
    uint32_t bytesLeft = entry->DIR_FileSize;
    while (!is_end_of_chain(curClus) && !is_bad_cluster(curClus) && bytesLeft > 0) {
        read_cluster(fd, curClus, buf, bs);
        uint32_t toWrite = (bytesLeft < clusBytes) ? bytesLeft : clusBytes;
        write(outFd, buf, toWrite);
        bytesLeft -= toWrite;
        curClus = read_fat_entry(fd, curClus, bs);
    }
    free(buf);
    close(outFd);
    return 0;
}

// Route the get command, create output directory, and extract file
void handle_get_command(int fd, const BootSector *bs, const char *path) {
    DirEntry targetEntry;
    if (resolve_path(fd, path, bs, &targetEntry) != 0) {
        fprintf(stderr, "File not found: %s\n", path);
        return;
    }
    const char *fileName = strrchr(path, '/');
    fileName = (fileName) ? fileName + 1 : path;
    char outPath[256];
    (void)mkdir("output", 0755);
    snprintf(outPath, sizeof(outPath), "output/%s", fileName);
    if (extract_file(fd, &targetEntry, bs, outPath) == 0) {
        printf("Successfully extracted to %s\n", outPath);
    } else {
        fprintf(stderr, "Failed to write output file.\n");
    }
}

// Extract ASCII characters from a LongDirEntry into the correct position in a buffer
void extract_lfn_chars(const LongDirEntry *lfn, char *fullName) {
    int offset = ((lfn->LDIR_Ord & 0x3F) - 1) * 13;
    uint8_t chars[13] = {
        lfn->LDIR_Name1[0], lfn->LDIR_Name1[2], lfn->LDIR_Name1[4], lfn->LDIR_Name1[6], lfn->LDIR_Name1[8],
        lfn->LDIR_Name2[0], lfn->LDIR_Name2[2], lfn->LDIR_Name2[4], lfn->LDIR_Name2[6], lfn->LDIR_Name2[8], lfn->LDIR_Name2[10],
        lfn->LDIR_Name3[0], lfn->LDIR_Name3[2]
    };
    for (int i = 0; i < 13; i++) {
        if (chars[i] == 0xFF || chars[i] == 0x00) {
            break;
        }
        fullName[offset + i] = (char)chars[i];
    }
}

// Process a single directory entry, printing its long name (if valid) or short name
void process_dir_entry(int fd, const DirEntry *entry, const BootSector *bs, int depth, const char *lfn) {
    if (entry->DIR_Name[0] == 0xE5 || entry->DIR_Name[0] == 0x05) {
        return;
    }
    if ((entry->DIR_Attr & ATTR_VOLUME_ID) && !(entry->DIR_Attr & ATTR_DIRECTORY)) {
        return;
    }
    if (entry->DIR_Attr & ATTR_HIDDEN) {
        return;
    }
    char sfn[13];
    format_short_name(entry->DIR_Name, sfn);
    if (strcmp(sfn, ".") == 0 || strcmp(sfn, "..") == 0) {
        return;
    }
    for (int i = 0; i < depth; i++) {
        printf("-");
    }
    if (entry->DIR_Attr & ATTR_DIRECTORY) {
        if (lfn[0] != '\0') printf("Directory: %s\t (Long Directory Name: %s)\n", sfn, lfn);
        else printf("Directory: %s\n", sfn);
        uint32_t fstClus = ((uint32_t)entry->DIR_FstClusHI << 16) | entry->DIR_FstClusLO;
        read_directory(fd, fstClus, bs, depth + 1);
    } else {
        if (lfn[0] != '\0') {
            printf("File: %s\t (Long File Name: %s)\n", sfn, lfn);
        }
        else {
            printf("File: %s\n", sfn);
        }

    }
}

    // Read all entries in a directory cluster chain recursively
    void read_directory(int fd, uint32_t startCluster, const BootSector *bs, int depth) {
        uint32_t curClus = startCluster;
        uint32_t dataSec = bs->BPB_RsvdSecCnt + (bs->BPB_NumFATs * bs->BPB_FATSz32);
        uint32_t clusBytes = bs->BPB_SecPerClus * bs->BPB_BytsPerSec;
        uint8_t *buf = malloc(clusBytes);
        char lfnBuf[256] = {0};

        while (!is_end_of_chain(curClus) && !is_bad_cluster(curClus)) {
            uint32_t firstSec = ((curClus - 2) * bs->BPB_SecPerClus) + dataSec;
            for (int i = 0; i < bs->BPB_SecPerClus; i++) {
                read_sector(fd, firstSec + i, buf + (i * bs->BPB_BytsPerSec), bs->BPB_BytsPerSec);
            }
            DirEntry *entries = (DirEntry *)buf;
            for (uint32_t i = 0; i < clusBytes / sizeof(DirEntry); i++) {
                if (entries[i].DIR_Name[0] == 0x00) {
                    free(buf);
                    return;
                }
                if ((entries[i].DIR_Attr & ATTR_LONG_NAME_MASK) == ATTR_LONG_NAME) {
                    extract_lfn_chars((LongDirEntry *)&entries[i], lfnBuf);
                } else {
                    process_dir_entry(fd, &entries[i], bs, depth, lfnBuf);
                    memset(lfnBuf, 0, sizeof(lfnBuf));
                }
            }
            curClus = read_fat_entry(fd, curClus, bs);
        }
        free(buf);
    }

// Main entry point to parse arguments and route commands
int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <imagename> <command> [path]\n", argv[0]);
        return EXIT_FAILURE;
    }

    int fd = open_disk_image(argv[1]);
    uint8_t bootBuf[512];
    read_sector(fd, 0, bootBuf, 512);

    if (bootBuf[510] != 0x55 || bootBuf[511] != 0xAA) {
        fprintf(stderr, "Invalid boot sector signature\n");
        return EXIT_FAILURE;
    }

    BootSector *bs = (BootSector*)bootBuf;
    uint8_t fsiBuf[512];
    read_sector(fd, bs->BPB_FSInfo, fsiBuf, bs->BPB_BytsPerSec);
    FSInfo *fsi = (FSInfo*)fsiBuf;

    if (strcmp(argv[2], "info") == 0) {
        print_drive_info(bs, fsi);
    } else if (strcmp(argv[2], "list") == 0) {
        printf("\n-------------------------------------------- DIRECTORY LISTING --------------------------------------------\n");
        read_directory(fd, bs->BPB_RootClus, bs, 0);
        printf("-------------------------------------------------------------------------------------------------------------\n\n");
    } else if (strcmp(argv[2], "get") == 0) {
        if (argc < 4) {
            fprintf(stderr, "Usage: %s <imagename> get <path>\n", argv[0]);
        } else {
            handle_get_command(fd, bs, argv[3]);
        }
    } else {
        fprintf(stderr, "Unknown command: %s\n", argv[2]);
    }

    close_disk_image(fd);
    return EXIT_SUCCESS;
}
