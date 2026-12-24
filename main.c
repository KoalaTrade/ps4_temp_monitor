#include <stdint.h>
#include <stddef.h>

#define SENSOR_INTERVAL  15
#define DEFAULT_INTERVAL 30
#define LOCK_FILE        "/user/temp/ps4_temp_monitor.run"

static inline long sys(long n, long a1, long a2, long a3, long a4, long a5, long a6) {
    long ret;
    register long r10 __asm__("r10") = a4, r8 __asm__("r8") = a5, r9 __asm__("r9") = a6;
    __asm__ volatile("syscall\n\tjnc 1f\n\tmov $-1, %%rax\n1:" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
    return ret;
}

typedef struct {
    int type, reqId, priority, msgId, targetId, userId, unk1, unk2, appId, errorNum, unk3;
    unsigned char useIconImageUri;
    char message[1024], iconUri[1024], unk[1024];
} OrbisNotificationRequest;

static void add_str(char *d, int *p, const char *s) { while (*s) d[(*p)++] = *s++; d[*p] = 0; }
static void add_int(char *d, int *p, int v) {
    char t[12]; int i = 0;
    if (v <= 0) { d[(*p)++] = '0'; d[*p] = 0; return; }
    while (v > 0) { t[i++] = '0' + (v % 10); v /= 10; }
    while (i > 0) d[(*p)++] = t[--i];
    d[*p] = 0;
}

static void notify(const char *text) {
    OrbisNotificationRequest r;
    for (size_t i = 0; i < sizeof(r); i++) ((char *)&r)[i] = 0;
    r.useIconImageUri = 1; r.targetId = -1;
    int p = 0; add_str(r.message, &p, text);
    p = 0; add_str(r.iconUri, &p, "cxml://psnotification/tex_icon_system");
    int fd = (int)sys(5, (long)"/dev/notification0", 1, 0, 0, 0, 0);
    if (fd >= 0) { sys(4, fd, (long)&r, sizeof(r), 0, 0, 0); sys(6, fd, 0, 0, 0, 0, 0); }
}

static int get_interval(void) {
    const char *paths[5] = {
        "/mnt/usb0/ps4_temp_monitor.ini",
        "/mnt/usb1/ps4_temp_monitor.ini",
        "/data/ps4_temp_monitor/ps4_temp_monitor.ini",
        "/data/ps4_temp_monitor/temp_monitor.ini",
        "/data/ps4_temp_monitor.ini"
    };
    char b[512];
    for (int k = 0; k < 5; k++) {
        int fd = (int)sys(5, (long)paths[k], 0, 0, 0, 0, 0);
        if (fd >= 0) {
            long n = sys(3, fd, (long)b, sizeof(b) - 1, 0, 0, 0);
            sys(6, fd, 0, 0, 0, 0, 0);
            int comment = 0;
            for (long i = 0; i + 9 < n; i++) {
                if (b[i] == '#') comment = 1;
                if (b[i] == '\n' || b[i] == '\r') { comment = 0; continue; }
                if (!comment && b[i]=='i'&&b[i+1]=='n'&&b[i+2]=='t'&&b[i+3]=='e'&&b[i+4]=='r'&&b[i+5]=='v'&&b[i+6]=='a'&&b[i+7]=='l') {
                    const char *s = &b[i + 8];
                    while (*s == ' ' || *s == '\t') s++;
                    if (*s == '=') {
                        s++;
                        while (*s == ' ' || *s == '\t') s++;
                        int v = 0;
                        if (*s >= '0' && *s <= '9') {
                            while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
                            if (v == 0 || v >= 15) return v;
                        }
                    }
                }
            }
        }
    }
    return DEFAULT_INTERVAL;
}

static int get_temp(int *t) {
    int fd = (int)sys(5, (long)"/dev/sbi", 0, 0, 0, 0, 0);
    if (fd < 0) return -1;
    int r = (int)sys(54, fd, 0x4004A501UL, (long)t, 0, 0, 0);
    sys(6, fd, 0, 0, 0, 0, 0);
    return r;
}

static int in_game_now(void) {
    int fd = (int)sys(5, (long)"/mnt/sandbox", 0x00020000, 0, 0, 0, 0);
    if (fd < 0) return 0;
    char buf[2048];
    long n = sys(272, fd, (long)buf, sizeof(buf), 0, 0, 0);
    sys(6, fd, 0, 0, 0, 0, 0);
    for (long off = 0; off + 8 < n; ) {
        unsigned short reclen = *(unsigned short *)(buf + off + 4);
        if (reclen == 0) break;
        const char *name = buf + off + 8;
        if ((name[0]=='C'&&name[1]=='U'&&name[2]=='S'&&name[3]=='A') ||
            (name[0]=='P'&&(name[1]=='L'||name[1]=='C'))) return 1;
        off += reclen;
    }
    return 0;
}

static const char *status(int t) {
    return (t < 70) ? "Optimal" : (t < 76) ? "Normal" : (t < 82) ? "Warm" : "Critical";
}

int main(void) {
    int fd = (int)sys(5, (long)LOCK_FILE, 0, 0, 0, 0, 0);
    if (fd >= 0) { sys(6, fd, 0, 0, 0, 0, 0); sys(10, (long)LOCK_FILE, 0, 0, 0, 0, 0); notify("PS4 Temp Monitor stopped\nby KoalaTrade"); return 0; }
    fd = (int)sys(5, (long)LOCK_FILE, 0x601, 0666, 0, 0, 0);
    if (fd >= 0) sys(6, fd, 0, 0, 0, 0, 0);

    int interval = get_interval(), t = 0, max = 0, active = 0, marked20 = 0, p = 0;
    long sum = 0, n = 0, start = 0, last = 0; char msg[128];
    struct { long s, u; } tv; struct { long s, ns; } ts = {SENSOR_INTERVAL, 0};

    if (get_temp(&t) != 0) { sys(10, (long)LOCK_FILE, 0, 0, 0, 0, 0); notify("Error reading /dev/sbi"); return 1; }
    add_str(msg, &p, "Temp: "); add_int(msg, &p, t); add_str(msg, &p, " °C ("); add_str(msg, &p, status(t)); add_str(msg, &p, ")");
    if (interval == 0) { msg[p++] = 10; add_str(msg, &p, "Silent mode"); } else { add_str(msg, &p, " | Every "); add_int(msg, &p, interval); add_str(msg, &p, "s"); }
    msg[p++] = 10; add_str(msg, &p, "by KoalaTrade");
    notify(msg);

    sys(116, (long)&tv, 0, 0, 0, 0, 0); last = tv.s;

    while ((fd = (int)sys(5, (long)LOCK_FILE, 0, 0, 0, 0, 0)) >= 0) {
        sys(6, fd, 0, 0, 0, 0, 0);
        int g = in_game_now();
        sys(116, (long)&tv, 0, 0, 0, 0, 0);
        if (get_temp(&t) == 0) {
            if (g) {
                if (!active) {
                    active = 1; marked20 = 0; max = 0; sum = 0; n = 0; start = last = tv.s; p = 0;
                    add_str(msg, &p, "Game started | "); add_int(msg, &p, t); add_str(msg, &p, " °C ("); add_str(msg, &p, status(t)); add_str(msg, &p, ")");
                    notify(msg);
                }
                if (t > max) max = t; sum += t; n++;
                if (interval > 0 && tv.s - last >= interval) {
                    last = tv.s; p = 0;
                    int mins = (int)((tv.s - start) / 60);
                    add_int(msg, &p, t); add_str(msg, &p, " °C ("); add_str(msg, &p, status(t)); add_str(msg, &p, ")");
                    if (!marked20 && mins >= 20) { marked20 = 1; add_str(msg, &p, " | Session: 20 min"); }
                    notify(msg);
                }
            } else if (active) {
                active = 0; last = tv.s; p = 0;
                add_str(msg, &p, "Max: "); add_int(msg, &p, max);
                add_str(msg, &p, " °C | Avg: "); add_int(msg, &p, n ? (int)(sum/n) : t);
                add_str(msg, &p, " °C"); msg[p++] = 10; add_str(msg, &p, "Session: "); add_int(msg, &p, (int)((tv.s - start)/60)); add_str(msg, &p, " min");
                notify(msg);
            } else if (interval > 0 && tv.s - last >= interval) {
                last = tv.s; p = 0;
                add_str(msg, &p, "Menu: "); add_int(msg, &p, t); add_str(msg, &p, " °C ("); add_str(msg, &p, status(t)); add_str(msg, &p, ")");
                notify(msg);
            }
        }
        sys(240, (long)&ts, 0, 0, 0, 0, 0);
    }
    return 0;
}
