const char *nyx_str = "";
#include "config.h"
hekate_config h_cfg;
#include <string.h>
#include "display/di.h"
#include "gfx/gfx.h"
#include "libs/fatfs/ff.h"
#include "mem/heap.h"
#include "power/max77620.h"
#include "soc/bpmp.h"
#include "soc/t210.h"
#include "soc/fuse.h"
#include "soc/hw_init.h"
#include "storage/mbr_gpt.h"
#include "storage/nx_sd.h"
#include "storage/sdmmc.h"
#include "utils/btn.h"
#include "utils/util.h"
extern void pivot_stack(u32 stack_top);
typedef struct __attribute__((packed)) { u8 boot_cfg, autoboot, autoboot_list, extra_cfg; char id[8]; } hekate_boot_cfg_t;
#define EXTRA_CFG_FORCE_EMUMMC_DIS (1 << 1)
static int ipatch_cnt = 0;
void count_ipatch(u32 o, u32 v) { ipatch_cnt++; }
bool is_console_patched() { if (h_cfg.t210b01) return true; ipatch_cnt = 0; fuse_read_ipatch(count_ipatch); return (ipatch_cnt > 0); }
bool has_gpt_or_linux_part() { mbr_t mbr; if (!sdmmc_storage_read(&sd_storage, 0, 1, &mbr)) return false; for (int i = 0; i < 4; i++) if (mbr.partitions[i].type == 0x83 || mbr.partitions[i].type == 0xEE) return true; return false; }
bool path_exists(const char *p) { FILINFO f; return (f_stat(p, &f) == FR_OK); }
const char *detect_android_id() {
    if (!has_gpt_or_linux_part()) return NULL;
    if (path_exists("sd:/switchroot/android/coreboot.rom")) return "RBTANDL";
    if (path_exists("sd:/switchroot/android15")) return "RBTAN15";
    if (path_exists("sd:/switchroot/android14")) return "RBTAN14";
    if (path_exists("sd:/switchroot/android13")) return "RBTAN13";
    if (path_exists("sd:/switchroot/android12")) return "RBTAN12";
    if (path_exists("sd:/switchroot/android11")) return "RBTAN11";
    if (path_exists("sd:/switchroot/android")) return "RBTAND";
    return NULL;
}
const char *detect_linux_id() {
    if (path_exists("sd:/lakka/boot/coreboot.rom")) return "RBTLAKL";
    if (path_exists("sd:/lakka") || path_exists("sd:/switchroot/lakka")) return "RBTLAK";
    if (path_exists("sd:/batocera") || path_exists("sd:/switchroot/batocera")) return "RBTBAT";
    if (!has_gpt_or_linux_part()) return NULL;
    if (path_exists("sd:/switchroot/ubuntu/coreboot.rom")) return "RBTUBUL";
    if (path_exists("sd:/switchroot/ubuntu")) return "RBTUBU";
    if (path_exists("sd:/switchroot/fedora")) return "RBTFED";
    if (path_exists("sd:/switchroot/debian")) return "RBTDEB";
    if (path_exists("sd:/switchroot/arch")) return "RBTARC";
    if (path_exists("sd:/switchroot/manjaro")) return "RBTMAN";
    if (path_exists("sd:/switchroot/gentoo")) return "RBTGEN";
    if (path_exists("sd:/switchroot/steamos")) return "RBTSTM";
    if (path_exists("sd:/switchroot/l4t")) return "RBTL4T";
    if (path_exists("sd:/switchroot/linux")) return "RBTLNX";
    return NULL;
}
void ensure_rebootto_config() {
    f_mkdir("sd:/config"); f_mkdir("sd:/config/rebootto");
    bool w = false; FIL fp;
    if (f_open(&fp, "sd:/config/rebootto/hekate_ipl.ini", FA_READ) != FR_OK) w = true;
    else { char b[4096] = {0}; UINT br = 0; f_read(&fp, b, sizeof(b) - 1, &br); f_close(&fp); if (!strstr(b, "id=RBTUBUL") || !strstr(b, "id=RBTAN15")) w = true; }
    if (w) {
        const char *ini =
            "[ofw]\nid=RBTOFW\nstock=1\nemummc_force_disable=1\n\n"
            "[semistock]\nid=RBTSEMI\nfss0=atmosphere/package3\nstock=1\nemummc_force_disable=1\n\n"
            "[sysmmc cfw]\nid=RBTSYS\nfss0=atmosphere/package3\nemummc_force_disable=1\n\n"
            "[emummc cfw]\nid=RBTEMU\nfss0=atmosphere/package3\nemummc_force_enable=1\n\n"
            "[android dynamic]\nid=RBTAND\nl4t=1\nboot_path=switchroot/android/\n\n"
            "[android 11 dynamic]\nid=RBTAN11\nl4t=1\nboot_path=switchroot/android11/\n\n"
            "[android 12 dynamic]\nid=RBTAN12\nl4t=1\nboot_path=switchroot/android12/\n\n"
            "[android 13 dynamic]\nid=RBTAN13\nl4t=1\nboot_path=switchroot/android13/\n\n"
            "[android 14 dynamic]\nid=RBTAN14\nl4t=1\nboot_path=switchroot/android14/\n\n"
            "[android 15 dynamic]\nid=RBTAN15\nl4t=1\nboot_path=switchroot/android15/\n\n"
            "[android legacy]\nid=RBTANDL\npayload=switchroot/android/coreboot.rom\n\n"
            "[ubuntu dynamic]\nid=RBTUBU\nl4t=1\nboot_path=switchroot/ubuntu/\n\n"
            "[ubuntu legacy]\nid=RBTUBUL\npayload=switchroot/ubuntu/coreboot.rom\n\n"
            "[fedora dynamic]\nid=RBTFED\nl4t=1\nboot_path=switchroot/fedora/\n\n"
            "[debian dynamic]\nid=RBTDEB\nl4t=1\nboot_path=switchroot/debian/\n\n"
            "[arch dynamic]\nid=RBTARC\nl4t=1\nboot_path=switchroot/arch/\n\n"
            "[manjaro dynamic]\nid=RBTMAN\nl4t=1\nboot_path=switchroot/manjaro/\n\n"
            "[gentoo dynamic]\nid=RBTGEN\nl4t=1\nboot_path=switchroot/gentoo/\n\n"
            "[steamos dynamic]\nid=RBTSTM\nl4t=1\nboot_path=switchroot/steamos/\n\n"
            "[batocera dynamic]\nid=RBTBAT\nl4t=1\nboot_path=batocera/\n\n"
            "[lakka dynamic]\nid=RBTLAK\nl4t=1\nboot_path=lakka/\n\n"
            "[lakka legacy]\nid=RBTLAKL\npayload=lakka/boot/coreboot.rom\n\n"
            "[l4t generic dynamic]\nid=RBTL4T\nl4t=1\nboot_path=switchroot/l4t/\n\n"
            "[linux generic dynamic]\nid=RBTLNX\nl4t=1\nboot_path=switchroot/linux/\n";
        if (f_open(&fp, "sd:/config/rebootto/hekate_ipl.ini", FA_CREATE_ALWAYS | FA_WRITE) == FR_OK) { UINT bw; f_write(&fp, ini, strlen(ini), &bw); f_close(&fp); }
    }
}
bool stage_ini() {
    FIL s, d; if (f_open(&s, "sd:/config/rebootto/hekate_ipl.ini", FA_READ) != FR_OK) return false;
    f_mkdir("sd:/bootloader"); f_mkdir("sd:/bootloader/ini");
    if (f_open(&d, "sd:/bootloader/ini/rebootto.ini", FA_CREATE_ALWAYS | FA_WRITE) != FR_OK) { f_close(&s); return false; }
    u8 t[512]; UINT br, bw; while (f_read(&s, t, sizeof(t), &br) == FR_OK && br > 0) f_write(&d, t, br, &bw);
    f_close(&s); f_close(&d); return true;
}
void exec_buf(u8 *buf, u32 sz, const char *id, u32 ex) {
    if (id) { hekate_boot_cfg_t *c = (hekate_boot_cfg_t *)(buf + 0x94); c->boot_cfg = BOOT_CFG_AUTOBOOT_EN | BOOT_CFG_FROM_ID; c->autoboot = 0; c->autoboot_list = 0; c->extra_cfg = ex; memset(c->id, 0, 8); strncpy(c->id, id, 7); }
    sd_end(); display_end(); bpmp_mmu_disable(); bpmp_clk_rate_set(BPMP_CLK_NORMAL); hw_reinit_workaround(false, 0);
    static const u32 stub[] = { 0xE4914004, 0xE4804004, 0xE2522004, 0x1AFFFFFB, 0xE12FFF13 };
    memcpy((void *)0x4003F000, stub, sizeof(stub));
    void (*reloc)(u32, u32, u32, u32) = (void *)0x4003F000;
    reloc(0x40010000, (u32)buf, (sz + 3) & ~3, 0x40010000);
}
bool launch_bin(const char *p, const char *id, u32 ex) {
    FIL fp; if (f_open(&fp, p, FA_READ) != FR_OK) return false;
    u32 sz = f_size(&fp); u8 *b = (u8 *)malloc(sz); if (!b) { f_close(&fp); return false; }
    UINT br; f_read(&fp, b, sz, &br); f_close(&fp); exec_buf(b, sz, id, ex); return true;
}
void ipl_main() {
    hw_init(); h_cfg.t210b01 = hw_get_chip_id() == GP_HIDREV_MAJOR_T210B01; pivot_stack(0x90010000); heap_init(0x90020000);
    display_init(); u32 *fb = display_init_framebuffer_pitch(); display_backlight_pwm_init(); display_backlight_brightness(150, 1000); gfx_init_ctxt(fb, 720, 1280, 720); gfx_con_init();
    const char *opts[] = { "ofw", "semistock", "sysmmc cfw", "emummc cfw", "android", "linux", "reboot to hekate", "reboot to rcm", "power off" };
    const char *sids[] = { "RBTOFW", "RBTSEMI", "RBTSYS" };
    int sel = 0;
    if (!sd_mount()) { gfx_printf("%ksd mount failed!%k\n", 0xFFFF0000, 0xFFFFFFFF); btn_wait(); power_set_state(POWER_OFF_RESET); }
    ensure_rebootto_config();
    while (1) {
        gfx_clear_color(0xFF000000); gfx_con_setpos(40, 40); gfx_printf("%krebootto%k\n\n", 0xFF00FF00, 0xFFFFFFFF);
        for (int i = 0; i < 9; i++) { gfx_con_setpos(40, 100 + i * 36); gfx_printf(i == sel ? "> %k%s%k" : "  %k%s%k", i == sel ? 0xFF00FFFF : 0xFFFFFFFF, opts[i], 0xFFFFFFFF); }
        gfx_con_setpos(40, 460); gfx_printf("vol+/vol- : move   power : select");
        u32 btn = btn_wait();
        if (btn & BTN_VOL_UP) sel = (sel + 8) % 9;
        else if (btn & BTN_VOL_DOWN) sel = (sel + 1) % 9;
        else if (btn & BTN_POWER) {
            if (sel <= 2) { if (stage_ini() && !launch_bin("sd:/bootloader/update.bin", sids[sel], EXTRA_CFG_FORCE_EMUMMC_DIS)) { gfx_con_setpos(40, 510); gfx_printf("%kupdate.bin not found!%k", 0xFFFF0000, 0xFFFFFFFF); btn_wait(); } }
            else if (sel == 3) { if (stage_ini() && !launch_bin("sd:/bootloader/update.bin", "RBTEMU", 0)) { gfx_con_setpos(40, 510); gfx_printf("%kupdate.bin not found!%k", 0xFFFF0000, 0xFFFFFFFF); btn_wait(); } }
            else if (sel == 4) { const char *id = detect_android_id(); if (!id) { gfx_con_setpos(40, 510); gfx_printf("%kno partition!%k", 0xFFFF0000, 0xFFFFFFFF); btn_wait(); } else if (stage_ini() && !launch_bin("sd:/bootloader/update.bin", id, 0)) { gfx_con_setpos(40, 510); gfx_printf("%kupdate.bin not found!%k", 0xFFFF0000, 0xFFFFFFFF); btn_wait(); } }
            else if (sel == 5) { const char *id = detect_linux_id(); if (!id) { gfx_con_setpos(40, 510); gfx_printf("%kno partition!%k", 0xFFFF0000, 0xFFFFFFFF); btn_wait(); } else if (stage_ini() && !launch_bin("sd:/bootloader/update.bin", id, 0)) { gfx_con_setpos(40, 510); gfx_printf("%kupdate.bin not found!%k", 0xFFFF0000, 0xFFFFFFFF); btn_wait(); } }
            else if (sel == 6) { if (!launch_bin("sd:/bootloader/update.bin", NULL, 0)) { gfx_con_setpos(40, 510); gfx_printf("%kupdate.bin not found!%k", 0xFFFF0000, 0xFFFFFFFF); btn_wait(); } }
            else if (sel == 7) { if (is_console_patched()) { gfx_con_setpos(40, 510); gfx_printf("%kfailed to reboot, unit is patched!%k", 0xFFFF0000, 0xFFFFFFFF); btn_wait(); } else { sd_end(); display_end(); power_set_state(REBOOT_RCM); } }
            else if (sel == 8) { sd_end(); display_end(); power_set_state(POWER_OFF_RESET); }
        }
    }
}
