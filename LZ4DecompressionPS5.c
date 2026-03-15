/*
 * LZ4DecompressionPS5.c - PS5 LZ4 Decompressor ELF
 * 
 * Auto-detects .lz4 files in current directory and decompresses them
 * Based on working ZST decompressor pattern
 * 
 * Usage - just run with no arguments:
 *   LZ4DecompressionPS5.elf
 * 
 * Automatically finds and decompresses .lz4 files
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <dirent.h>
#include <lz4frame.h>

#define IO_BUF     (4 * 1024 * 1024)   /* 4 MB buffer */
#define MAX_PATH   4096

/* PS5 notification - struct format */
typedef struct notify_request {
    char useless1[45];
    char message[3075];
} notify_request_t;

extern int sceKernelSendNotificationRequest(int, notify_request_t*, size_t, int) __attribute__((weak));

void send_notification(const char *message) {
    printf("%s\n", message);
    fflush(stdout);
    
    if (sceKernelSendNotificationRequest) {
        notify_request_t req;
        memset(&req, 0, sizeof(req));
        snprintf(req.message, sizeof(req.message), "%s", message);
        sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
    }
}

/* Check if filename ends with .lz4 (case-insensitive) */
static int is_lz4_file(const char *filename)
{
    size_t len = strlen(filename);
    if (len < 5) return 0;
    const char *ext = filename + len - 4;
    return strcasecmp(ext, ".lz4") == 0;
}

/* Generate output filename by removing .lz4 extension */
static void get_output_path(const char *input_path, char *output_path, size_t max_len)
{
    size_t len = strlen(input_path);
    snprintf(output_path, max_len, "%.*s", (int)(len - 4), input_path);
}

/* ================================================================ */
/* Decompress with LZ4 using the ZST pattern                       */
/* ================================================================ */
static int decompress_file(const char *src, const char *dst)
{
    FILE *fin  = NULL;
    FILE *fout = NULL;
    LZ4F_dctx *dctx = NULL;
    uint8_t *ibuf = NULL;
    uint8_t *obuf = NULL;
    int rc = -1;
    char notif[512];

    fin = fopen(src, "rb");
    if (!fin) {
        snprintf(notif, sizeof(notif), "ERROR: Cannot open %s", src);
        send_notification(notif);
        fprintf(stderr, "  [ERR] open src failed: %s  (%s)\n", src, strerror(errno));
        goto done;
    }

    fout = fopen(dst, "wb");
    if (!fout) {
        snprintf(notif, sizeof(notif), "ERROR: Cannot write %s", dst);
        send_notification(notif);
        fprintf(stderr, "  [ERR] create dst failed: %s  (%s)\n", dst, strerror(errno));
        goto done;
    }

    LZ4F_errorCode_t err = LZ4F_createDecompressionContext(&dctx, LZ4F_VERSION);
    if (LZ4F_isError(err)) {
        snprintf(notif, sizeof(notif), "ERROR: Cannot create LZ4 context");
        send_notification(notif);
        fprintf(stderr, "  [ERR] LZ4F_createDecompressionContext: %s\n", LZ4F_getErrorName(err));
        goto done;
    }

    ibuf = malloc(IO_BUF);
    obuf = malloc(IO_BUF);
    if (!ibuf || !obuf) {
        snprintf(notif, sizeof(notif), "ERROR: Memory allocation failed");
        send_notification(notif);
        fprintf(stderr, "  [ERR] out of memory\n");
        goto done;
    }

    {
        size_t n;
        long long written = 0;
        long long last_notify = 0;
        int chunk_count = 0;

        /* OUTER LOOP: Read IO_BUF chunks from compressed file */
        while ((n = fread(ibuf, 1, IO_BUF, fin)) > 0) {
            size_t in_pos = 0;

            /* INNER LOOP: Process all input in this chunk */
            while (in_pos < n) {
                size_t in_size = n - in_pos;
                size_t out_size = IO_BUF;

                size_t ret = LZ4F_decompress(
                    dctx,
                    obuf,
                    &out_size,
                    ibuf + in_pos,
                    &in_size,
                    NULL
                );

                if (LZ4F_isError(ret)) {
                    snprintf(notif, sizeof(notif), "ERROR: LZ4 decompression failed");
                    send_notification(notif);
                    fprintf(stderr, "  [ERR] lz4: %s\n", LZ4F_getErrorName(ret));
                    goto done;
                }

                in_pos += in_size;

                if (out_size > 0) {
                    if (fwrite(obuf, 1, out_size, fout) != out_size) {
                        snprintf(notif, sizeof(notif), "ERROR: Write failed");
                        send_notification(notif);
                        fprintf(stderr, "  [ERR] write failed: %s  (%s)\n", dst, strerror(errno));
                        goto done;
                    }
                    written += (long long)out_size;
                }
            }

            chunk_count++;
            
            /* Send progress update every 50MB or every 10 chunks */
            if (written - last_notify >= 50 * 1024 * 1024 || chunk_count % 10 == 0) {
                double mb_written = (double)written / (1024.0 * 1024.0);
                snprintf(notif, sizeof(notif), "Decompressing... %.1f MB", mb_written);
                send_notification(notif);
                printf("  Progress: %.1f MB\n", mb_written);
                last_notify = written;
            }
        }

        if (ferror(fin)) {
            snprintf(notif, sizeof(notif), "ERROR: Read error");
            send_notification(notif);
            fprintf(stderr, "  [ERR] read error: %s  (%s)\n", src, strerror(errno));
            goto done;
        }

        double mb_total = (double)written / (1024.0 * 1024.0);
        snprintf(notif, sizeof(notif), "OK: %.1f MB", mb_total);
        send_notification(notif);
        printf("  OK  (%.1f MB written)\n", mb_total);
        rc = 0;
    }

done:
    if (dctx) LZ4F_freeDecompressionContext(dctx);
    free(ibuf);
    free(obuf);
    if (fin)  fclose(fin);
    if (fout) fclose(fout);
    return rc;
}

/* ================================================================ */
/* Main - Auto-detect .lz4 files                                   */
/* ================================================================ */
int main(int argc, char *argv[])
{
    const char *search_dir = ".";
    
    /* If argument provided, use it as search directory */
    if (argc > 1) {
        search_dir = argv[1];
    } else {
        /* Try common PS5 paths if no argument */
        struct stat st;
        if (stat("/mnt/usb0", &st) == 0) {
            search_dir = "/mnt/usb0";
        } else if (stat("/data", &st) == 0) {
            search_dir = "/data";
        }
    }

    printf("\n");
    printf("========================================\n");
    printf("LZ4 Decompression for PS5\n");
    printf("========================================\n");
    printf("Scanning: %s\n\n", search_dir);

    send_notification("LZ4 Decompression Starting");

    DIR *dir = opendir(search_dir);
    if (!dir) {
        send_notification("ERROR: Cannot open directory");
        fprintf(stderr, "ERROR: Cannot open directory: %s\n", search_dir);
        return 1;
    }

    struct dirent *entry;
    int found = 0;
    int success_count = 0;

    while ((entry = readdir(dir)) != NULL) {
        if (!is_lz4_file(entry->d_name)) {
            continue;
        }

        found++;
        
        char src_full[MAX_PATH];
        char dst_full[MAX_PATH];
        
        snprintf(src_full, sizeof(src_full), "%s/%s", search_dir, entry->d_name);
        get_output_path(src_full, dst_full, sizeof(dst_full));

        printf("[%d] Found: %s\n", found, entry->d_name);
        printf("    Output: %s\n", dst_full);

        char notif[512];
        snprintf(notif, sizeof(notif), "Decompressing: %s", entry->d_name);
        send_notification(notif);

        if (decompress_file(src_full, dst_full) == 0) {
            printf("    ✓ Success\n\n");
            success_count++;
        } else {
            printf("    ✗ Failed\n\n");
        }
    }

    closedir(dir);

    if (found == 0) {
        printf("No .lz4 files found in: %s\n", search_dir);
        printf("========================================\n\n");
        send_notification("ERROR: No .lz4 files found");
        return 1;
    }

    printf("========================================\n");
    printf("Complete: %d/%d files decompressed\n", success_count, found);
    printf("========================================\n\n");

    char final_notif[512];
    snprintf(final_notif, sizeof(final_notif), "Complete: %d/%d files", success_count, found);
    send_notification(final_notif);

    return (success_count == found) ? 0 : 1;
}



