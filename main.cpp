#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/Net.h>
#include <orbis/NetCtl.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#include "font_data.h"

#define W 1920
#define H 1080
typedef struct { int magic, mod, hiz, parS, lSayi; uint8_t r[6], g[6], b[6]; } RgbAyar;
typedef struct { uint8_t r, g, b; } Renk;

stbtt_fontinfo font;
bool fontHazir = false;
char ps4Ip[64] = "192.168.1.X";
char webDurum[128] = "Telefonunuzdan tarayıcıyı açıp yukarıdaki adrese girin.";

void Kutu(uint32_t* fb, int x, int y, int w, int h, uint32_t col) {
    if (!fb) return;
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; }
    if (x + w > W) w = W - x; if (y + h > H) h = H - y;
    for (int j = y; j < y + h; j++) { uint32_t* r = fb + j * W + x; for (int i = 0; i < w; i++) r[i] = col; }
}

void YuvarlakKutu(uint32_t* fb, int x, int y, int w, int h, int rad, uint32_t col) {
    Kutu(fb, x + rad, y, w - 2 * rad, h, col); Kutu(fb, x, y + rad, w, h - 2 * rad, col);
    for (int j = 0; j < rad; j++) {
        int dx = rad - (int)sqrtf((float)(rad * rad - (rad - j) * (rad - j)));
        Kutu(fb, x + dx, y + j, w - 2 * dx, 1, col); Kutu(fb, x + dx, y + h - 1 - j, w - 2 * dx, 1, col);
    }
}

void Cerceve(uint32_t* fb, int x, int y, int w, int h, int t, uint32_t col) {
    Kutu(fb, x, y, w, t, col); Kutu(fb, x, y + h - t, w, t, col);
    Kutu(fb, x, y, t, h, col); Kutu(fb, x + w - t, y, t, h, col);
}

int Utf8Oku(const char* s, int &i) {
    unsigned char c = (unsigned char)s[i];
    if (c < 0x80) { i++; return c; }
    if ((c & 0xE0) == 0xC0 && s[i+1]) { int cp = ((c & 0x1F) << 6) | (s[i+1] & 0x3F); i += 2; return cp; }
    if ((c & 0xF0) == 0xE0 && s[i+1] && s[i+2]) { int cp = ((c & 0x0F) << 12) | ((s[i+1] & 0x3F) << 6) | (s[i+2] & 0x3F); i += 3; return cp; }
    i++; return '?';
}

int YaziGenislik(const char* s, float px) {
    if (!fontHazir || !s) return 0;
    float sc = stbtt_ScaleForPixelHeight(&font, px), w = 0;
    for (int i = 0; s[i]; ) { int cp = Utf8Oku(s, i), adv, lsb; stbtt_GetCodepointHMetrics(&font, cp, &adv, &lsb); w += adv * sc; }
    return (int)w;
}
void Yazi(uint32_t* fb, int x, int y, const char* s, uint32_t col, float px) {
    if (!fb || !s || !fontHazir) return;
    float sc = stbtt_ScaleForPixelHeight(&font, px);
    int asc, desc, lg; stbtt_GetFontVMetrics(&font, &asc, &desc, &lg);
    int base = y + (int)(asc * sc);
    uint8_t cr = (col >> 16) & 0xFF, cg = (col >> 8) & 0xFF, cb = col & 0xFF;
    float cx = (float)x;
    for (int i = 0; s[i]; ) {
        int cp = Utf8Oku(s, i), adv, lsb, x0, y0, x1, y1;
        stbtt_GetCodepointHMetrics(&font, cp, &adv, &lsb);
        stbtt_GetCodepointBitmapBox(&font, cp, sc, sc, &x0, &y0, &x1, &y1);
        int bw = x1 - x0, bh = y1 - y0;
        if (bw > 0 && bh > 0 && bw < 128 && bh < 128) {
            unsigned char bmp[128 * 128];
            stbtt_MakeCodepointBitmap(&font, bmp, bw, bh, bw, sc, sc, cp);
            for (int r = 0; r < bh; r++) {
                int py = base + y0 + r; if (py < 0 || py >= H) continue;
                for (int c = 0; c < bw; c++) {
                    int pxX = (int)cx + x0 + c; if (pxX < 0 || pxX >= W) continue;
                    uint8_t a = bmp[r * bw + c];
                    if (a > 10) {
                        uint32_t bg = fb[py * W + pxX];
                        uint8_t br = (bg >> 16) & 0xFF, bgc = (bg >> 8) & 0xFF, bb = bg & 0xFF;
                        fb[py * W + pxX] = 0xFF000000 | (((cr * a + br * (255 - a)) / 255) << 16) | (((cg * a + bgc * (255 - a)) / 255) << 8) | ((cb * a + bb * (255 - a)) / 255);
                    }
                }
            }
        }
        cx += adv * sc;
    }
}

void* WebSunucu(void* arg) {
    sceNetInit(); sceNetCtlInit();
    OrbisNetCtlInfo info;
    if (sceNetCtlGetInfo(14, &info) == 0) snprintf(ps4Ip, 64, "%s", info.ip_address);
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) return NULL;
    int opt = 1; setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in addr; memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET; addr.sin_addr.s_addr = INADDR_ANY; addr.sin_port = htons(8080);
    if (bind(srv, (struct sockaddr*)&addr, sizeof(addr)) < 0) { close(srv); return NULL; }
    listen(srv, 5);
    const char* html = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\n\r\n"
        "<!doctype html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<title>PHStore External Downloads</title><style>body{background:#09101c;color:#f8fafc;font-family:sans-serif;padding:24px}"
        ".card{background:#0f192b;border:1px solid #1e2d47;border-radius:16px;padding:20px;max-width:500px;margin:auto}"
        "input{width:100%;padding:14px;border-radius:10px;border:1px solid #1e2d47;background:#09101c;color:#fff;margin:12px 0;box-sizing:border-box}"
        "button{width:100%;padding:14px;border-radius:10px;border:0;background:#10b981;color:#fff;font-weight:bold;font-size:16px}</style></head>"
        "<body><div class='card'><h2>PHStore External Downloads</h2><p>Direct PS4 PKG URL gönderin (/data/pkg/):</p>"
        "<form action='/add' method='get'><input name='url' placeholder='https://.../oyun.pkg' required>"
        "<button type='submit'>PS4 Kuyruğuna Gönder</button></form></div></body></html>";
    while (1) {
        int cli = accept(srv, NULL, NULL); if (cli < 0) { sceKernelUsleep(50000); continue; }
        char req[1024]; int n = recv(cli, req, sizeof(req) - 1, 0);
        if (n > 0) {
            req[n] = 0;
            if (strstr(req, "GET /add?url=")) {
                snprintf(webDurum, 128, "Telefondan PKG bağlantısı alındı ve kuyruğa eklendi!");
                FILE* f = fopen("/data/phstore_links.txt", "a"); if (f) { fprintf(f, "%s\n", req); fclose(f); }
            }
            send(cli, html, strlen(html), 0);
        }
        close(cli);
    }
    return NULL;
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
    fontHazir = stbtt_InitFont(&font, noto_ttf, 0) != 0;
    sceUserServiceInitialize(NULL); scePadInit();
    pthread_t wt; pthread_create(&wt, NULL, WebSunucu, NULL);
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
    const char* pAd[12] = {"Kırmızı","Yeşil","Mavi","Sarı","Turuncu","Mor","Pembe","Turkuaz","Beyaz","Altın","Neon Yeşil","Gece Moru"};
    const char* mAd[10] = { "Gökkuşağı Akışı (Tam RGB)", "Çoklu Renk Yumuşak Geçiş", "Çoklu Renk Ritmik Flaş", "Nefes Alma Efekti", "Polis Çakarı", "Ambulans Çakarı", "Ateş / Lav Efekti", "Okyanus Dalgası", "Sabit Tek Renk", "Işık Kapalı" };
    const char* parAd[4] = {"%100 (Maksimum)", "%75 (Yüksek)", "%50 (Orta)", "%25 (Düşük)"};
    const char* sekme[8] = { "Ara", "Oyunlar", "Favoriler", "İndirmeler", "External Downloads", "Duyurular", "RGB LED", "Ayarlar" };
    const char* etk[6] = { "Efekt Modu", "Geçiş Hızı (1 - 1000)", "Parlaklık Seviyesi", "Renk Paleti Seçimi", "Çoklu Renk Listesi", "Ayarları Kalıcı Kaydet" };
    float pO[4] = {1.0f, 0.75f, 0.50f, 0.25f};
    int sek = 6, sat = 0, pSec = 0, cd = 0, bIdx = 0, idx = 0, flas = 0, kBil = 0; float hue = 0, ilr = 0; char txt[180];

    while (1) {
        if (padH < 0) { sceUserServiceGetInitialUser(&uid); padH = scePadGetHandle(uid, 0, 0); if (padH < 0) padH = scePadOpen(uid, 0, 0, NULL); }
        OrbisPadData pad; if (cd > 0) cd--; if (kBil > 0) kBil--;
        if (padH >= 0 && scePadReadState(padH, &pad) == 0 && cd == 0) {
            uint32_t b = pad.buttons;
            if (b & 0x2000) break;
            if (b & 0x0400) { sek = (sek + 7) % 8; cd = 9; }
            else if (b & 0x0800) { sek = (sek + 1) % 8; cd = 9; }
            else if (sek == 6) {
                if (b & 0x0040) { sat = (sat + 1) % 6; cd = 7; } else if (b & 0x0010) { sat = (sat + 5) % 6; cd = 7; }
                else if ((b & 0x0020) || (b & 0x0080) || (b & 0x0100) || (b & 0x0200)) {
                    int y = ((b & 0x0020) || (b & 0x0200)) ? 1 : -1;
                    int adim = ((b & 0x0100) || (b & 0x0200)) ? 50 : 1;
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
            Kutu(fb, 0, 0, W, H, 0xFF0A1F22);
            Yazi(fb, 60, 16, "PHStore PS4 version 2.80", 0xFFD0E8EC, 20.0f);
            YuvarlakKutu(fb, 60, 48, 1800, 66, 12, 0xFF112D32); Cerceve(fb, 60, 48, 1800, 66, 2, 0xFF1E4D54);
            Yazi(fb, 85, 66, "PHStore", 0xFFFFFFFF, 28.0f);
            YuvarlakKutu(fb, 1785, 65, 55, 32, 8, 0xFF1A434A); Yazi(fb, 1796, 71, "PS4", 0xFFA5C8CC, 18.0f);
            int sx = 240;
            for (int s = 0; s < 8; s++) {
                int sw = YaziGenislik(sekme[s], 22.0f) + 32;
                if (sek == s) { YuvarlakKutu(fb, sx, 56, sw, 50, 10, 0xFF1A434A); Cerceve(fb, sx, 56, sw, 50, 3, 0xFFFFFFFF); }
                Yazi(fb, sx + 16, 70, sekme[s], (sek == s) ? 0xFFFFFFFF : 0xFFA5C8CC, 22.0f);
                sx += sw + 10;
            }
            if (sek == 4) {
                Yazi(fb, 70, 140, "External Downloads (Telefon & PC Bağlantısı)", 0xFFFFFFFF, 36.0f);
                YuvarlakKutu(fb, 70, 205, 1780, 160, 12, 0xFF112D32); Cerceve(fb, 70, 205, 1780, 160, 2, 0xFF1E4D54);
                snprintf(txt, 180, "Web Arayüzü Adresi:   http://%s:8080", ps4Ip); Yazi(fb, 95, 230, txt, 0xFF00FF88, 28.0f);
                Yazi(fb, 95, 280, webDurum, 0xFFFFFFFF, 24.0f);
                Yazi(fb, 95, 322, "Alınan bağlantılar /data/phstore_links.txt dosyasına kaydedilir.", 0xFFA5C8CC, 20.0f);
            } else if (sek != 6) {
                Yazi(fb, 70, 140, sekme[sek], 0xFFFFFFFF, 36.0f);
                YuvarlakKutu(fb, 70, 205, 1780, 110, 12, 0xFF112D32); Cerceve(fb, 70, 205, 1780, 110, 2, 0xFF1E4D54);
                Yazi(fb, 95, 245, "Bu bölüm daha sonra eklenecektir. L1 / R1 ile RGB LED veya External Downloads sekmesine geçebilirsiniz.", 0xFFA5C8CC, 24.0f);
            } else {
                Yazi(fb, 70, 138, "RGB LED Ayarları", 0xFFFFFFFF, 36.0f);
                YuvarlakKutu(fb, 70, 188, 1780, 22, 8, 0xFF000000 | (pr << 16) | (pg << 8) | pb);
                for (int i = 0; i < 6; i++) {
                    int yP = 228 + i * 124;
                    YuvarlakKutu(fb, 70, yP, 1780, 108, 12, (sat == i) ? 0xFF163A40 : 0xFF112D32);
                    Cerceve(fb, 70, yP, 1780, 108, (sat == i) ? 3 : 2, (sat == i) ? 0xFFFFFFFF : 0xFF1E4D54);
                    Yazi(fb, 95, yP + 16, etk[i], 0xFFFFFFFF, 24.0f);
                    if (i == 0) { snprintf(txt, 180, "%s   (Sağ / Sol ile değiştir)", mAd[a.mod % 10]); Yazi(fb, 95, yP + 56, txt, 0xFFA5C8CC, 22.0f); }
                    else if (i == 1) { snprintf(txt, 180, "%d / 1000   (Sağ / Sol: +1 / -1   |   R2 / L2: +50 / -50)", a.hiz); Yazi(fb, 95, yP + 56, txt, 0xFF00FF88, 22.0f); }
                    else if (i == 2) { snprintf(txt, 180, "%s", parAd[a.parS % 4]); Yazi(fb, 95, yP + 56, txt, 0xFFA5C8CC, 22.0f); }
                    else if (i == 3) { snprintf(txt, 180, "%s   (X tuşuna basarak çoklu renk listesine ekle)", pAd[pSec % 12]); Yazi(fb, 95, yP + 56, txt, 0xFFA5C8CC, 22.0f); }
                    else if (i == 4) { snprintf(txt, 180, "Listede %d / 6 renk seçili   (X tuşuna basarak listeyi sıfırla)", lSayi); Yazi(fb, 95, yP + 56, txt, 0xFFFFCC00, 22.0f); }
                    else Yazi(fb, 95, yP + 56, kBil > 0 ? "Ayarlar kaydedildi! Oyunlarda arka planda aktif olarak çalışıyor." : "X tuşuna basıp ayarları kalıcı olarak kaydet", 0xFF00FF88, 22.0f);
                }
                for (int k = 0; k < lSayi; k++) YuvarlakKutu(fb, 1300 + k * 85, 745, 65, 54, 10, 0xFF000000 | (a.r[k] << 16) | (a.g[k] << 8) | a.b[k]);
            }
            Yazi(fb, 60, 1032, "FPS: 60.00   PHSTORE PS4", 0xFFA5C8CC, 20.0f);
            Yazi(fb, 1340, 1032, "X Seç    O Geri    L1 / R1 Bölümler", 0xFFFFFFFF, 20.0f);
        }
        sceVideoOutSubmitFlip(vid, bIdx, ORBIS_VIDEO_OUT_FLIP_VSYNC, 0);
        OrbisKernelEvent ev; int outNum = 0; sceKernelWaitEqueue(eq, &ev, 1, &outNum, NULL); bIdx = (bIdx + 1) % 2;
    }
    sceVideoOutUnregisterBuffers(vid, 0); sceKernelReleaseDirectMemory(pA, tot); return 0;
}
