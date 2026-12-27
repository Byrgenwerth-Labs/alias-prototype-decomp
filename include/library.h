// library.h -- what the game uses of other people's libraries, and our own macros
//
// Written by hand. Sony's functions have no recorded prototypes, and no header of theirs was at hand. Theirs are written from general knowledge of the
// libraries, with the types of types.h; most were taken over from the projects of XGIII and XGRA. The calls confirm how many parameters there are and
// which are floats, nothing more. Add a function here when a new one turns up.

#ifndef HH_LIBRARY_H
#define HH_LIBRARY_H

#include "types.h"

#ifndef NULL
#define NULL 0
#endif
#define FALSE 0                                      // for BOOL, which is an int
#define TRUE 1

// Macros with the names and forms of the studio's later game XGRA. PI and the two behind it are ours there, too: for expressions that nobody types twice.
// Whether the original had <= and >= or < and > can't be told from its code: the same comes from the one as from the other with a and b exchanged
#define MIN(a, b) ((a) <= (b) ? (a) : (b))
#define MAX(a, b) ((a) >= (b) ? (a) : (b))
#define ABS(x) ((x) > 0 ? (x) : -(x))
#define PI 3.1415927f
#define DEG2RAD(x) ((x) * PI / 180.0f)
#define RAD2DEG(x) ((x) * 180.0f / PI)

#define M_PI 3.14159265358979323846    // math.h's, a double

// float.h isn't at hand. The compiler keeps the largest float among the file's short data and loads it from there
#define FLT_MAX 3.402823466e+38f
#define FLT_MIN 1.175494351e-38f
#define FLT_EPSILON 1.192092896e-07f

// a symbol that the linker makes: the end of the program and its data. The memory behind it is free
extern u8 end[];

// C library (newlib)
int printf(const char *format, ...);
int sprintf(char *str, const char *format, ...);
// stdarg.h of the compiler (va-mips.h, for the EABI)
#define va_start(ap, last) \
    ((ap) = ((va_list) __builtin_next_arg(last) \
            - (__builtin_args_info(2) < 8 ? (8 - __builtin_args_info(2)) * 8 : 0)))
#define va_end(ap) ((void) 0)
int vsprintf(char *str, const char *format, va_list ap);
void *memcpy(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
char *strcpy(char *dst, const char *src);
char *strncpy(char *dst, const char *src, size_t n);
char *strcat(char *dst, const char *src);
char *strstr(const char *searchee, const char *lookfor);
char *strupr(char *a);
char *strlwr(char *a);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
int strcasecmp(const char *s1, const char *s2);
size_t strlen(const char *s);
int abs(int x);
int rand(void);
void *malloc(size_t nbytes);
void free(void *aptr);
void qsort(void *a, size_t n, size_t es, int (*cmp)());
double acos(double x);
double ceil(double x);
double cos(double x);
double fabs(double x);
double floor(double x);
double fmod(double x, double y);
double sin(double x);
double sqrt(double x);
float acosf(float x);
float atanf(float x);
float atan2f(float y, float x);
float fabsf(float x);
float sinf(float x);
float sqrtf(float x);

// the numbers of the GS's registers, which follow the value of each in a packet
#define SCE_GS_PRIM 0x00
#define SCE_GS_RGBAQ 0x01
#define SCE_GS_UV 0x03
#define SCE_GS_XYZF2 0x04
#define SCE_GS_XYZ2 0x05
#define SCE_GS_TEX0_1 0x06
#define SCE_GS_CLAMP_1 0x08
#define SCE_GS_TEX1_1 0x14
#define SCE_GS_XYOFFSET_1 0x18
#define SCE_GS_XYOFFSET_2 0x19
#define SCE_GS_PRMODECONT 0x1A
#define SCE_GS_PRMODE 0x1B
#define SCE_GS_MIPTBP1_1 0x34
#define SCE_GS_MIPTBP2_1 0x36
#define SCE_GS_TEXA 0x3B
#define SCE_GS_FOGCOL 0x3D
#define SCE_GS_TEXFLUSH 0x3F
#define SCE_GS_SCISSOR_1 0x40
#define SCE_GS_SCISSOR_2 0x41
#define SCE_GS_ALPHA_1 0x42
#define SCE_GS_DIMX 0x44
#define SCE_GS_DTHE 0x45
#define SCE_GS_COLCLAMP 0x46
#define SCE_GS_TEST_1 0x47
#define SCE_GS_PABE_1 0x49
#define SCE_GS_FRAME_1 0x4C
#define SCE_GS_ZBUF_1 0x4E
#define SCE_GS_BITBLTBUF 0x50
#define SCE_GS_TRXPOS 0x51
#define SCE_GS_TRXREG 0x52
#define SCE_GS_TRXDIR 0x53
#define SCE_GS_TEX0_2 0x07
#define SCE_GS_CLAMP_2 0x09
#define SCE_GS_TEX1_2 0x15
#define SCE_GS_ALPHA_2 0x43
#define SCE_GS_TEST_2 0x48
#define SCE_GS_FBA_1 0x4A
#define SCE_GS_FBA_2 0x4B
#define SCE_GS_FRAME_2 0x4D
#define SCE_GS_ZBUF_2 0x4F
#define SCE_GS_FINISH 0x61

#define SCE_GS_SET_PRIM(prim, iip, tme, fge, abe, aa1, fst, ctxt, fix) \
    ((u_long) (prim) | ((u_long) (iip) << 3) | ((u_long) (tme) << 4) | ((u_long) (fge) << 5) | ((u_long) (abe) << 6) \
            | ((u_long) (aa1) << 7) | ((u_long) (fst) << 8) | ((u_long) (ctxt) << 9) | ((u_long) (fix) << 10))

#define SCE_GS_SET_TEX0(tbp, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld) \
    ((u_long) (tbp) | ((u_long) (tbw) << 14) | ((u_long) (psm) << 20) | ((u_long) (tw) << 26) | ((u_long) (th) << 30) \
            | ((u_long) (tcc) << 34) | ((u_long) (tfx) << 35) | ((u_long) (cbp) << 37) | ((u_long) (cpsm) << 51) \
            | ((u_long) (csm) << 55) | ((u_long) (csa) << 56) | ((u_long) (cld) << 61))

#define SCE_GIF_SET_TAG(nloop, eop, pre, prim, flg, nreg) \
    ((u_long) (nloop) | ((u_long) (eop) << 15) | ((u_long) (pre) << 46) | ((u_long) (prim) << 47) | ((u_long) (flg) << 58) \
            | ((u_long) (nreg) << 60))
#define SCE_GS_SET_RGBAQ(r, g, b, a, q) \
    ((u_long) (r) | ((u_long) (g) << 8) | ((u_long) (b) << 16) | ((u_long) (a) << 24) | ((u_long) (q) << 32))
#define SCE_GS_SET_UV(u, v) ((u_long) (u) | ((u_long) (v) << 16))
#define SCE_GS_SET_XYZ(x, y, z) ((u_long) (x) | ((u_long) (y) << 16) | ((u_long) (z) << 32))
#define SCE_GS_SET_TEX1(lcm, mxl, mmag, mmin, mtba, l, k) \
    ((u_long) (lcm) | ((u_long) (mxl) << 2) | ((u_long) (mmag) << 5) | ((u_long) (mmin) << 6) | ((u_long) (mtba) << 9) \
            | ((u_long) (l) << 19) | ((u_long) (k) << 32))
#define SCE_GS_SET_BITBLTBUF(sbp, sbw, spsm, dbp, dbw, dpsm) \
    ((u_long) (sbp) | ((u_long) (sbw) << 16) | ((u_long) (spsm) << 24) | ((u_long) (dbp) << 32) | ((u_long) (dbw) << 48) \
            | ((u_long) (dpsm) << 56))
#define SCE_GS_SET_TRXPOS(ssax, ssay, dsax, dsay, dir) \
    ((u_long) (ssax) | ((u_long) (ssay) << 16) | ((u_long) (dsax) << 32) | ((u_long) (dsay) << 48) | ((u_long) (dir) << 59))
#define SCE_GS_SET_TRXREG(rrw, rrh) ((u_long) (rrw) | ((u_long) (rrh) << 32))
#define SCE_GS_SET_TRXDIR(xdr) ((u_long) (xdr))
#define SCE_GS_SET_XYOFFSET(ofx, ofy) ((u_long) (ofx) | ((u_long) (ofy) << 32))
#define SCE_GS_SET_TEST(ate, atst, aref, afail, date, datm, zte, ztst) \
    ((u_long) (ate) | ((u_long) (atst) << 1) | ((u_long) (aref) << 4) | ((u_long) (afail) << 12) | ((u_long) (date) << 14) \
            | ((u_long) (datm) << 15) | ((u_long) (zte) << 16) | ((u_long) (ztst) << 17))
#define SCE_GS_SET_CLAMP(wms, wmt, minu, maxu, minv, maxv) \
    ((u_long) (wms) | ((u_long) (wmt) << 2) | ((u_long) (minu) << 4) | ((u_long) (maxu) << 14) | ((u_long) (minv) << 24) \
            | ((u_long) (maxv) << 34))
#define SCE_GS_SET_ZBUF(zbp, psm, zmsk) ((u_long) (zbp) | ((u_long) (psm) << 24) | ((u_long) (zmsk) << 32))
#define SCE_GS_SET_TEXA(ta0, aem, ta1) ((u_long) (ta0) | ((u_long) (aem) << 15) | ((u_long) (ta1) << 32))
#define SCE_GS_SET_FOGCOL(r, g, b) ((u_long) (r) | ((u_long) (g) << 8) | ((u_long) (b) << 16))
#define SCE_GS_SET_ALPHA(a, b, c, d, fix) \
    ((u_long) (a) | ((u_long) (b) << 2) | ((u_long) (c) << 4) | ((u_long) (d) << 6) | ((u_long) (fix) << 32))
#define SCE_GS_SET_SCISSOR(scax0, scax1, scay0, scay1) \
    ((u_long) (scax0) | ((u_long) (scax1) << 16) | ((u_long) (scay0) << 32) | ((u_long) (scay1) << 48))
#define SCE_GS_SET_FRAME(fbp, fbw, psm, fbmask) \
    ((u_long) (fbp) | ((u_long) (fbw) << 16) | ((u_long) (psm) << 24) | ((u_long) (fbmask) << 32))
// What is added to a pixel when 16 bits have to do for a colour, for each place in a square of 4 by 4. 4 to 7 are -4 to -1
#define SCE_GS_SET_DIMX(dm00, dm01, dm02, dm03, dm10, dm11, dm12, dm13, dm20, dm21, dm22, dm23, dm30, dm31, dm32, dm33) \
    ((u_long) (dm00) | ((u_long) (dm01) << 4) | ((u_long) (dm02) << 8) | ((u_long) (dm03) << 12) \
            | ((u_long) (dm10) << 16) | ((u_long) (dm11) << 20) | ((u_long) (dm12) << 24) | ((u_long) (dm13) << 28) \
            | ((u_long) (dm20) << 32) | ((u_long) (dm21) << 36) | ((u_long) (dm22) << 40) | ((u_long) (dm23) << 44) \
            | ((u_long) (dm30) << 48) | ((u_long) (dm31) << 52) | ((u_long) (dm32) << 56) | ((u_long) (dm33) << 60))
#define SCE_GIF_PACKED_AD 0x0E                             // a register's value and its number
#define SCE_VIF1_SET_NOP(irq) ((u_int) (irq) << 31)
#define SCE_VIF1_SET_MSKPATH3(msk, irq) ((u_int) (msk) | ((u_int) 0x06 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_FLUSHA(irq) (((u_int) 0x13 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_DIRECT(count, irq) ((u_int) (count) | ((u_int) 0x50 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_STCYCL(wl, cl, irq) ((u_int) (cl) | ((u_int) (wl) << 8) | ((u_int) 0x01 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_OFFSET(offset, irq) ((u_int) (offset) | ((u_int) 0x02 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_BASE(base, irq) ((u_int) (base) | ((u_int) 0x03 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_ITOP(itops, irq) ((u_int) (itops) | ((u_int) 0x04 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_MARK(mark, irq) ((u_int) (mark) | ((u_int) 0x07 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_FLUSHE(irq) (((u_int) 0x10 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_FLUSH(irq) (((u_int) 0x11 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_MSCAL(vuaddr, irq) ((u_int) (vuaddr) | ((u_int) 0x14 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_MSCNT(irq) (((u_int) 0x17 << 24) | ((u_int) (irq) << 31))
#define SCE_VIF1_SET_UNPACK(vuaddr, num, cmd, irq) \
    ((u_int) (vuaddr) | ((u_int) (num) << 16) | ((u_int) 0x60 << 24) | ((u_int) (cmd) << 24) | ((u_int) (irq) << 31))

#define SPR_BASE 0x70000000                                // our name: the scratchpad, 16 KB of fast memory

// the EE's registers, with the names of its eeregs.h. volatile: they change by themselves, and the original reads and writes each one as often as the source says
#define T1_COUNT ((volatile u32 *) 0x10000800)              // counter 1, the game's clock
#define T1_MODE ((volatile u32 *) 0x10000810)
#define IPU_CMD ((volatile u32 *) 0x10002000)              // image processing unit
#define IPU_CTRL ((volatile u32 *) 0x10002010)
#define IPU_BP ((volatile u32 *) 0x10002020)
#define GIF_MODE ((volatile u32 *) 0x10003010)
#define VIF1_FBRST ((volatile u32 *) 0x10003C10)
#define VIF1_STAT ((volatile u32 *) 0x10003C00)
#define VIF1_FIFO ((volatile u_long128 *) 0x10005000)
#define VIF1_ERR ((volatile u32 *) 0x10003C20)
#define D0_CHCR ((volatile u32 *) 0x10008000)              // DMA channel 0, to vector unit 0
#define D0_QWC ((volatile u32 *) 0x10008020)
#define D0_TADR ((volatile u32 *) 0x10008030)
#define D1_CHCR ((volatile u32 *) 0x10009000)              // channel 1, to vector unit 1
#define D1_MADR ((volatile u32 *) 0x10009010)
#define D1_QWC ((volatile u32 *) 0x10009020)
#define D1_TADR ((volatile u32 *) 0x10009030)
#define D2_CHCR ((volatile u32 *) 0x1000A000)              // channel 2, to the graphics interface
#define D2_MADR ((volatile u32 *) 0x1000A010)
#define D2_QWC ((volatile u32 *) 0x1000A020)
#define D2_TADR ((volatile u32 *) 0x1000A030)
#define D3_CHCR ((volatile u32 *) 0x1000B000)              // channel 3, from the image processing unit
#define D3_MADR ((volatile u32 *) 0x1000B010)
#define D3_QWC ((volatile u32 *) 0x1000B020)
#define D4_CHCR ((volatile u32 *) 0x1000B400)              // channel 4, to the image processing unit
#define D4_MADR ((volatile u32 *) 0x1000B410)
#define D4_QWC ((volatile u32 *) 0x1000B420)
#define D4_TADR ((volatile u32 *) 0x1000B430)
#define D8_CHCR ((volatile u32 *) 0x1000D000)              // channel 8, from the scratchpad
#define D8_MADR ((volatile u32 *) 0x1000D010)
#define D8_QWC ((volatile u32 *) 0x1000D020)
#define D8_SADR ((volatile u32 *) 0x1000D080)
#define D9_CHCR ((volatile u32 *) 0x1000D400)              // channel 9, to the scratchpad
#define D9_MADR ((volatile u32 *) 0x1000D410)
#define D9_QWC ((volatile u32 *) 0x1000D420)
#define D9_SADR ((volatile u32 *) 0x1000D480)
#define D_CTRL ((volatile u32 *) 0x1000E000)
#define D_STAT ((volatile u32 *) 0x1000E010)
#define D_ENABLER ((volatile u32 *) 0x1000F520)            // which DMA channels are held, to read
#define D_ENABLEW ((volatile u32 *) 0x1000F590)            // the same, to write
#define GS_PMODE ((volatile u_long *) 0x12000000)          // which of the GS's two pictures are shown
#define GS_BGCOLOR ((volatile u_long *) 0x120000E0)        // the colour behind them
#define GS_CSR ((volatile u_long *) 0x12001000)            // the GS's status: bit 13 says which field is shown
#define GS_BUSDIR ((volatile u_long *) 0x12001040)         // 1: the GS sends to main memory

// values that Sony's functions take, with the names of its headers. No header of Sony's was at hand: the names are from general knowledge
#define SCE_RDONLY 0x0001                                  // sceOpen, sceMcOpen
#define SCE_WRONLY 0x0002
#define SCE_RDWR 0x0003
#define SCE_CREAT 0x0200
#define SCE_TRUNC 0x0400
#define SCE_SEEK_SET 0                                     // sceLseek
#define SCE_SEEK_CUR 1
#define SCE_SEEK_END 2
#define WRITEBACK_DCACHE 0                                 // FlushCache
#define INTC_VBLANK_S 2                                    // AddIntcHandler: the start of the vertical blank
#define INTC_VIF1 5                                        // the interface to vector unit 1
#define DMAC_GIF 2                                         // AddDmacHandler
#define DMAC_FROM_IPU 3
#define SCE_DMA_GIF 2                                      // sceDmaGetChan
#define SCE_GS_NOINTERLACE 0                               // sceGsResetGraph
#define SCE_GS_INTERLACE 1
#define SCE_GS_NTSC 2
#define SCE_GS_PAL 3
#define SCE_GS_FIELD 0
#define SCE_GS_FRAME 1
#define SCE_GS_CLEAR 1                                     // sceGsSetDefDBuff
#define SCE_GS_PSMCT32 0                                   // how the GS stores pixels
#define SCE_GS_PSMCT24 1
#define SCE_GS_PSMCT16 2
#define SCE_GS_PSMCT16S 10
#define SCE_GS_PSMT8 19                                    // a number for each pixel, of a colour in a table
#define SCE_GS_PSMT4 20
#define SCE_GS_PSMZ32 48                                   // and depths
#define SCE_GS_PSMZ24 49
#define SCE_GS_PSMZ16 50
#define SCE_GS_PSMZ16S 58

// The instruction that waits until all stores are done. C can't give it; the macro's name is ours
#define SYNC() __asm__ __volatile__("sync.l")
// Stops the program for the debugger. C can't give this one, either, and the name is ours
#define BREAKPOINT() __asm__("break 1")
// Sony's macro for the end of an interrupt handler (eekernel.h)
#define ExitHandler() __asm__ __volatile__("sync.l; ei")

// Sony: kernel, files, serial interface to the I/O processor
void FlushCache(int operation);
int AddIntcHandler(int cause, int (*handler)(int), int next);
int EnableIntc(int cause);
int AddDmacHandler(int channel, int (*handler)(int), int next);
int RemoveDmacHandler(int channel, int id);
int EnableDmac(int channel);
int DisableDmac(int channel);
int sceOpen(const char *name, int flags, ...);
int sceClose(int fd);
int sceWrite(int fd, const void *buf, int size);
int sceFsReset(void);
void sceSifInitRpc(unsigned int mode);
int sceSifBindRpc(sceSifClientData *client, unsigned int id, unsigned int mode);
int sceSifCallRpc(sceSifClientData *client, unsigned int function, unsigned int mode, void *send, int ssize, void *receive, int rsize,
        sceSifEndFunc end, void *end_param);
unsigned int sceSifSetDma(sceSifDmaData *data, int n);
int sceSifDmaStat(unsigned int id);
int sceSifRebootIop(const char *image);
int sceSifSyncIop(void);
int sceSifLoadModule(const char *name, int args, const char *argp);

// Sony: disc
int sceCdInit(int mode);
int sceCdMmode(int media);
#define SCECdINIT 0                                        // sceCdInit
#define SCECdCD 1                                          // sceCdMmode
int sceCdDiskReady(int mode);

// Sony: graphics and DMA
void sceGsResetGraph(short mode, short inter, short omode, short ffmode);
void sceGsSetDefDispEnv(sceGsDispEnv *disp, short psm, short w, short h, short dx, short dy);
int sceGsSetDefDrawEnv(sceGsDrawEnv1 *draw, short psm, short w, short h, short ztest, short zpsm);
void sceGsSetDefClear(sceGsClear *clear, short ztest, short x, short y, short w, short h, unsigned char r, unsigned char g, unsigned char b, unsigned char a,
        unsigned int z);
void sceGsPutDispEnv(sceGsDispEnv *disp);
int sceGsPutDrawEnv(sceGifTag *tag);
int sceGsSyncV(int mode);
int sceGsSyncPath(int mode, unsigned short timeout);
int sceGsSetDefStoreImage(sceGsStoreImage *image, short sbp, short sbw, short spsm, short x, short y, short w, short h);
int sceGsExecStoreImage(sceGsStoreImage *image, u_long128 *dstaddr);
sceDmaChan *sceDmaGetChan(int id);
void sceDmaSendN(sceDmaChan *chan, void *addr, int size);
void sceGifPkInit(sceGifPacket *packet, u_long128 *base);
void sceGifPkReset(sceGifPacket *packet);
void sceGifPkTerminate(sceGifPacket *packet);
unsigned int sceGifPkSize(sceGifPacket *packet);
void sceGifPkAddGsData(sceGifPacket *packet, u_long data);

// what a tag of a DMA chain says about its data and about where the next tag stands. Names of ours, Sony's weren't at hand
#define DMA_TAG_REFE 0                                     // data from another address, and the chain ends
#define DMA_TAG_CNT 1                                      // the data behind the tag, and the next tag behind that
#define DMA_TAG_REF 3                                      // data from another address
#define DMA_TAG_CALL 5                                     // another chain, which comes back to the next tag with a return
#define DMA_TAG_END 7                                      // the data behind the tag, and the chain ends

// Sony: controllers (libpad.h)
#define scePadStateDiscon 0                                // scePadGetState
#define scePadStateFindCTP1 2
#define scePadStateStable 6
#define scePadReqStateComplete 0                           // scePadGetReqState
#define scePadReqStateFaild 1
#define InfoModeCurID 1                                    // scePadInfoMode
#define InfoModeCurExID 2
#define InfoModeIdTable 4
int scePadInit(int mode);
int scePadPortOpen(int port, int slot, u_long128 *addr);
int scePadRead(int port, int slot, unsigned char *rdata);
int scePadGetState(int port, int slot);
int scePadGetReqState(int port, int slot);
int scePadInfoAct(int port, int slot, int actno, int term);
int scePadInfoMode(int port, int slot, int term, int offs);
int scePadSetMainMode(int port, int slot, int offs, int lock);
int scePadSetActDirect(int port, int slot, const unsigned char *data);
int scePadSetActAlign(int port, int slot, const unsigned char *data);
int scePadInfoPressMode(int port, int slot);
int scePadEnterPressMode(int port, int slot);

// Sony: memory card (libmc.h)
#define sceMcResSucceed 0                                  // the results that sceMcSync hands over
#define sceMcResChangedCard (-1)
#define sceMcResNoFormat (-2)
#define sceMcExecRun 0                                     // sceMcSync
#define sceMcTypePS1 1                                     // sceMcGetInfo
#define sceMcTypePS2 2
#define sceMcTypePDA 3
int sceMcInit(void);
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcMkdir(int port, int slot, const char *name);
int sceMcClose(int fd);
int sceMcRead(int fd, void *buf, int size);
int sceMcWrite(int fd, const void *buf, int size);
int sceMcSync(int mode, int *cmd, int *result);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);
int sceMcChdir(int port, int slot, const char *name, char *pwd);
int sceMcFormat(int port, int slot);
int sceMcUnformat(int port, int slot);
int sceMcDelete(int port, int slot, const char *name);
int sceMcRename(int port, int slot, const char *org, const char *new);

// Sony: films
void sceIpuInit(void);
int sceIpuSync(int mode, unsigned short timeout);
void sceIpuStopDMA(sceIpuDmaEnv *env);
void sceIpuRestartDMA(sceIpuDmaEnv *env);

#endif
