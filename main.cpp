#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#define W 1920
#define H 1080
typedef struct { int magic, mod, hiz, parS, lSayi; uint8_t r[6], g[6], b[6]; } RgbAyar;
typedef struct { uint8_t r, g, b; } Renk;

const uint8_t f8[96][8] = {
{0,0,0,0,0,0,0,0},{24,60,60,24,24,0,24,0},{54,54,0,0,0,0,0,0},{54,54,127,54,127,54,54,0},
{12,62,3,30,48,31,12,0},{0,99,51,24,12,102,99,0},{28,54,28,110,59,51,110,0},{6,6,3,0,0,0,0,0},
{24,12,6,6,6,12,24,0},{6,12,24,24,24,12,6,0},{0,102,60,255,60,102,0,0},{0,12,12,63,12,12,0,0},
{0,0,0,0,0,12,12,6},{0,0,0,63,0,0,0,0},{0,0,0,0,0,12,12,0},{96,48,24,12,6,3,1,0},
{62,99,115,123,111,103,62,0},{12,14,12,12,12,12,63,0},{30,51,48,28,6,51,63,0},{30,51,48,28,48,51,30,0},
{56,60,54,51,127,48,120,0},{63,3,31,48,48,51,30,0},{28,6,3,31,51,51,30,0},{63,51,48,24,12,12,12,0},
{30,51,51,30,51,51,30,0},{30,51,51,62,48,24,14,0},{0,12,12,0,0,12,12,0},{0,12,12,0,0,12,12,6},
{24,12,6,3,6,12,24,0},{0,0,63,0,0,63,0,0},{6,12,24,48,24,12,6,0},{30,51,48,24,12,0,12,0},
{62,99,123,123,123,3,30,0},{12,30,51,51,63,51,51,0},{63,102,102,62,102,102,63,0},{60,102,3,3,3,102,60,0},
{31,54,102,102,102,54,31,0},{127,70,22,30,22,70,127,0},{127,70,22,30,22,6,15,0},{60,102,3,3,115,102,124,0},
{51,51,51,63,51,51,51,0},{30,12,12,12,12,12,30,0},{120,48,48,48,51,51,30,0},{103,102,54,30,54,102,103,0},
{15,6,6,6,70,102,127,0},{99,119,127,127,107,99,99,0},{99,103,111,123,115,99,99,0},{28,54,99,99,99,54,28,0},
{63,102,102,62,6,6,15,0},{30,51,51,51,59,30,56,0},{63,102,102,62,54,102,103,0},{30,51,7,14,56,51,30,0},
{63,45,12,12,12,12,30,0},{51,51,51,51,51,51,63,0},{51,51,51,51,51,30,12,0},{99,99,99,107,127,119,99,0},
{99,99,54,28,28,54,99,0},{51,51,51,30,12,12,30,0},{127,97,49,24,76,70,127,0},{30,6,6,6,6,6,30,0},
{3,6,12,24,48,96,64,0},{30,24,24,24,24,24,30,0},{8,28,54,99,0,0,0,0},{0,0,0,0,0,0,0,255},
{12,12,24,0,0,0,0,0},{0,0,30,48,62,51,110,0},{7,6,6,62,102,102,59,0},{0,0,30,51,3,51,30,0},
{56,48,48,62,51,51,110,0},{0,0,30,51,63,3,30,0},{28,54,6,15,6,6,15,0},{0,0,110,51,51,62,48,31},
{7,6,54,110,102,102,103,0},{12,0,14,12,12,12,30,0},{48,0,48,48,48,51,51,30},{7,6,102,54,30,54,103,0},
{14,12,12,12,12,12,30,0},{0,0,51,127,127,107,99,0},{0,0,31,51,51,51,51,0},{0,0,30,51,51,51,30,0},
{0,0,59,102,102,62,6,15},{0,0,110,51,51,62,48,120},{0,0,59,110,102,6,15,0},{0,0,62,3,30,48,31,0},
{8,12,62,12,12,44,24,0},{0,0,51,51,51,51,110,0},{0,0,0,51,51,30,12,0},{0,0,0,99,107,127,54,0},
{0,0,0,99,54,28,54,99},{0,0,0,51,51,62,48,31},{0,0,0,63,25,12,38,63},{56,12,12,7,12,12,56,0},
{24,24,24,0,24,24,24,0},{7,12,12,56,12,12,7,0},{110,59,0,0,0,0,0,0},{0,0,0,0,0,0,0,0}
};
void Kutu(uint32_t* fb, int x, int y, int w, int h, uint32_t col) {
    if (!fb) return;
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; }
    if (x + w > W) w = W - x; if (y + h > H) h = H - y;
    for (int j = y; j < y + h; j++) { uint32_t* r = fb + j * W + x; for (int i = 0; i < w; i++) r[i] = col; }
}
void Cerceve(uint32_t* fb, int x, int y, int w, int h, int t, uint32_t col) {
    Kutu(fb, x, y, w, t, col); Kutu(fb, x, y + h - t, w, t, col);
    Kutu(fb, x, y, t, h, col); Kutu(fb, x + w - t, y, t, h, col);
}
void Yazi(uint32_t* fb, int x, int y, const char* s, uint32_t col, int sc) {
    if (!fb || !s) return;
    for (int cx = x; *s; cx += 9 * sc, s++) {
        unsigned char c = (unsigned char)*s;
        if (c >= 32 && c < 128) for (int r = 0; r < 8; r++) for (int ci = 0; ci < 8; ci++) if (f8[c - 32][r] & (1 << ci)) Kutu(fb, cx + ci * sc, y + r * sc, sc, sc, col);
    }
}
void Kaydet(RgbAyar* a) { FILE* f = fopen("/data/ds4_rgb.tmp", "wb"); if (f) { fwrite(a, sizeof(RgbAyar), 1, f); fflush(f); fclose(f); rename("/data/ds4_rgb.tmp", "/data/ds4_rgb.cfg"); } }
void Yukle(RgbAyar* a) { FILE* f = fopen("/data/ds4_rgb.cfg", "rb"); if (f) { RgbAyar t; if (fread(&t, sizeof(RgbAyar), 1, f) == 1 && t.magic == 0x52474232) *a = t; fclose(f); } }
void HSV(float h, uint8_t &r, uint8_t &g, uint8_t &b) {
    float x = 1.0f - fabsf(fmodf(h / 60.0f, 2.0f) - 1.0f), r1 = 0, g1 = 0, b1 = 0;
    if (h < 60) { r1 = 1; g1 = x; } else if (h < 120) { r1 = x; g1 = 1; } else if (h < 180) { g1 = 1; b1 = x; }
    else if (h < 240) { g1 = x; b1 = 1; } else if (h < 300) { r1 = x; b1 = 1; } else { r1 = 1; b1 = x; }
    r = (uint8_t)(r1 * 255); g = (uint8_t)(g1 * 255); b = (uint8_t)(b1 * 255);
}

int main() {
    sceUserServiceInitialize(NULL); scePadInit();
    int uid = 0; sceUserServiceGetInitialUser(&uid);
    int padH = scePadGetHandle(uid, 0, 0); if (padH < 0) padH = scePadOpen(uid, 0, 0, NULL);
    int vid = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, NULL);
    sceVideoOutSetFlipRate(vid, 0);
    OrbisKernelEqueue eq; sceKernelCreateEqueue(&eq, "flip_eq"); sceVideoOutAddFlipEvent(eq, vid, NULL);
    OrbisVideoOutBufferAttribute attr;
    sceVideoOutSetBufferAttribute(&attr, 0x80000000, ORBIS_VIDEO_OUT_TILING_MODE_LINEAR, ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9, W, H, W);
    size_t fbSz = W * H * 4, tot = (fbSz * 2 + 0x1FFFFF) & ~0x1FFFFF; off_t pA = 0; void* mA = NULL;
    sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), tot, 0x200000, 0, &pA);
    sceKernelMapDirectMemory(&mA, tot, 0x33, 0, pA, 0x200000);
    void* fbA[2] = { mA, (uint8_t*)mA + fbSz };
    memset(mA, 0x15, tot);
    sceVideoOutRegisterBuffers(vid, 0, fbA, 2, &attr);

    RgbAyar a = { 0x52474232, 0, 150, 0, 3, {255,0,180,0,255,0}, {0,0,0,255,255,255}, {0,255,255,0,0,255} }; Yukle(&a);
    Renk pal[12] = { {255,0,0},{0,255,0},{0,0,255},{255,255,0},{255,100,0},{180,0,255},{255,20,147},{0,255,255},{255,255,255},{255,180,0},{0,255,128},{120,0,255} };
    const char* pAd[12] = {"KIRMIZI","YESIL","MAVI","SARI","TURUNCU","MOR","PEMBE","TURKUAZ","BEYAZ","ALTIN","NEON YESIL","GECE MORU"};
    const char* mAd[10] = { "1. GOKKUSAGI AKISI", "2. COKLU YUMUSAK GECIS", "3. COKLU RITMIK FLAS", "4. NEFES ALMA EFEKTI", "5. POLIS CAKARI", "6. AMBULANS CAKARI", "7. ATES / LAV EFEKTI", "8. OKYANUS DALGASI", "9. SABIT TEK RENK", "10. ISIK KAPALI" };
    const char* parAd[4] = {"%100", "%75", "%50", "%25"};
    const char* sekme[8] = { "Ara", "Oyunlar", "Favoriler", "Indirmeler", "External", "Duyurular", "RGB LED", "Ayarlar" };
    const char* etk[6] = { "Efekt Modu", "Gecis Hizi (1 - 1000)", "Parlaklik Seviyesi", "Renk Paleti Secimi", "Coklu Renk Listesi", "Ayarlari Kalici Kaydet" };
    float pO[4] = {1.0f, 0.75f, 0.50f, 0.25f};
    int sek = 6, sat = 0, pSec = 0, cd = 0, bIdx = 0, idx = 0, flas = 0, kBil = 0, cpuT = 70; float hue = 0, ilr = 0; char txt[128];
    while (1) {
        sceKernelGetCpuTemperature(&cpuT);
        if (padH < 0) { sceUserServiceGetInitialUser(&uid); padH = scePadGetHandle(uid, 0, 0); if (padH < 0) padH = scePadOpen(uid, 0, 0, NULL); }
        OrbisPadData pad; if (cd > 0) cd--; if (kBil > 0) kBil--;
        if (padH >= 0 && scePadReadState(padH, &pad) == 0 && cd == 0) {
            uint32_t b = pad.buttons;
            if (b & 0x2000) break;
            if (b & 0x0400) { sek = (sek + 7) % 8; cd = 9; } // L1 ile sol sekme
            else if (b & 0x0800) { sek = (sek + 1) % 8; cd = 9; } // R1 ile sag sekme
            else if (sek == 6) {
                if (b & 0x0040) { sat = (sat + 1) % 6; cd = 7; } else if (b & 0x0010) { sat = (sat + 5) % 6; cd = 7; }
                else if ((b & 0x0020) || (b & 0x0080) || (b & 0x0100) || (b & 0x0200)) {
                    int y = ((b & 0x0020) || (b & 0x0200)) ? 1 : -1;
                    int adim = ((b & 0x0100) || (b & 0x0200)) ? 50 : 1; // R2/L2 ile 50'ser hiz artisi
                    if (sat == 0) a.mod = (a.mod + y + 10) % 10;
                    else if (sat == 1) { a.hiz += y * adim; if (a.hiz < 1) a.hiz = 1; if (a.hiz > 1000) a.hiz = 1000; }
                    else if (sat == 2) a.parS = (a.parS + y + 4) % 4;
                    else if (sat == 3) pSec = (pSec + y + 12) % 12;
                    cd = (sat == 1) ? 2 : 7;
                } else if (b & 0x4000) {
                    if (sat == 3 && a.lSayi < 6) { a.r[a.lSayi] = pal[pSec].r; a.g[a.lSayi] = pal[pSec].g; a.b[a.lSayi] = pal[pSec].b; a.lSayi++; }
                    else if (sat == 4) { a.r[0] = pal[pSec].r; a.g[0] = pal[pSec].g; a.b[0] = pal[pSec].b; a.lSayi = 1; idx = 0; }
                    else if (sat == 5) { Kaydet(&a); kBil = 90; }
                    cd = 10;
                }
            }
        }
        float hz = (float)a.hiz / 40.0f; uint8_t r = 0, g = 0, bl = 0; int lSayi = (a.lSayi >= 1 && a.lSayi <= 6) ? a.lSayi : 1;
        if (a.mod == 0) { HSV(hue, r, g, bl); hue += hz; if (hue >= 360) hue -= 360; }
        else if (a.mod == 1) {
            if (lSayi <= 1) { r = a.r[0]; g = a.g[0]; bl = a.b[0]; }
            else { int nxt = (idx + 1) % lSayi; r = (uint8_t)(a.r[idx] + (a.r[nxt] - a.r[idx]) * ilr); g = (uint8_t)(a.g[idx] + (a.g[nxt] - a.g[idx]) * ilr); bl = (uint8_t)(a.b[idx] + (a.b[nxt] - a.b[idx]) * ilr); ilr += 0.015f * hz; if (ilr >= 1.0f) { ilr = 0; idx = nxt; } }
        } else if (a.mod == 2) { flas++; int es = (int)(30.0f / hz); if (es < 1) es = 1; if (flas >= es) { flas = 0; idx = (idx + 1) % lSayi; } r = a.r[idx]; g = a.g[idx]; bl = a.b[idx]; }
        else if (a.mod == 3) { float nf = (sinf(hue * 0.05f) + 1.0f) * 0.5f; r = (uint8_t)(a.r[0] * nf); g = (uint8_t)(a.g[0] * nf); bl = (uint8_t)(a.b[0] * nf); hue += hz; }
        else if (a.mod == 4) { flas++; int es = (int)(12.0f / hz); if (es < 1) es = 1; if ((flas / es) % 2 == 0) r = 255; else bl = 255; }
        else if (a.mod == 5) { flas++; int es = (int)(12.0f / hz); if (es < 1) es = 1; if ((flas / es) % 2 == 0) { r = 255; g = 120; } else { r = 255; g = 255; bl = 255; } }
        else if (a.mod == 6) { float nf = (sinf(hue * 0.08f) + 1.0f) * 0.5f; r = 255; g = (uint8_t)(80 * nf); hue += hz; }
        else if (a.mod == 7) { float nf = (sinf(hue * 0.06f) + 1.0f) * 0.5f; g = (uint8_t)(180 * nf); bl = 255; hue += hz; }
        else if (a.mod == 8) { r = a.r[0]; g = a.g[0]; bl = a.b[0]; }

        float p = pO[a.parS % 4]; uint8_t pr = (uint8_t)(r * p), pg = (uint8_t)(g * p), pb = (uint8_t)(bl * p);
        uint32_t* fb = (uint32_t*)fbA[bIdx];
        if (fb) {
            Kutu(fb, 0, 0, W, H, 0xFF0A1F22); // PHStore Zümrüt Arka Plan
            snprintf(txt, 128, "CPU Temp: %d C", cpuT); Yazi(fb, 60, 20, txt, 0xFFFFFFFF, 2);
            Kutu(fb, 60, 52, 1800, 68, 0xFF112D32); Cerceve(fb, 60, 52, 1800, 68, 2, 0xFF1E4D54);
            Yazi(fb, 85, 74, "PHStore", 0xFF00E5FF, 3);
            int sx = 310;
            for (int s = 0; s < 8; s++) {
                int sw = (int)strlen(sekme[s]) * 18 + 34;
                if (sek == s) { Kutu(fb, sx, 60, sw, 52, 0xFF1A434A); Cerceve(fb, sx, 60, sw, 52, 3, 0xFFFFFFFF); }
                Yazi(fb, sx + 16, 78, sekme[s], (sek == s) ? 0xFFFFFFFF : 0xFFA5C8CC, 2);
                sx += sw + 14;
            }
            if (sek != 6) {
                Yazi(fb, 70, 150, sekme[sek], 0xFFFFFFFF, 4);
                Kutu(fb, 70, 210, 1780, 120, 0xFF112D32); Cerceve(fb, 70, 210, 1780, 120, 2, 0xFF1E4D54);
                Yazi(fb, 100, 255, "Bu bolum daha sonra eklenecek. L1 / R1 ile RGB LED sekmesine gecebilirsiniz.", 0xFFA5C8CC, 2);
            } else {
                Yazi(fb, 70, 145, "RGB LED Ayarlari", 0xFFFFFFFF, 4);
                Kutu(fb, 70, 195, 1780, 26, 0xFF000000 | (pr << 16) | (pg << 8) | pb); // Canli LED Seridi
                for (int i = 0; i < 6; i++) {
                    int yP = 240 + i * 118;
                    Kutu(fb, 70, yP, 1780, 102, (sat == i) ? 0xFF163A40 : 0xFF112D32);
                    Cerceve(fb, 70, yP, 1780, 102, (sat == i) ? 3 : 2, (sat == i) ? 0xFFFFFFFF : 0xFF1E4D54);
                    Yazi(fb, 100, yP + 20, etk[i], 0xFFFFFFFF, 2);
                    if (i == 0) { snprintf(txt, 128, "< %s > (Sag/Sol ile degistir)", mAd[a.mod % 10]); Yazi(fb, 100, yP + 55, txt, 0xFF00E5FF, 2); }
                    else if (i == 1) { snprintf(txt, 128, "< %d / 1000 > (Sag/Sol: +1/-1 | R2/L2: +50/-50)", a.hiz); Yazi(fb, 100, yP + 55, txt, 0xFF00FF88, 2); }
                    else if (i == 2) { snprintf(txt, 128, "< %s >", parAd[a.parS % 4]); Yazi(fb, 100, yP + 55, txt, 0xFF00E5FF, 2); }
                    else if (i == 3) { snprintf(txt, 128, "< %s > (X tusuna basarak listeye ekle)", pAd[pSec % 12]); Yazi(fb, 100, yP + 55, txt, 0xFF00E5FF, 2); }
                    else if (i == 4) { snprintf(txt, 128, "Secili %d/6 renk var (X tusuna basarak listeyi sifirla)", lSayi); Yazi(fb, 100, yP + 55, txt, 0xFFFFCC00, 2); }
                    else Yazi(fb, 100, yP + 55, kBil > 0 ? "Ayarlar kaydedildi! Oyunlarda arka planda aktif!" : "X tusuna basip ayarlari kalici olarak kaydet", 0xFF00FF88, 2);
                }
                for (int k = 0; k < lSayi; k++) Kutu(fb, 1300 + k * 85, 735, 65, 50, 0xFF000000 | (a.r[k] << 16) | (a.g[k] << 8) | a.b[k]);
            }
            Yazi(fb, 60, 1035, "FPS: 60.00 | PHSTORE PS4", 0xFFA5C8CC, 2);
            Yazi(fb, 1180, 1035, "[X] Sec   [O] Geri   [L1 / R1] Bolumler", 0xFFFFFFFF, 2);
        }
        sceVideoOutSubmitFlip(vid, bIdx, ORBIS_VIDEO_OUT_FLIP_VSYNC, 0);
        OrbisKernelEvent ev; int outNum = 0; sceKernelWaitEqueue(eq, &ev, 1, &outNum, NULL); bIdx = (bIdx + 1) % 2;
    }
    sceVideoOutUnregisterBuffers(vid, 0); sceKernelReleaseDirectMemory(pA, tot); return 0;
}
