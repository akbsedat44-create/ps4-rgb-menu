#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/SystemService.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#define W 1920
#define H 1080
typedef struct { int magic, mod, hizS, parS, lSayi; uint8_t r[6], g[6], b[6]; } RgbAyar;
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
void Yazi(uint32_t* fb, int x, int y, const char* s, uint32_t col, int sc) {
    if (!fb || !s) return;
    for (int cx = x; *s; cx += 9 * sc, s++) {
        unsigned char c = (unsigned char)*s;
        if (c >= 32 && c < 128) for (int r = 0; r < 8; r++) for (int ci = 0; ci < 8; ci++) if (f8[c - 32][r] & (1 << ci)) Kutu(fb, cx + ci * sc, y + r * sc, sc, sc, col);
    }
}
void Kaydet(RgbAyar* a) { FILE* f = fopen("/data/ds4_rgb.tmp", "wb"); if (f) { fwrite(a, sizeof(RgbAyar), 1, f); fflush(f); fclose(f); rename("/data/ds4_rgb.tmp", "/data/ds4_rgb.cfg"); } }
void Yukle(RgbAyar* a) { FILE* f = fopen("/data/ds4_rgb.cfg", "rb"); if (f) { RgbAyar t; if (fread(&t, sizeof(RgbAyar), 1, f) == 1 && t.magic == 0x52474231) *a = t; fclose(f); } }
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
    OrbisKernelEqueue eq; sceKernelCreateEqueue(&eq, "flip_eq"); sceVideoOutAddFlipEvent(eq, vid, NULL);
    OrbisVideoOutBufferAttribute attr;
    sceVideoOutSetBufferAttribute(&attr, 0x80000000, ORBIS_VIDEO_OUT_TILING_MODE_LINEAR, ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9, W, H, W);
    size_t fbSz = W * H * 4, tot = (fbSz * 2 + 0x1FFFFF) & ~0x1FFFFF; off_t pA = 0; void* mA = NULL;
    sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), tot, 0x200000, 0, &pA);
    sceKernelMapDirectMemory(&mA, tot, 0x33, 0, pA, 0x200000);
    void* fbA[2] = { mA, (uint8_t*)mA + fbSz };
    sceVideoOutRegisterBuffers(vid, 0, fbA, 2, &attr);
    sceSystemServiceHideSplashScreen();

    RgbAyar a = { 0x52474231, 0, 2, 0, 3, {255,0,180,0,255,0}, {0,0,0,255,255,255}, {0,255,255,0,0,255} }; Yukle(&a);
    Renk pal[10] = { {255,0,0},{0,255,0},{0,0,255},{255,255,0},{255,100,0},{180,0,255},{255,20,147},{0,255,255},{255,255,255},{255,180,0} };
    const char* pAd[10] = {"KIRMIZI","YESIL","MAVI","SARI","TURUNCU","MOR","PEMBE","TURKUAZ","BEYAZ","ALTIN"};
    const char* mAd[7] = { "1. GOKKUSAGI AKISI (TAM RGB)", "2. COKLU RENK YUMUSAK GECIS", "3. COKLU RENK RITMIK FLAS", "4. NEFES ALMA EFEKTI", "5. POLIS CAKARI", "6. SABIT TEK RENK", "7. ISIK KAPALI" };
    const char* hAd[5] = {"COK YAVAS", "YAVAS", "NORMAL", "HIZLI", "TURBO"};
    const char* parAd[4] = {"%100", "%75", "%50", "%25"};
    const char* etk[6] = { "EFEKT MODU   :", "GECIS HIZI   :", "PARLAKLIK    :", "RENK PALETI  :", "LISTE ISLEMI :", "AYARLARI KAYDET" };
    float hC[5] = {0.3f, 0.7f, 1.5f, 3.5f, 7.0f}, pO[4] = {1.0f, 0.75f, 0.50f, 0.25f};
    int sat = 0, pSec = 0, cd = 0, bIdx = 0, idx = 0, flas = 0, kBil = 0; float hue = 0, ilr = 0; char txt[128];
    while (1) {
        OrbisSystemServiceStatus st;
        if (sceSystemServiceGetStatus(&st) == 0 && st.eventNum > 0) { OrbisSystemServiceEvent sev; sceSystemServiceReceiveEvent(&sev); if (sev.eventType == ORBIS_SYSTEM_SERVICE_EVENT_ON_EXIT) break; }
        if (padH < 0) { sceUserServiceGetInitialUser(&uid); padH = scePadGetHandle(uid, 0, 0); if (padH < 0) padH = scePadOpen(uid, 0, 0, NULL); }
        OrbisPadData pad; if (cd > 0) cd--; if (kBil > 0) kBil--;
        if (padH >= 0 && scePadReadState(padH, &pad) == 0 && cd == 0) {
            uint32_t b = pad.buttons;
            if (b & 0x0040) { sat = (sat + 1) % 6; cd = 8; } else if (b & 0x0010) { sat = (sat + 5) % 6; cd = 8; }
            else if ((b & 0x0020) || (b & 0x0080)) {
                int y = (b & 0x0020) ? 1 : -1;
                if (sat == 0) a.mod = (a.mod + y + 7) % 7; else if (sat == 1) a.hizS = (a.hizS + y + 5) % 5;
                else if (sat == 2) a.parS = (a.parS + y + 4) % 4; else if (sat == 3) pSec = (pSec + y + 10) % 10;
                cd = 8;
            } else if (b & 0x4000) {
                if (sat == 3 && a.lSayi < 6) { a.r[a.lSayi] = pal[pSec].r; a.g[a.lSayi] = pal[pSec].g; a.b[a.lSayi] = pal[pSec].b; a.lSayi++; }
                else if (sat == 4) { a.r[0] = pal[pSec].r; a.g[0] = pal[pSec].g; a.b[0] = pal[pSec].b; a.lSayi = 1; idx = 0; }
                else if (sat == 5) { Kaydet(&a); kBil = 90; }
                cd = 10;
            }
        }
        float hz = hC[a.hizS % 5]; uint8_t r = 0, g = 0, bl = 0; int lSayi = (a.lSayi >= 1 && a.lSayi <= 6) ? a.lSayi : 1;
        if (a.mod == 0) { HSV(hue, r, g, bl); hue += hz; if (hue >= 360) hue -= 360; }
        else if (a.mod == 1) {
            if (lSayi <= 1) { r = a.r[0]; g = a.g[0]; bl = a.b[0]; }
            else { int nxt = (idx + 1) % lSayi; r = (uint8_t)(a.r[idx] + (a.r[nxt] - a.r[idx]) * ilr); g = (uint8_t)(a.g[idx] + (a.g[nxt] - a.g[idx]) * ilr); bl = (uint8_t)(a.b[idx] + (a.b[nxt] - a.b[idx]) * ilr); ilr += 0.015f * hz; if (ilr >= 1.0f) { ilr = 0; idx = nxt; } }
        } else if (a.mod == 2) { flas++; int es = (int)(30.0f / hz); if (es < 3) es = 3; if (flas >= es) { flas = 0; idx = (idx + 1) % lSayi; } r = a.r[idx]; g = a.g[idx]; bl = a.b[idx]; }
        else if (a.mod == 3) { float nf = (sinf(hue * 0.05f) + 1.0f) * 0.5f; r = (uint8_t)(a.r[0] * nf); g = (uint8_t)(a.g[0] * nf); bl = (uint8_t)(a.b[0] * nf); hue += hz; }
        else if (a.mod == 4) { flas++; int es = (int)(12.0f / hz); if (es < 2) es = 2; if ((flas / es) % 2 == 0) r = 255; else bl = 255; }
        else if (a.mod == 5) { r = a.r[0]; g = a.g[0]; bl = a.b[0]; }

        float p = pO[a.parS % 4]; uint8_t pr = (uint8_t)(r * p), pg = (uint8_t)(g * p), pb = (uint8_t)(bl * p);
        uint32_t* fb = (uint32_t*)fbA[bIdx];
        if (fb) {
            Kutu(fb, 0, 0, W, H, 0xFF12141D); Kutu(fb, 260, 120, 1400, 840, 0xFF1E2230);
            Kutu(fb, 260, 120, 1400, 32, 0xFF000000 | (pr << 16) | (pg << 8) | pb);
            Yazi(fb, 340, 185, "DS4 RGB KONTROL MERKEZI", 0xFFFFFFFF, 5);
            Yazi(fb, 340, 245, "YUKARI/ASAGI: SEC | SAG/SOL: DEGISTIR | X: ONAYLA", 0xFF8899BB, 2);
            for (int i = 0; i < 6; i++) {
                int yP = 320 + i * 95; if (sat == i) Kutu(fb, 310, yP - 15, 1300, 70, 0xFF2D354C);
                Yazi(fb, 340, yP, etk[i], (sat == i) ? 0xFF00E5FF : 0xFFCCCCCC, 3);
                if (i == 0) Yazi(fb, 760, yP, mAd[a.mod % 7], 0xFFFFFFFF, 3);
                else if (i == 1) Yazi(fb, 760, yP, hAd[a.hizS % 5], 0xFFFFFFFF, 3);
                else if (i == 2) Yazi(fb, 760, yP, parAd[a.parS % 4], 0xFFFFFFFF, 3);
                else if (i == 3) { snprintf(txt, 128, "< %s > (X: LISTEYE EKLE)", pAd[pSec % 10]); Yazi(fb, 760, yP, txt, 0xFFFFFFFF, 3); }
                else if (i == 4) { snprintf(txt, 128, "LISTEDE %d/6 RENK VAR (X: SIFIRLA)", lSayi); Yazi(fb, 760, yP, txt, 0xFFFFCC00, 3); }
                else Yazi(fb, 760, yP, kBil > 0 ? "AYARLAR BASARIYLA KAYDEDILDI!" : "[X TUSUNA BASIP KALICI KAYDET]", 0xFF00FF88, 3);
            }
            Yazi(fb, 340, 895, "SECILI RENK SIRASI:", 0xFFAAAAAA, 2);
            for (int k = 0; k < lSayi; k++) Kutu(fb, 760 + k * 90, 885, 70, 40, 0xFF000000 | (a.r[k] << 16) | (a.g[k] << 8) | a.b[k]);
        }
        sceVideoOutSubmitFlip(vid, bIdx, ORBIS_VIDEO_OUT_FLIP_VSYNC, 0);
        OrbisKernelEvent ev; int outNum = 0; sceKernelWaitEqueue(eq, &ev, 1, &outNum, NULL); bIdx = (bIdx + 1) % 2;
    }
    sceVideoOutUnregisterBuffers(vid, 0); sceKernelReleaseDirectMemory(pA, tot); return 0;
}
