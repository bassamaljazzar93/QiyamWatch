/*******************************************************************************
 * QiyamWatch - LVGL File System Driver Implementation
 * Enables LVGL to read images directly from SD card
 ******************************************************************************/

#include "LVGL_FS.h"

// File system driver letter for SD card
#define FS_LETTER 'S'

// ==================== File System Callbacks ====================

// Check if driver is ready
static bool fs_ready(lv_fs_drv_t* drv) {
    return SD_MMC.cardType() != CARD_NONE;
}

// Open a file
static void* fs_open(lv_fs_drv_t* drv, const char* path, lv_fs_mode_t mode) {
    const char* flags = "r";
    if (mode == LV_FS_MODE_WR) flags = "w";
    else if (mode == LV_FS_MODE_RD) flags = "r";
    else if (mode == (LV_FS_MODE_WR | LV_FS_MODE_RD)) flags = "r+";

    DEBUG_PRINTF("LVGL_FS: Opening %s (mode: %s)\n", path, flags);

    File file = SD_MMC.open(path, flags);

    if (!file) {
        DEBUG_PRINTF("LVGL_FS: FAILED to open %s\n", path);
        return NULL;
    }

    // Allocate memory for file handle
    File* fp = new File(file);
    DEBUG_PRINTF("LVGL_FS: Opened successfully, size: %d bytes\n", fp->size());

    return (void*)fp;
}

// Close a file
static lv_fs_res_t fs_close(lv_fs_drv_t* drv, void* file_p) {
    File* fp = (File*)file_p;
    DEBUG_PRINTLN("LVGL_FS: Closing file");
    fp->close();
    delete fp;
    return LV_FS_RES_OK;
}

// Read from a file
static lv_fs_res_t fs_read(lv_fs_drv_t* drv, void* file_p, void* buf, uint32_t btr, uint32_t* br) {
    File* fp = (File*)file_p;
    *br = fp->read((uint8_t*)buf, btr);
    // DEBUG_PRINTF("LVGL_FS: Read %d/%d bytes\n", *br, btr);
    return LV_FS_RES_OK;
}

// Write to a file
static lv_fs_res_t fs_write(lv_fs_drv_t* drv, void* file_p, const void* buf, uint32_t btw, uint32_t* bw) {
    File* fp = (File*)file_p;
    *bw = fp->write((const uint8_t*)buf, btw);
    return LV_FS_RES_OK;
}

// Seek in a file
static lv_fs_res_t fs_seek(lv_fs_drv_t* drv, void* file_p, uint32_t pos, lv_fs_whence_t whence) {
    File* fp = (File*)file_p;
    SeekMode mode = SeekSet;
    if (whence == LV_FS_SEEK_CUR) mode = SeekCur;
    else if (whence == LV_FS_SEEK_END) mode = SeekEnd;

    bool ok = fp->seek(pos, mode);
    return ok ? LV_FS_RES_OK : LV_FS_RES_UNKNOWN;
}

// Get current position
static lv_fs_res_t fs_tell(lv_fs_drv_t* drv, void* file_p, uint32_t* pos_p) {
    File* fp = (File*)file_p;
    *pos_p = fp->position();
    return LV_FS_RES_OK;
}

// ==================== Initialization ====================

void LVGL_FS_Init() {
    static lv_fs_drv_t fs_drv;
    lv_fs_drv_init(&fs_drv);

    fs_drv.letter = FS_LETTER;
    fs_drv.ready_cb = fs_ready;
    fs_drv.open_cb = fs_open;
    fs_drv.close_cb = fs_close;
    fs_drv.read_cb = fs_read;
    fs_drv.write_cb = fs_write;
    fs_drv.seek_cb = fs_seek;
    fs_drv.tell_cb = fs_tell;

    lv_fs_drv_register(&fs_drv);

    DEBUG_PRINTLN("LVGL_FS: File system driver registered (S:)");

    // List root directory to see what's available
    DEBUG_PRINTLN("LVGL_FS: Listing /quran directory...");
    File root = SD_MMC.open("/quran");
    if (root && root.isDirectory()) {
        File file = root.openNextFile();
        int count = 0;
        while (file && count < 10) {
            DEBUG_PRINTF("  -> %s %s\n", file.isDirectory() ? "[DIR]" : "[FILE]", file.name());
            file = root.openNextFile();
            count++;
        }
        root.close();
    } else {
        DEBUG_PRINTLN("LVGL_FS: /quran directory not found!");

        // Try listing root
        DEBUG_PRINTLN("LVGL_FS: Listing root directory...");
        root = SD_MMC.open("/");
        if (root) {
            File file = root.openNextFile();
            int count = 0;
            while (file && count < 10) {
                DEBUG_PRINTF("  -> %s %s\n", file.isDirectory() ? "[DIR]" : "[FILE]", file.name());
                file = root.openNextFile();
                count++;
            }
            root.close();
        }
    }

    // Test .bin files
    DEBUG_PRINTLN("LVGL_FS: Testing .bin files...");

    // Test with SD_MMC directly
    if (SD_MMC.exists("/quran/dark/001/001_000.bin")) {
        DEBUG_PRINTLN("LVGL_FS: FOUND /quran/dark/001/001_000.bin");
        File f = SD_MMC.open("/quran/dark/001/001_000.bin");
        if (f) {
            DEBUG_PRINTF("LVGL_FS: File size: %d bytes\n", f.size());
            f.close();
        }
    } else {
        DEBUG_PRINTLN("LVGL_FS: NOT FOUND /quran/dark/001/001_000.bin");

        // List what's in 001 folder
        DEBUG_PRINTLN("LVGL_FS: Listing /quran/dark/001/...");
        File dir = SD_MMC.open("/quran/dark/001");
        if (dir && dir.isDirectory()) {
            File file = dir.openNextFile();
            int count = 0;
            while (file && count < 10) {
                DEBUG_PRINTF("  -> %s (%d bytes)\n", file.name(), file.size());
                file = dir.openNextFile();
                count++;
            }
            dir.close();
        } else {
            DEBUG_PRINTLN("LVGL_FS: Cannot open /quran/dark/001 directory");
        }
    }
}
