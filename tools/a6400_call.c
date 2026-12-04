/* Direct-call injector: no payload execution, only PTRACE_SETREGS into dlopen/dlsym. */
static long sc1(long nr, long a){register long r7 __asm__("r7")=nr;register long r0 __asm__("r0")=a;__asm__ volatile("svc 0":"+r"(r0):"r"(r7):"memory");return r0;}
static long sc3(long nr,long a,long b,long c){register long r7 __asm__("r7")=nr;register long r0 __asm__("r0")=a;register long r1 __asm__("r1")=b;register long r2 __asm__("r2")=c;__asm__ volatile("svc 0":"+r"(r0):"r"(r1),"r"(r2),"r"(r7):"memory");return r0;}
static long sc4(long nr,long a,long b,long c,long d){register long r7 __asm__("r7")=nr;register long r0 __asm__("r0")=a;register long r1 __asm__("r1")=b;register long r2 __asm__("r2")=c;register long r3 __asm__("r3")=d;__asm__ volatile("svc 0":"+r"(r0):"r"(r1),"r"(r2),"r"(r3),"r"(r7):"memory");return r0;}

#define SYS_EXIT 1
#define SYS_READ 3
#define SYS_WRITE 4
#define SYS_OPEN 5
#define SYS_CLOSE 6
#define SYS_GETPID 20
#define SYS_GETDENTS64 217
#define SYS_NANOSLEEP 162
#define SYS_PTRACE 26
#define PTRACE_PEEKTEXT 1
#define PTRACE_POKETEXT 5
#define PTRACE_GETREGS 12
#define PTRACE_SETREGS 13
#define PTRACE_CONT 7
#define PTRACE_ATTACH 16
#define PTRACE_DETACH 17
#define PTRACE_GETSIGINFO 0x4202
#include "hookstubs.h"
#define SYS_WAIT4 114
typedef unsigned int u32;

static int utoa(unsigned v, char *o){char t[12];int n=0,i=0;if(!v){o[0]='0';return 1;}while(v&&n<12){unsigned q=(unsigned)(((unsigned long long)v*0xCCCCCCCDULL)>>35);t[n++]=(char)('0'+(v-q*10));v=q;}while(n)o[i++]=t[--n];return i;}
static int phex(unsigned v,char*o){const char*h="0123456789abcdef";int n=0;o[n++]='0';o[n++]='x';for(int s=28;s>=0;s-=4)o[n++]=h[(v>>s)&15];return n;}
static void pstr(char*o,int*n,const char*s){while(*s)o[(*n)++]=*s++;}
static int streq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int read_file(const char*p,char*b,int m){long fd=sc3(SYS_OPEN,(long)p,0,0);if(fd<0)return -1;long r=sc3(SYS_READ,fd,(long)b,m);sc1(SYS_CLOSE,fd);return (int)r;}
static int comm_is_imelf(int pid){char path[32],buf[24];int n=0;const char*p1="/proc/";while(*p1)path[n++]=*p1++;n+=utoa((unsigned)pid,path+n);const char*p2="/comm";while(*p2)path[n++]=*p2++;path[n]=0;long fd=sc3(SYS_OPEN,(long)path,0,0);if(fd<0)return 0;long r=sc3(SYS_READ,fd,(long)buf,sizeof(buf)-1);sc1(SYS_CLOSE,fd);if(r<=0)return 0;buf[r]=0;for(long i=0;i<r;i++)if(buf[i]==0x0a)buf[i]=0;return streq(buf,"im.elf");}
static int find_imelf(int self){long fd=sc3(SYS_OPEN,(long)"/proc",0|040000,0);if(fd<0)return 0;char buf[4096];int found=0;for(;;){long r=sc4(SYS_GETDENTS64,fd,(long)buf,sizeof(buf),0);if(r<=0)break;for(long off=0;off<r;){unsigned short reclen;__builtin_memcpy(&reclen,buf+off+16,2);char*name=buf+off+19;int pid=0,digits=1;for(char*c=name;*c;c++){if(*c<'0'||*c>'9'){digits=0;break;}pid=pid*10+(*c-'0');}if(digits&&pid>1&&pid!=self&&comm_is_imelf(pid)){found=pid;break;}off+=reclen;}if(found)break;}sc1(SYS_CLOSE,fd);return found;}

static int read_whole(const char *path, char *buf, int max)
{
    long fd = sc3(SYS_OPEN, (long)path, 0, 0);
    if (fd < 0) return -1;
    int total = 0;
    for (;;) {
        long r = sc3(SYS_READ, fd, (long)(buf + total), max - total);
        if (r <= 0) break;
        total += (int)r;
        if (total >= max - 1) break;
    }
    sc1(SYS_CLOSE, fd);
    buf[total] = 0;
    return total;
}

static char maps_buf[65536];
static u32 maps_base(int pid,const char*needle){char path[32];char *buf=maps_buf;int n=0;const char*p1="/proc/";while(*p1)path[n++]=*p1++;n+=utoa((unsigned)pid,path+n);const char*p2="/maps";while(*p2)path[n++]=*p2++;path[n]=0;int r=read_whole(path,buf,sizeof(maps_buf)-1);if(r<=0)return 0;buf[r]=0;int nl=(int)__builtin_strlen(needle);for(int i=0;i+nl<r;i++){int ok=1;for(int k=0;k<nl;k++)if(buf[i+k]!=needle[k]){ok=0;break;}if(!ok)continue;int s=i;while(s>0&&buf[s-1]!='\n')s--;u32 a=0;for(int k=s;k<i&&buf[k]!='-';k++){char c=buf[k];a<<=4;if(c>='0'&&c<='9')a|=(u32)(c-'0');else if(c>='a'&&c<='f')a|=(u32)(c-'a'+10);}return a;}return 0;}
static int maps_stat(int pid,const char*needle,int *len)
{
    char path[32]; int n=0;
    const char *p1="/proc/"; while(*p1)path[n++]=*p1++;
    n+=utoa((unsigned)pid,path+n);
    const char *p2="/maps"; while(*p2)path[n++]=*p2++;
    path[n]=0;
    int r=read_whole(path,maps_buf,sizeof(maps_buf)-1);
    if(len)*len=r;
    if(r<=0)return -1;
    maps_buf[r]=0;
    int nl=(int)__builtin_strlen(needle),cnt=0;
    for(int i=0;i+nl<r;i++){int ok=1;for(int k=0;k<nl;k++)if(maps_buf[i+k]!=needle[k]){ok=0;break;}if(ok)cnt++;}
    return cnt;
}


#define SYS_UNLINK 10
#define SYS_KILL   37


static int self_is(const char *want)
{
    char b[32];
    int n = read_file("/proc/self/comm", b, sizeof(b) - 1);
    if (n <= 0) return 0;
    b[n] = 0;
    for (int i = 0; i < n; i++) if (b[i] == 0x0a) b[i] = 0;
    return streq(b, want);
}

static void sleep_ms(int ms)
{
    struct { long s, n; } ts;
    ts.s = ms / 1000;
    ts.n = (long)(ms % 1000) * 1000000L;
    sc3(SYS_NANOSLEEP, (long)&ts, 0, 0);
}

static int take_lock(int self)
{
    const char *path = "/tmp/a6400_call_v51.lock";
    for (int attempt = 0; attempt < 2; attempt++) {
        long fd = sc3(SYS_OPEN, (long)path, 1 | 0100 | 0200, 0644);
        if (fd >= 0) {
            char b[12]; int n = utoa((unsigned)self, b); b[n++] = '\n';
            sc3(SYS_WRITE, fd, (long)b, n);
            sc1(SYS_CLOSE, fd);
            return 0;
        }
        long rf = sc3(SYS_OPEN, (long)path, 0, 0);
        if (rf < 0) continue;
        char b[16]; long r = sc3(SYS_READ, rf, (long)b, sizeof(b) - 1);
        sc1(SYS_CLOSE, rf);
        int pid = 0;
        if (r > 0) { for (long i = 0; i < r && b[i] >= '0' && b[i] <= '9'; i++) pid = pid * 10 + (b[i] - '0'); }
        if (pid > 1 && sc3(SYS_KILL, pid, 0, 0) == 0) return -1;
        sc1(SYS_UNLINK, (long)path);
    }
    return -1;
}


#define SYS_LSEEK 19

static int pread_at(long fd, unsigned off, void *buf, unsigned n)
{
    if (sc3(SYS_LSEEK, fd, (long)off, 0) < 0) return -1;
    long r = sc3(SYS_READ, fd, (long)buf, (long)n);
    return (r == (long)n) ? 0 : -1;
}

static unsigned g16(const unsigned char *p){ return (unsigned)p[0] | ((unsigned)p[1] << 8); }
static unsigned g32(const unsigned char *p){ return (unsigned)p[0] | ((unsigned)p[1]<<8) | ((unsigned)p[2]<<16) | ((unsigned)p[3]<<24); }

static unsigned char elf_area[65536];


static const char *libdl_path(void)
{
    const char *c[2] = {"/lib/libdl-2.11.2.so", "/usr/lib/libdl-2.11.2.so"};
    for (int i = 0; i < 2; i++) {
        long fd = sc3(SYS_OPEN, (long)c[i], 0, 0);
        if (fd >= 0) { sc1(SYS_CLOSE, fd); return c[i]; }
    }
    return c[0];
}

struct elf_seg { u32 off, va, filesz; };

static int v2o(const struct elf_seg *s, int n, u32 a, unsigned *off)
{
    for (int i = 0; i < n; i++) {
        if (a >= s[i].va && a < s[i].va + s[i].filesz) {
            *off = s[i].off + (a - s[i].va);
            return 0;
        }
    }
    return -1;
}

static int elf_sym_value(const char *path, const char *want, u32 *value, u32 *first_load)
{
    long fd = sc3(SYS_OPEN, (long)path, 0, 0);
    if (fd < 0) return -1;
    unsigned char eh[52];
    if (pread_at(fd, 0, eh, sizeof(eh))) { sc1(SYS_CLOSE, fd); return -2; }
    if (!(eh[0]==0x7f && eh[1]=='E' && eh[2]=='L' && eh[3]=='F')) { sc1(SYS_CLOSE, fd); return -3; }

    unsigned phoff = g32(eh + 28), phent = g16(eh + 42), phnum = g16(eh + 44);
    struct elf_seg segs[8]; int ns = 0;
    unsigned dyn_off = 0, dyn_size = 0;
    int seen_load = 0;
    for (unsigned i = 0; i < phnum; i++) {
        unsigned char ph[32];
        if (pread_at(fd, phoff + i * phent, ph, sizeof(ph))) break;
        unsigned type = g32(ph);
        if (type == 1 && ns < 8) {
            segs[ns].off = g32(ph + 4);
            segs[ns].va = g32(ph + 8);
            segs[ns].filesz = g32(ph + 16);
            ns++;
            if (!seen_load) { *first_load = g32(ph + 8); seen_load = 1; }
        } else if (type == 2) {
            dyn_off = g32(ph + 4);
            dyn_size = g32(ph + 16);
        }
    }
    if (!seen_load) *first_load = 0;
    if (!ns || !dyn_off) { sc1(SYS_CLOSE, fd); return -4; }

    unsigned hash = 0, strtab = 0, symtab = 0;
    for (unsigned off = 0; off + 8 <= dyn_size; off += 8) {
        unsigned char de[8];
        if (pread_at(fd, dyn_off + off, de, sizeof(de))) break;
        unsigned tag = g32(de), val = g32(de + 4);
        if (tag == 0) break;
        if (tag == 4) hash = val;
        if (tag == 5) strtab = val;
        if (tag == 6) symtab = val;
    }
    if (!hash || !strtab || !symtab) { sc1(SYS_CLOSE, fd); return -5; }

    unsigned hoff, soff, stroff;
    if (v2o(segs, ns, hash, &hoff) || v2o(segs, ns, symtab, &soff) || v2o(segs, ns, strtab, &stroff)) {
        sc1(SYS_CLOSE, fd); return -6;
    }
    unsigned char hh[8];
    if (pread_at(fd, hoff, hh, sizeof(hh))) { sc1(SYS_CLOSE, fd); return -7; }
    unsigned nchain = g32(hh + 4);

    for (unsigned i = 1; i < nchain; i++) {
        unsigned char sym[16];
        if (pread_at(fd, soff + i * 16, sym, sizeof(sym))) break;
        unsigned nameoff = g32(sym);
        char nm[64];
        if (pread_at(fd, stroff + nameoff, nm, sizeof(nm))) continue;
        nm[63] = 0;
        const char *a = nm, *b = want;
        while (*a && *b && *a == *b) { a++; b++; }
        if (*a == 0 && *b == 0) {
            u32 v = g32(sym + 4);
            if (v) { *value = v; sc1(SYS_CLOSE, fd); return 0; }
        }
    }
    sc1(SYS_CLOSE, fd);
    return -8;
}

static u32 resolve_any(int pid, const char *sym)
{
    const char *p[2] = {"/lib/libdl-2.11.2.so", "/lib/libc-2.11.2.so"};
    const char *n[2] = {"libdl", "libc"};
    for (int i = 0; i < 2; i++) {
        u32 v = 0, fl = 0;
        if (elf_sym_value(p[i], sym, &v, &fl) != 0) continue;
        u32 base = maps_base(pid, n[i]);
        if (!base) continue;
        return base + (v - fl);
    }
    return 0;
}

#define PTRACE_ATTACH 16
#define PTRACE_DETACH 17
#define PTRACE_GETSIGINFO 0x4202
#define __WALL 0x40000000


static unsigned long now_ms(void)
{
    struct { long s, n; } ts = {0, 0};
    sc3(263, 1, (long)&ts, 0);          /* clock_gettime(CLOCK_MONOTONIC) */
    return (unsigned long)ts.s * 1000ul + (unsigned long)(ts.n / 1000000L);
}


static int poke_word(int pid,long a,u32 w);

static u32 rd32_mem(int pid, u32 a, int *ok)
{
    char path[32]; int n = 0;
    const char *p1 = "/proc/"; while (*p1) path[n++] = *p1++;
    n += utoa((unsigned)pid, path + n);
    const char *p2 = "/mem"; while (*p2) path[n++] = *p2++;
    path[n] = 0;
    long fd = sc3(SYS_OPEN, (long)path, 0, 0);
    if (fd < 0) { *ok = 0; return 0; }
    unsigned char b[4];
    int good = 0;
    if (sc3(SYS_LSEEK, fd, (long)a, 0) >= 0 && sc3(SYS_READ, fd, (long)b, 4) == 4) good = 1;
    sc1(SYS_CLOSE, fd);
    *ok = good;
    return good ? ((u32)b[0] | ((u32)b[1]<<8) | ((u32)b[2]<<16) | ((u32)b[3]<<24)) : 0;
}


static u32 scan_range(int pid, u32 lo, u32 hi)
{
    char path[32]; int n = 0;
    const char *p1 = "/proc/"; while (*p1) path[n++] = *p1++;
    n += utoa((unsigned)pid, path + n);
    const char *p2 = "/mem"; while (*p2) path[n++] = *p2++;
    path[n] = 0;
    long fd = sc3(SYS_OPEN, (long)path, 0, 0);
    if (fd < 0) return 0;
    static unsigned char buf[65536];
    u32 addr = lo & ~3u;
    while (addr < hi) {
        int want = (int)sizeof(buf);
        if (hi - addr < (u32)want) want = (int)(hi - addr);
        if (want < 8) break;
        if (sc3(SYS_LSEEK, fd, (long)addr, 0) < 0) { addr += 65536u; continue; }
        long r = sc3(SYS_READ, fd, (long)buf, want);
        if (r < 8) { addr += 65536u; continue; }
        for (int i = 0; i + 7 < (int)r; i += 2) {
            if (buf[i] == 0x00 && buf[i+1] == 0xdf) {
                if (buf[i+2] == 0x70 && buf[i+3] == 0x47) { sc1(SYS_CLOSE, fd); return addr + (u32)i; }
                if (buf[i+4] == 0x70 && buf[i+5] == 0x47) { sc1(SYS_CLOSE, fd); return addr + (u32)i; }
            }
        }
        addr += (u32)r;
    }
    sc1(SYS_CLOSE, fd);
    return 0;
}

static int call_flush(int pid, u32 addr, long start, long end, long trapT)
{
    long rg[18];
    if (sc4(SYS_PTRACE, PTRACE_GETREGS, pid, 0, (long)rg) != 0) return -1;
    long saved[18]; for (int i = 0; i < 18; i++) saved[i] = rg[i];
    rg[13] &= ~7u;
    rg[16] = 0x30u;                /* Thumb User */
    rg[7] = 0x0f0002;              /* __ARM_NR_cacheflush */
    rg[0] = start;
    rg[1] = end;
    rg[2] = 0;
    rg[15] = addr | 1u;
    rg[14] = trapT | 1u;
    int ok = 0, st = 0;
    if (sc4(SYS_PTRACE, PTRACE_SETREGS, pid, 0, (long)rg) == 0) {
        sc4(SYS_PTRACE, PTRACE_CONT, pid, 0, 0);
        if (sc4(SYS_WAIT4, pid, (long)&st, 0, 0) == pid) ok = 1;
    }
    sc4(SYS_PTRACE, PTRACE_SETREGS, pid, 0, (long)saved);
    return ok ? 0 : -1;
}



static u32 find_rw_slot(int pid)
{
    char path[32]; int n = 0;
    const char *p1 = "/proc/"; while (*p1) path[n++] = *p1++;
    n += utoa((unsigned)pid, path + n);
    const char *p2 = "/maps"; while (*p2) path[n++] = *p2++;
    path[n] = 0;
    static char mb[65536];
    int r = read_whole(path, mb, sizeof(mb) - 1);
    if (r <= 0) return 0;
    int nl = 9; /* libObj.so is 9 chars */
    for (int i = 0; i + nl < r; i++) {
        int ok = 1;
        for (int k = 0; k < nl; k++) if (mb[i+k] != "libObj.so"[k]) { ok = 0; break; }
        if (!ok) continue;
        int s0 = i; while (s0 > 0 && mb[s0-1] != '\n') s0--;
        u32 lo = 0, hi = 0; int k = s0;
        while (k < i && mb[k] != '-') { char c = mb[k]; lo <<= 4; if (c>='0'&&c<='9') lo|=(u32)(c-'0'); else if (c>='a'&&c<='f') lo|=(u32)(c-'a'+10); k++; }
        k++;
        while (k < i && mb[k] != ' ') { char c = mb[k]; hi <<= 4; if (c>='0'&&c<='9') hi|=(u32)(c-'0'); else if (c>='a'&&c<='f') hi|=(u32)(c-'a'+10); k++; }
        /* perms are right after the space */
        if (k + 2 < r && mb[k+1] == 'r' && mb[k+2] == 'w') {
            if (hi > lo + 0x400) {
                static unsigned char zb[8192];
                char mp[32]; int mn = 0;
                const char *q1 = "/proc/"; while (*q1) mp[mn++] = *q1++;
                mn += utoa((unsigned)pid, mp + mn);
                const char *q2 = "/mem"; while (*q2) mp[mn++] = *q2++;
                mp[mn] = 0;
                long mf = sc3(SYS_OPEN, (long)mp, 0, 0);
                if (mf >= 0) {
                    int want = (hi - lo > 8192u) ? 8192 : (int)(hi - lo);
                    int got = 0;
                    if (sc3(SYS_LSEEK, mf, (long)lo, 0) >= 0)
                        got = (int)sc3(SYS_READ, mf, (long)zb, want);
                    sc1(SYS_CLOSE, mf);
                    if (got > 64) {
                        int run = 0;
                        for (int z = 0; z < got; z++) {
                            if (zb[z] == 0) { run++; if (run >= 64) return lo + (u32)(z - 63); }
                            else run = 0;
                        }
                    }
                }
                return lo + 0x100;
            }
        }
    }
    return 0;
}


static u32 find_exec_cave(int pid, u32 lb, int need)
{
    /* scan the libObj executable mapping for `need` zero bytes */
    char mp[32]; int mn = 0;
    const char *q1 = "/proc/"; while (*q1) mp[mn++] = *q1++;
    mn += utoa((unsigned)pid, mp + mn);
    const char *q2 = "/mem"; while (*q2) mp[mn++] = *q2++;
    mp[mn] = 0;
    long mf = sc3(SYS_OPEN, (long)mp, 0, 0);
    if (mf < 0) return 0;
    static unsigned char zb[65536];
    u32 base = lb;
    u32 limit = lb + 0x12f56c0u;
    for (u32 a = base; a < limit; a += 65536u) {
        int want = 65536;
        if (limit - a < (u32)want) want = (int)(limit - a);
        if (sc3(SYS_LSEEK, mf, (long)a, 0) < 0) continue;
        int got = (int)sc3(SYS_READ, mf, (long)zb, want);
        if (got < need + 8) continue;
        int run = 0;
        for (int i = 0; i < got; i++) {
            if (zb[i] == 0) {
                run++;
                if (run >= need) {
                    u32 addr = a + (u32)(i - need + 1);
                    addr = (addr + 3u) & ~3u;
                    sc1(SYS_CLOSE, mf);
                    return addr;
                }
            } else run = 0;
        }
    }
    sc1(SYS_CLOSE, mf);
    return 0;
}



static int load_mtf2(int pid, const char *path, char *out, int *outn)
{
    static unsigned char file[8192];
    int n = read_whole(path, (char *)file, sizeof(file) - 1);
    if (n < 68) return -1;
    u32 magic = (u32)file[0] | ((u32)file[1]<<8) | ((u32)file[2]<<16) | ((u32)file[3]<<24);
    if (magic != 0x444f4d53u) return -2;
    u32 ver = (u32)file[4];
    u32 flags = (u32)file[8] | ((u32)file[9]<<8) | ((u32)file[10]<<16) | ((u32)file[11]<<24);
    u32 code_addr = (u32)file[44] | ((u32)file[45]<<8) | ((u32)file[46]<<16) | ((u32)file[47]<<24);
    u32 code_size = (u32)file[48] | ((u32)file[49]<<8) | ((u32)file[50]<<16) | ((u32)file[51]<<24);
    u32 state_addr = (u32)file[52] | ((u32)file[53]<<8) | ((u32)file[54]<<16) | ((u32)file[55]<<24);
    u32 state_size = (u32)file[56] | ((u32)file[57]<<8) | ((u32)file[58]<<16) | ((u32)file[59]<<24);
    u32 hooks = (u32)file[60] | ((u32)file[61]<<8) | ((u32)file[62]<<16) | ((u32)file[63]<<24);
    if (ver != 1 || hooks < 1 || hooks > 8 || code_size == 0 || (code_size & 3)) return -3;
    int code_off = 68 + (int)hooks * 40;
    if (code_off + (int)code_size > n) return -4;

    int err = 0;
    /* code */
    for (u32 i = 0; i < code_size; i += 4) {
        u32 w = (u32)file[code_off+i] | ((u32)file[code_off+i+1]<<8) |
                ((u32)file[code_off+i+2]<<16) | ((u32)file[code_off+i+3]<<24);
        if (poke_word(pid, (long)(code_addr + i), w) != 0) err++;
    }
    /* initial state */
    if ((flags & 1) && state_size) {
        int so = code_off + (int)code_size;
        if (so + (int)state_size <= n) {
            for (u32 i = 0; i < state_size; i += 4) {
                u32 w = (u32)file[so+i] | ((u32)file[so+i+1]<<8) |
                        ((u32)file[so+i+2]<<16) | ((u32)file[so+i+3]<<24);
                if (poke_word(pid, (long)(state_addr + i), w) != 0) err++;
            }
        }
    }
    /* hooks */
    for (u32 h = 0; h < hooks; h++) {
        int off = 68 + (int)h * 40;
        u32 target = (u32)file[off] | ((u32)file[off+1]<<8) | ((u32)file[off+2]<<16) | ((u32)file[off+3]<<24);
        u32 psize = (u32)file[off+4] | ((u32)file[off+5]<<8) | ((u32)file[off+6]<<16) | ((u32)file[off+7]<<24);
        if (psize > 16) continue;
        for (u32 i = 0; i < psize; i += 4) {
            u32 w = (u32)file[off+24+i] | ((u32)file[off+24+i+1]<<8) |
                    ((u32)file[off+24+i+2]<<16) | ((u32)file[off+24+i+3]<<24);
            if (poke_word(pid, (long)(target + i), w) != 0) err++;
        }
    }
    int m = 0;
    pstr(out, &m, "mtf2 code="); m += phex(code_addr, out + m);
    pstr(out, &m, " cs="); m += utoa(code_size, out + m);
    pstr(out, &m, " state="); m += phex(state_addr, out + m);
    pstr(out, &m, " ss="); m += utoa(state_size, out + m);
    pstr(out, &m, " hooks="); m += utoa(hooks, out + m);
    pstr(out, &m, " err="); m += utoa((unsigned)err, out + m);
    out[m++] = '\n';
    *outn = m;
    return err ? -5 : 0;
}

static int install_hits_hook(int pid, u32 hook, u32 cave, u32 slot, int *err)
{
    int ok = 0;
    u32 o0 = rd32_mem(pid, hook, &ok);
    u32 o1 = rd32_mem(pid, hook + 4, &ok);
    u32 o2 = rd32_mem(pid, hook + 8, &ok);
    if (!ok) { *err = -1; return -1; }
    unsigned char buf[120];
    for (int i = 0; i < 120; i++) buf[i] = stubHits[i];
    *(u32 *)(buf + 0x40) = o0;
    *(u32 *)(buf + 0x44) = o1;
    *(u32 *)(buf + 0x48) = o2;
    *(u32 *)(buf + 0x54) = slot;
    *(u32 *)(buf + 0x60) = (hook + 12u) | 1u;
    for (int i = 0; i < 120; i += 4) {
        u32 w = (u32)buf[i] | ((u32)buf[i+1]<<8) | ((u32)buf[i+2]<<16) | ((u32)buf[i+3]<<24);
        if (poke_word(pid, (long)(cave + i), w) != 0) (*err)++;
    }
    if (poke_word(pid, (long)hook, 0x47184b01u) != 0) (*err)++;
    if (poke_word(pid, (long)(hook + 4), 0u) != 0) (*err)++;
    if (poke_word(pid, (long)(hook + 8), cave | 1u) != 0) (*err)++;
    return (*err) ? -1 : 0;
}

static int install_pure_hook(int pid, u32 hook, u32 cave, int *err)
{
    int ok = 0;
    u32 o0 = rd32_mem(pid, hook, &ok);
    u32 o1 = rd32_mem(pid, hook + 4, &ok);
    u32 o2 = rd32_mem(pid, hook + 8, &ok);
    if (!ok) { *err = -1; return -1; }
    if (rd32_mem(pid, cave, &ok) != 0 || !ok) { *err = -2; return -1; }
    u32 words[6];
    words[0] = o0; words[1] = o1; words[2] = o2;
    words[3] = 0xc004f8dfu;          /* ldr.w ip, [pc, #4] */
    words[4] = 0x476046c0u;          /* nop; bx ip (was bx lr - bug) */
    words[5] = (hook + 12u) | 1u;
    for (int i = 0; i < 6; i++) if (poke_word(pid, (long)(cave + i*4), words[i]) != 0) (*err)++;
    if (poke_word(pid, (long)hook, 0x47184b01u) != 0) (*err)++;
    if (poke_word(pid, (long)(hook + 4), 0u) != 0) (*err)++;
    if (poke_word(pid, (long)(hook + 8), cave | 1u) != 0) (*err)++;
    return (*err) ? -1 : 0;
}

static int install_cave_hook(int pid, u32 hook, u32 cave, const unsigned char *tpl, int id, int *err)
{
    int ok = 0;
    u32 o0 = rd32_mem(pid, hook, &ok);
    u32 o1 = rd32_mem(pid, hook + 4, &ok);
    u32 o2 = rd32_mem(pid, hook + 8, &ok);
    if (!ok) { *err = -1; return -1; }
    if (rd32_mem(pid, cave, &ok) != 0 || !ok) { *err = -2; return -1; }   /* cave must be zero */

    unsigned char buf[104];
    for (int i = 0; i < 104; i++) buf[i] = tpl[i];
    *(u32 *)(buf + 0x28) = o0;
    *(u32 *)(buf + 0x2c) = o1;
    *(u32 *)(buf + 0x30) = o2;
    *(u32 *)(buf + 0x64) = (hook + 12u) | 1u;

    for (int i = 0; i < 104; i += 4) {
        u32 w = (u32)buf[i] | ((u32)buf[i+1]<<8) | ((u32)buf[i+2]<<16) | ((u32)buf[i+3]<<24);
        if (poke_word(pid, (long)(cave + i), w) != 0) (*err)++;
    }
    if (poke_word(pid, (long)hook, 0x47184b01u) != 0) (*err)++;        /* ldr r3,[pc,#4]; bx r3 */
    if (poke_word(pid, (long)(hook + 4), 0u) != 0) (*err)++;
    if (poke_word(pid, (long)(hook + 8), cave | 1u) != 0) (*err)++;
    return 0;
}

static int freeze_tries;

static int freeze_tries;

static int freeze_tries;

static int freeze_threads(int pid, int *tids, int *count)
{
    /* Only the main thread is needed: we change its registers and call into
     * libc; freezing 180+ threads took ~13.7 s on hardware and tripped the
     * camera watchdog (wdt.timeout=500). */
    tids[0] = pid;
    *count = 1;
    freeze_tries = 1;
    if (sc4(SYS_PTRACE, PTRACE_ATTACH, pid, 0, 0) != 0) return -3;
    int st = 0, stopped = 0;
    for (int k = 0; k < 600; k++) {
        long w = sc4(SYS_WAIT4, pid, (long)&st, __WALL | 1, 0);
        if (w == pid) { if ((st & 0xff) == 0x7f) stopped = 1; break; }
        if (w < 0) break;
        struct { long s, n; } ts = {0, 5000000};
        sc3(SYS_NANOSLEEP, (long)&ts, 0, 0);
    }
    if (!stopped) { sc4(SYS_PTRACE, PTRACE_DETACH, pid, 0, 0); return -4; }
    return 0;
}

static void unfreeze_threads(const int *tids, int count)
{
    for (int i = 0; i < count; i++) sc4(SYS_PTRACE, PTRACE_DETACH, tids[i], 0, 0);
}

static int poke_word(int pid,long a,u32 w){return (int)sc4(SYS_PTRACE,PTRACE_POKETEXT,pid,a,(long)w);}

static struct { long r[18]; } regs;


static int consume_go_file(void);
static void stage_log(const char *tag, int v);

static int read_num_file(const char *path)
{
    long fd = sc3(SYS_OPEN, (long)path, 0, 0);
    if (fd < 0) return -1;
    char b[8]; long r = sc3(SYS_READ, fd, (long)b, sizeof(b) - 1);
    sc1(SYS_CLOSE, fd);
    if (r <= 0) return 0;
    int v = 0;
    for (long i = 0; i < r; i++) { if (b[i] >= '0' && b[i] <= '9') v = v * 10 + (b[i]-'0'); else break; }
    return v;
}

static void write_str_file(const char *path, const char *s, int len)
{
    long fd = sc3(SYS_OPEN, (long)path, 1 | 0100 | 01000, 0644);
    if (fd < 0) return;
    sc3(SYS_WRITE, fd, (long)s, len);
    sc1(SYS_CLOSE, fd);
}


static unsigned long read_upsec(void)
{
    char b[64];
    int n = read_whole("/proc/uptime", b, sizeof(b) - 1);
    if (n <= 0) return 0;
    unsigned long v = 0; int seen = 0;
    for (int i = 0; i < n; i++) {
        if (b[i] >= '0' && b[i] <= '9') { v = v * 10 + (unsigned long)(b[i]-'0'); seen = 1; }
        else break;
    }
    return seen ? v : 0;
}

static int ok_matches_boot(unsigned long bt)
{
    if (!bt) return 0;
    long fd = sc3(SYS_OPEN, (long)"/log/a6400_ok", 0, 0);
    if (fd < 0) return 0;
    char b[24]; long r = sc3(SYS_READ, fd, (long)b, sizeof(b) - 1);
    sc1(SYS_CLOSE, fd);
    if (r <= 0) return 0;
    unsigned long v = 0;
    for (long i = 0; i < r; i++) { if (b[i] >= '0' && b[i] <= '9') v = v * 10 + (unsigned long)(b[i]-'0'); else break; }
    if (v == 0) return 0;                    /* 0 means "no valid marker" */
    return (bt >= v) && (bt - v < 3600ul);
}

static int auto_gate(void)
{
    if (consume_go_file()) return 1;              /* manual one-shot token */
    if (!self_is("orb-server")) return 0;
    long fd = sc3(SYS_OPEN, (long)"/log/a6400_auto", 0, 0);
    if (fd < 0) return 0;                          /* auto disabled */
    sc1(SYS_CLOSE, fd);
    unsigned long up = read_upsec();
    stage_log("up", (int)up);
    if (up && ok_matches_boot(up)) return 0;      /* already injected this boot */
    int tries = read_num_file("/log/a6400_attempts");
    if (tries < 0) tries = 0;
    if (tries >= 3) return 0;                      /* crash-loop guard */
    char nb[8]; int n = utoa((unsigned)(tries + 1), nb); nb[n++] = 0x0a;
    write_str_file("/log/a6400_attempts", nb, n);
    return 1;
}

static void stage_log(const char *tag, int v);
static int wif_trap(int st){ return ((st & 0xff) == 0x7f) && (((st >> 8) & 0xff) == 5); }

static int call_thumb(int pid, u32 addr, u32 a0, u32 a1, long trap, int *st, u32 *ret, int arm)
{
    if (sc4(SYS_PTRACE,PTRACE_GETREGS,pid,0,(long)regs.r)!=0) return -1;
    long saved[18]; for(int i=0;i<18;i++) saved[i]=regs.r[i];
    stage_log("cpsr0",(int)saved[16]);
    stage_log("sp0",(int)saved[13]);
    regs.r[13] &= ~7u;                       /* ARM EABI 8-byte stack alignment */
    regs.r[16] = arm ? 0x10u : 0x30u;        /* clean User mode (+T), no IT/flags */
    if (arm) { regs.r[15] = addr & ~1u; regs.r[14] = trap & ~1u; }
    else     { regs.r[15] = addr | 1u;  regs.r[14] = trap | 1u;  }
    regs.r[0]=a0; regs.r[1]=a1;
    stage_log("sp1",(int)regs.r[13]);
    int ok = 0;
    if (sc4(SYS_PTRACE,PTRACE_SETREGS,pid,0,(long)regs.r)==0) {
        sc4(SYS_PTRACE,PTRACE_CONT,pid,0,0);
        if (sc4(SYS_WAIT4,pid,(long)st,0,0)==pid) ok=1;
    }
    if (ok) { if (sc4(SYS_PTRACE,PTRACE_GETREGS,pid,0,(long)regs.r)==0) *ret=(u32)regs.r[0]; }
    sc4(SYS_PTRACE,PTRACE_SETREGS,pid,0,(long)saved);
    return ok?0:-1;
}

/* Default-off, one-shot arming gate (docs/21 §6 lessons 1-2): the
 * injector must not act unless something has explicitly armed it for
 * this boot, and the arming token must be consumed (deleted) before any
 * injection attempt, so a crash -> reboot loop cannot re-arm itself.
 * Absence of the file, or any open/read failure, means "not armed" and
 * the constructor returns immediately without touching im.elf at all. */
static int consume_go_file(void)
{
    const char *path = "/log/a6400_go";
    long fd = sc3(SYS_OPEN, (long)path, 0, 0);
    if (fd < 0) return 0;
    char b[4];
    long r = sc3(SYS_READ, fd, (long)b, sizeof(b));
    sc1(SYS_CLOSE, fd);
    sc1(SYS_UNLINK, (long)path);
    return (r > 0 && b[0] == '1');
}


static void stage_log(const char *tag, int v)
{
    char b[64]; int n = 0;
    while (*tag && n < 40) b[n++] = *tag++;
    b[n++] = '=';
    n += utoa((unsigned)v, b + n);
    b[n++] = 0x0a;
    long fd = sc3(SYS_OPEN, (long)"/tmp/a6400_call_v51.log", 1 | 0100 | 02000, 0644);
    if (fd >= 0) { sc3(SYS_WRITE, fd, (long)b, n); sc1(SYS_CLOSE, fd); }
}

__attribute__((constructor)) static void a6400_call(void)
{
    /* Check the host process BEFORE touching the arming token: dozens of
     * processes load this same preload during boot (E05), and consuming
     * (deleting) the token from the wrong one would starve the intended
     * host (orb-server / WS_SubProcess.e) of its own arming signal. */
    if (!self_is("orb-server") && !self_is("WS_SubProcess.e")) return;
    if (!auto_gate()) return;
    stage_log("armed", (int)sc1(SYS_GETPID, 0));
    int self=(int)sc1(SYS_GETPID,0);
    char hc[32]; int hn=read_file("/proc/self/comm", hc, sizeof(hc)-1);
    if(hn<0)hn=0; hc[hn]=0; for(int i=0;i<hn;i++) if(hc[i]==0x0a) hc[i]=0;
    int pid=find_imelf(self);
    stage_log("pid", pid);
    if(pid<=0) return;
    if(take_lock((int)sc1(SYS_GETPID,0))!=0) { stage_log("lock", -1); return; }
    stage_log("lock", 0);


    int mlen=0; int lcnt=0;
    for (int i = 0; i < 60; i++) {
        lcnt = maps_stat(pid, "libObj", &mlen);
        if (lcnt > 0) break;
        sleep_ms(250);
    }
    u32 lb=maps_base(pid,"libObj.so");
    u32 dl=maps_base(pid,"libdl");
    unsigned char out[160]; int n=0;
    pstr((char*)out,&n,"call v51-auto-uptime2 host="); for(int i=0;i<hn && i<20;i++) out[n++]=(unsigned char)hc[i];
    pstr((char*)out,&n," pid="); n+=utoa((unsigned)pid,(char*)out+n);
    pstr((char*)out,&n," lb="); n+=phex(lb,(char*)out+n);
    pstr((char*)out,&n," dl="); n+=phex(dl,(char*)out+n);
    pstr((char*)out,&n," ml="); n+=utoa((unsigned)mlen,(char*)out+n);
    pstr((char*)out,&n," cl="); n+=utoa((unsigned)lcnt,(char*)out+n);

    int rc=9, st=0, st2=0, st3=0; u32 h=0,f=0,r=0; int arm=0; int e_dl=0,e_ds=0; int tids[512]; int tn=0;
    if(lb&&dl){
        int eM = 99, mn2 = 0;
        char mout[160];
        unsigned long t0 = now_ms();
        int fr = freeze_threads(pid, tids, &tn);
        stage_log("freeze", fr); stage_log("ms0", (int)t0);
        if (fr == 0) {
            eM = load_mtf2(pid, "/log/mtf2.mod", mout, &mn2);
            stage_log("eM", eM);
            unfreeze_threads(tids, tn);
            stage_log("ms1", (int)now_ms());
            stage_log("unfrozen", 0);
            if (mn2 > 0) { sc3(SYS_WRITE, 1, (long)mout, mn2); }
            rc = (eM == 0) ? 0 : 7;
        } else { rc = 4; }
    }
    pstr((char*)out,&n," e_dl="); n+=utoa((unsigned)(e_dl<0?99:e_dl),(char*)out+n);
    pstr((char*)out,&n," e_ds="); n+=utoa((unsigned)(e_ds<0?99:e_ds),(char*)out+n);
    pstr((char*)out,&n," th="); n+=utoa((unsigned)tn,(char*)out+n);
    pstr((char*)out,&n," h="); n+=phex(h,(char*)out+n);
    pstr((char*)out,&n," f="); n+=phex(f,(char*)out+n);
    pstr((char*)out,&n," r="); n+=phex(r,(char*)out+n);
    pstr((char*)out,&n," st="); n+=phex((unsigned)st,(char*)out+n);
    pstr((char*)out,&n," st2="); n+=phex((unsigned)st2,(char*)out+n);
    pstr((char*)out,&n," st3="); n+=phex((unsigned)st3,(char*)out+n);
    pstr((char*)out,&n," rc="); n+=utoa((unsigned)rc,(char*)out+n);
    pstr((char*)out,&n," arm="); n+=utoa((unsigned)arm,(char*)out+n);
    out[n++]='\n';
    if(rc==0){
        write_str_file("/log/a6400_attempts","0\n",2);
        char ob[24]; int on=0; unsigned long up2=read_upsec();
        on += utoa((unsigned)up2, ob+on); ob[on++]='\n';
        write_str_file("/log/a6400_ok", ob, on);
    }
    long ofd=sc3(SYS_OPEN,(long)"/tmp/a6400_call_v51.log",1|0100|02000,0644);
    if(ofd>=0){sc3(SYS_WRITE,ofd,(long)out,n);sc1(SYS_CLOSE,ofd);}
    sc3(SYS_WRITE,1,(long)out,n);
}
