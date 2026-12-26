#include <stdint.h>
#include <stddef.h>

#define SENSOR_INTERVAL  15
#define DEFAULT_INTERVAL 30
#define DEFAULT_PORT     8080
#define MAX_HISTORY      12
#define TITLE_MAX        48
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

struct sockaddr_in { uint8_t sin_len, sin_family; uint16_t sin_port; uint32_t sin_addr; char sin_zero[8]; };
struct pollfd { int fd; short events, revents; };
typedef struct { char title[TITLE_MAX]; int max_t, avg_t, mins; } GameLog;

static void add_str(char *d, int *p, const char *s) { while (*s) d[(*p)++] = *s++; d[*p] = 0; }
static void add_json_str(char *d, int *p, const char *s) {
    while (*s) {
        char c = *s++;
        if (c == 34 || c == 92) { d[(*p)++] = 92; d[(*p)++] = c; }
        else if ((unsigned char)c >= 32) { d[(*p)++] = c; }
    }
    d[*p] = 0;
}
static void add_int(char *d, int *p, int v) {
    char t[12]; int i = 0;
    if (v <= 0) { d[(*p)++] = 48; d[*p] = 0; return; }
    while (v > 0) { t[i++] = 48 + (v % 10); v /= 10; }
    while (i > 0) d[(*p)++] = t[--i];
    d[*p] = 0;
}
static void add_ip(char *d, int *p, uint32_t ip) {
    uint8_t *b = (uint8_t *)&ip;
    for (int i = 0; i < 4; i++) { if (i) d[(*p)++] = 46; add_int(d, p, b[i]); }
}
static void copy_str(char *dst, const char *src, int max) {
    int i = 0; while (src[i] && i < max - 1) { dst[i] = src[i]; i++; } dst[i] = 0;
}
static uint16_t htons_u16(uint16_t x) { return (uint16_t)((x << 8) | (x >> 8)); }

static void notify(const char *text) {
    OrbisNotificationRequest r;
    for (size_t i = 0; i < sizeof(r); i++) ((char *)&r)[i] = 0;
    r.useIconImageUri = 1; r.targetId = -1;
    int p = 0; add_str(r.message, &p, text);
    p = 0; add_str(r.iconUri, &p, "cxml://psnotification/tex_icon_system");
    int fd = (int)sys(5, (long)"/dev/notification0", 1, 0, 0, 0, 0);
    if (fd >= 0) { sys(4, fd, (long)&r, sizeof(r), 0, 0, 0); sys(6, fd, 0, 0, 0, 0, 0); }
}

static int get_ini_interval(void) {
    const char *paths[5] = {
        "/mnt/usb0/ps4_temp_monitor.ini", "/mnt/usb1/ps4_temp_monitor.ini",
        "/data/ps4_temp_monitor/ps4_temp_monitor.ini", "/data/ps4_temp_monitor/temp_monitor.ini",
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
                if (b[i] == 35) comment = 1;
                if (b[i] == 10 || b[i] == 13) { comment = 0; continue; }
                if (!comment && b[i]==105&&b[i+1]==110&&b[i+2]==116&&b[i+3]==101&&b[i+4]==114&&b[i+5]==118&&b[i+6]==97&&b[i+7]==108) {
                    const char *s = &b[i + 8];
                    while (*s == 32 || *s == 9) s++;
                    if (*s == 61) {
                        s++;
                        while (*s == 32 || *s == 9) s++;
                        if (*s == 97 || *s == 65) return -1;
                        if (*s >= 48 && *s <= 57) {
                            int v = 0;
                            while (*s >= 48 && *s <= 57) v = v * 10 + (*s++ - 48);
                            if (v == 0 || v >= 15) return v;
                        }
                    }
                }
            }
        }
    }
    return -1;
}
static int get_temp(int *t) {
    int fd = (int)sys(5, (long)"/dev/sbi", 0, 0, 0, 0, 0);
    if (fd < 0) return -1;
    int r = (int)sys(54, fd, 0x4004A501UL, (long)t, 0, 0, 0);
    sys(6, fd, 0, 0, 0, 0, 0);
    return r;
}

static int try_read_sfo(const char *path, char *out) {
    int fd = (int)sys(5, (long)path, 0, 0, 0, 0, 0);
    if (fd < 0) return 0;
    unsigned char sfo[16384];
    long n = sys(3, fd, (long)sfo, sizeof(sfo), 0, 0, 0);
    sys(6, fd, 0, 0, 0, 0, 0);
    if (n < 20 || sfo[0] != 0 || sfo[1] != 80 || sfo[2] != 83 || sfo[3] != 70) return 0;
    uint32_t ktbl = *(uint32_t *)(sfo + 8), dtbl = *(uint32_t *)(sfo + 12), cnt = *(uint32_t *)(sfo + 16);
    if (cnt > 256 || 20 + cnt * 16 > (uint32_t)n) return 0;
    for (uint32_t i = 0; i < cnt; i++) {
        uint8_t *e = sfo + 20 + i * 16;
        uint16_t koff = *(uint16_t *)e; uint32_t dlen = *(uint32_t *)(e + 4), doff = *(uint32_t *)(e + 12);
        if (ktbl + koff + 6 <= (uint32_t)n && dtbl + doff + dlen <= (uint32_t)n) {
            const char *k = (const char *)(sfo + ktbl + koff);
            if (k[0]==84&&k[1]==73&&k[2]==84&&k[3]==76&&k[4]==69&&(k[5]==0||k[5]==95)&&dlen>1) {
                const char *v = (const char *)(sfo + dtbl + doff);
                if (v[0]) {
                    int j = 0;
                    while (j < (int)dlen - 1 && j < TITLE_MAX - 1 && v[j]) { out[j] = (v[j]==10||v[j]==13) ? 32 : v[j]; j++; }
                    out[j] = 0; return 1;
                }
            }
        }
    }
    return 0;
}

static void resolve_game_title(const char *full_dir, const char *cusa_id, char *out) {
    copy_str(out, cusa_id, TITLE_MAX);
    char path[128]; int p = 0;
    add_str(path, &p, "/user/appmeta/"); add_str(path, &p, cusa_id); add_str(path, &p, "/param.sfo");
    if (try_read_sfo(path, out)) return;
    p = 0; add_str(path, &p, "/system_data/priv/appmeta/"); add_str(path, &p, cusa_id); add_str(path, &p, "/param.sfo");
    if (try_read_sfo(path, out)) return;
    p = 0; add_str(path, &p, "/mnt/sandbox/pfsmnt/"); add_str(path, &p, cusa_id); add_str(path, &p, "-app0/sce_sys/param.sfo");
    if (try_read_sfo(path, out)) return;
    p = 0; add_str(path, &p, "/mnt/sandbox/"); add_str(path, &p, full_dir); add_str(path, &p, "/app0/sce_sys/param.sfo");
    try_read_sfo(path, out);
}

static int in_game_now(char *title_out) {
    int fd = (int)sys(5, (long)"/mnt/sandbox", 0x00020000, 0, 0, 0, 0);
    if (fd < 0) return 0;
    char buf[2048];
    long n = sys(272, fd, (long)buf, sizeof(buf), 0, 0, 0);
    sys(6, fd, 0, 0, 0, 0, 0);
    for (long off = 0; off + 8 < n; ) {
        unsigned short reclen = *(unsigned short *)(buf + off + 4);
        if (reclen == 0) break;
        const char *name = buf + off + 8;
        if ((name[0]==67&&name[1]==85&&name[2]==83&&name[3]==65) || (name[0]==80&&(name[1]==76||name[1]==67))) {
            if (title_out) {
                char id[16]; int k = 0;
                while (name[k] && name[k] != 95 && k < 15) { id[k] = name[k]; k++; }
                id[k] = 0; resolve_game_title(name, id, title_out);
            }
            return 1;
        }
        off += reclen;
    }
    return 0;
}

static const char *status(int t) { return (t < 70) ? "Optimal" : (t < 76) ? "Normal" : (t <= 85) ? "Warm" : "Critical"; }

static uint32_t get_local_ip(void) {
    int s = (int)sys(97, 2, 2, 0, 0, 0, 0);
    if (s < 0) return 0;
    char buf[1024];
    struct { int len; void *buf; } ifc = { sizeof(buf), buf };
    uint32_t ip = 0;
    if (sys(54, s, 0xC0106924UL, (long)&ifc, 0, 0, 0) == 0) {
        int off = 0;
        while (off + 32 <= ifc.len) {
            uint8_t sa_len = (uint8_t)buf[off + 16];
            uint8_t sa_fam = (uint8_t)buf[off + 17];
            int step = 16 + (sa_len > 16 ? sa_len : 16);
            if (sa_fam == 2) {
                uint32_t addr = *(uint32_t *)(buf + off + 20);
                if (addr != 0 && (addr & 0xFF) != 127 && (addr & 0xFFFF) != 0xFEA9) { ip = addr; break; }
            }
            off += step;
        }
    }
    sys(6, s, 0, 0, 0, 0, 0);
    return ip;
}

static int start_web_server(int port) {
    int s = (int)sys(97, 2, 1, 0, 0, 0, 0);
    if (s < 0) return -1;
    int opt = 1; sys(105, s, 0xffff, 0x0004, (long)&opt, sizeof(opt), 0); sys(105, s, 0xffff, 0x0200, (long)&opt, sizeof(opt), 0);
    struct sockaddr_in addr;
    for (size_t i = 0; i < sizeof(addr); i++) ((char *)&addr)[i] = 0;
    addr.sin_len = sizeof(addr); addr.sin_family = 2; addr.sin_port = htons_u16((uint16_t)port);
    if (sys(104, s, (long)&addr, sizeof(addr), 0, 0, 0) < 0 || sys(106, s, 4, 0, 0, 0, 0) < 0) {
        sys(6, s, 0, 0, 0, 0, 0); return -1;
    }
    return s;
}
static const char HTML_PAGE[] =
"HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store, no-cache\r\nConnection: close\r\n\r\n"
"<!DOCTYPE html><html><head><meta charset=utf-8><meta name=viewport content=width=device-width,initial-scale=1>"
"<title>PS4 Temp Monitor</title><style>"
"*{box-sizing:border-box;margin:0;padding:0}body{font-family:-apple-system,system-ui,sans-serif;background:#0b0e14;color:#f1f5f9;display:flex;justify-content:center;padding:18px}"
".w{width:100%;max-width:440px}.c{border-radius:20px;padding:26px 20px;text-align:center;transition:background .4s;box-shadow:0 10px 25px rgba(0,0,0,.4)}"
".Optimal{background:linear-gradient(145deg,#075985,#0284c7)}.Normal{background:linear-gradient(145deg,#065f46,#059669)}"
".Warm{background:linear-gradient(145deg,#a16207,#ca8a04)}.Critical{background:linear-gradient(145deg,#7f1d1d,#991b1b)}"
".gm{font-size:16px;font-weight:700;opacity:.95;margin-bottom:6px}"
".t{font-size:68px;font-weight:800;line-height:1;margin:8px 0}.st{display:inline-block;padding:5px 14px;border-radius:99px;background:rgba(0,0,0,.28);font-weight:700;font-size:15px}"
".g{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-top:18px}"
".b{background:rgba(0,0,0,.25);padding:10px 6px;border-radius:12px}.b span{display:block;font-size:11px;opacity:.8;text-transform:uppercase}.b b{font-size:18px}"
"h3{font-size:14px;margin:22px 0 10px;color:#94a3b8;text-transform:uppercase;letter-spacing:.5px}"
"table{width:100%;border-collapse:collapse;background:#151b26;border-radius:14px;overflow:hidden;font-size:13px}"
"th,td{padding:10px 8px;text-align:center;border-bottom:1px solid #1e293b}th{background:#1e293b;color:#cbd5e1}"
"td:first-child,th:first-child{text-align:left;padding-left:14px}"
".ft{text-align:center;margin-top:18px;font-size:12px;color:#64748b}</style></head><body><div class=w>"
"<div id=err style=display:none;background:#7f1d1d;color:#fecaca;padding:10px;border-radius:12px;margin-bottom:12px;text-align:center;font-size:13px;font-weight:700>Connection lost — Reconnecting...</div><div id=card class=c><div id=game class=gm>System Menu</div>"
"<div id=temp class=t>-- °C</div><div id=stat class=st>Loading...</div>"
"<div class=g><div class=b><span>Max</span><b id=max>--</b></div>"
"<div class=b><span>Avg</span><b id=avg>--</b></div>"
"<div class=b><span>Session</span><b id=dur>--</b></div></div></div>"
"<h3>Session History</h3><table><thead><tr><th>Name</th><th>Max</th><th>Avg</th><th>Session</th></tr></thead>"
"<tbody id=hist><tr><td colspan=4 style=text-align:center;color:#64748b>No completed sessions yet</td></tr></tbody></table>"
"<div class=ft>ps4_temp_monitor v2.0 • by KoalaTrade</div></div><script>"
"let fail=0;async function u(){try{let c=new AbortController();setTimeout(()=>c.abort(),1500);let r=await fetch('/api',{signal:c.signal});let d=await r.json();fail=0;document.getElementById('err').style.display='none';"
"document.getElementById('card').className='c '+d.status;"
"document.getElementById('temp').textContent=d.temp+' °C';"
"document.getElementById('stat').textContent=d.status;"
"document.getElementById('game').textContent=d.active?d.title:'System Menu';"
"document.getElementById('max').textContent=d.active?(d.max+' °C'):'--';"
"document.getElementById('avg').textContent=d.active?(d.avg+' °C'):'--';"
"document.getElementById('dur').textContent=d.active?(d.mins+'m'):'--';"
"if(d.hist.length){document.getElementById('hist').innerHTML=d.hist.map(x=>"
"`<tr><td><b>${x.t}</b></td><td>${x.m} °C</td><td>${x.a} °C</td><td>${x.d}m</td></tr>`).join('');}"
"}catch(e){if(++fail>=10)document.getElementById('err').style.display='block';}}u();setInterval(u,2000);</script></body></html>";
static void handle_client(int srv, int temp, int active, const char *title, int max, int avg, int mins, GameLog *hist, int hcount) {
    struct sockaddr_in cli; uint32_t clen = sizeof(cli);
    int c = (int)sys(30, srv, (long)&cli, (long)&clen, 0, 0, 0);
    if (c < 0) return;
    struct { long s, u; } rto = { 2, 0 };
    sys(105, c, 0xffff, 0x1006, (long)&rto, sizeof(rto), 0);
    sys(105, c, 0xffff, 0x1005, (long)&rto, sizeof(rto), 0);
    char req[256]; long r = sys(3, c, (long)req, sizeof(req) - 1, 0, 0, 0);
    if (r > 0) {
        req[r] = 0;
        if (req[0]==71&&req[1]==69&&req[2]==84&&req[3]==32&&req[4]==47&&req[5]==97&&req[6]==112&&req[7]==105) {
            char json[2048]; int p = 0;
            add_str(json, &p, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nCache-Control: no-store, no-cache\r\nConnection: close\r\n\r\n{\"temp\":");
            add_int(json, &p, temp); add_str(json, &p, ",\"status\":\""); add_str(json, &p, status(temp));
            add_str(json, &p, "\",\"active\":"); add_int(json, &p, active);
            add_str(json, &p, ",\"title\":\""); add_json_str(json, &p, title ? title : "Menu");
            add_str(json, &p, "\",\"max\":"); add_int(json, &p, max);
            add_str(json, &p, ",\"avg\":"); add_int(json, &p, avg);
            add_str(json, &p, ",\"mins\":"); add_int(json, &p, mins);
            add_str(json, &p, ",\"hist\":[");
            for (int i = 0; i < hcount; i++) {
                if (i) json[p++] = ',';
                add_str(json, &p, "{\"t\":\""); add_json_str(json, &p, hist[i].title);
                add_str(json, &p, "\",\"m\":"); add_int(json, &p, hist[i].max_t);
                add_str(json, &p, ",\"a\":"); add_int(json, &p, hist[i].avg_t);
                add_str(json, &p, ",\"d\":"); add_int(json, &p, hist[i].mins); json[p++] = '}';
            }
            add_str(json, &p, "]}");
            sys(4, c, (long)json, p, 0, 0, 0);
        } else {
            sys(4, c, (long)HTML_PAGE, sizeof(HTML_PAGE) - 1, 0, 0, 0);
        }
    }
    sys(6, c, 0, 0, 0, 0, 0);
}

int main(void) {
    int fd = (int)sys(5, (long)LOCK_FILE, 0, 0, 0, 0, 0);
    if (fd >= 0) { sys(6, fd, 0, 0, 0, 0, 0); sys(10, (long)LOCK_FILE, 0, 0, 0, 0, 0); notify("PS4 Temp Monitor stopped\nby KoalaTrade"); return 0; }
    fd = (int)sys(5, (long)LOCK_FILE, 0x601, 0666, 0, 0, 0);
    if (fd >= 0) sys(6, fd, 0, 0, 0, 0, 0);

    int ini_iv = get_ini_interval(), t = 0, max = 0, active = 0, marked20 = 0, p = 0, hcount = 0, net_miss = 0, online = 0;
    long sum = 0, n = 0, start = 0, last_popup = 0, last_sensor = 0;
    char msg[160], cur_title[TITLE_MAX] = {0};
    GameLog hist[MAX_HISTORY];
    struct { long s, u; } tv;

    if (get_temp(&t) != 0) { sys(10, (long)LOCK_FILE, 0, 0, 0, 0, 0); notify("Error reading /dev/sbi"); return 1; }

    uint32_t ip = get_local_ip();
    int srv = (ip != 0) ? start_web_server(DEFAULT_PORT) : -1;
    online = (srv >= 0) ? 1 : 0;
    int interval = (ini_iv >= 0) ? ini_iv : (online ? 0 : DEFAULT_INTERVAL);

    add_str(msg, &p, "Temp: "); add_int(msg, &p, t); add_str(msg, &p, " °C ("); add_str(msg, &p, status(t)); add_str(msg, &p, ")");
    if (srv >= 0) {
        msg[p++] = 10; add_str(msg, &p, "Web: http://"); add_ip(msg, &p, ip); add_str(msg, &p, ":"); add_int(msg, &p, DEFAULT_PORT);
        if (interval > 0) { add_str(msg, &p, " | "); add_int(msg, &p, interval); add_str(msg, &p, "s"); }
    } else {
        msg[p++] = 10;
        if (interval == 0) add_str(msg, &p, "Offline | Silent mode");
        else { add_str(msg, &p, "Offline | Alerts every "); add_int(msg, &p, interval); add_str(msg, &p, "s"); }
    }
    msg[p++] = 10; add_str(msg, &p, "by KoalaTrade");
    notify(msg);

    sys(116, (long)&tv, 0, 0, 0, 0, 0); last_popup = last_sensor = tv.s;

    while ((fd = (int)sys(5, (long)LOCK_FILE, 0, 0, 0, 0, 0)) >= 0) {
        sys(6, fd, 0, 0, 0, 0, 0);
        sys(116, (long)&tv, 0, 0, 0, 0, 0);
        if (tv.s - last_sensor >= SENSOR_INTERVAL) {
            last_sensor = tv.s;
            uint32_t cur_ip = get_local_ip();
            if (cur_ip == 0) {
                if (online && ++net_miss >= 2) {
                    online = 0; ip = 0;
                    if (srv >= 0) { sys(6, srv, 0, 0, 0, 0, 0); srv = -1; }
                    if (ini_iv < 0) interval = DEFAULT_INTERVAL;
                    p = 0; add_str(msg, &p, "Connection lost | ");
                    if (interval == 0) add_str(msg, &p, "Silent mode");
                    else { add_str(msg, &p, "Alerts every "); add_int(msg, &p, interval); add_str(msg, &p, "s"); }
                    notify(msg);
                }
            } else {
                net_miss = 0;
                if (!online || cur_ip != ip) {
                    if (srv >= 0) { sys(6, srv, 0, 0, 0, 0, 0); srv = -1; }
                    srv = start_web_server(DEFAULT_PORT);
                    if (srv >= 0) {
                        int was_off = !online;
                        online = 1; ip = cur_ip;
                        if (ini_iv < 0) interval = 0;
                        if (was_off) {
                            p = 0; add_str(msg, &p, "Connection restored\nWeb: http://"); add_ip(msg, &p, cur_ip); add_str(msg, &p, ":"); add_int(msg, &p, DEFAULT_PORT);
                            notify(msg);
                        }
                    }
                }
            }
            char detected[TITLE_MAX] = {0};
            int g = in_game_now(detected);
            if (get_temp(&t) == 0) {
                if (g) {
                    if (!active) {
                        active = 1; marked20 = 0; max = t; sum = t; n = 1; start = last_popup = tv.s; p = 0;
                        copy_str(cur_title, detected, TITLE_MAX);
                        add_str(msg, &p, "Game started | "); add_int(msg, &p, t); add_str(msg, &p, " °C ("); add_str(msg, &p, status(t)); add_str(msg, &p, ")");
                        notify(msg);
                    } else { if (t > max) max = t; sum += t; n++; }
                    int mins = (int)((tv.s - start) / 60);
                    if (interval > 0 && tv.s - last_popup >= interval) {
                        last_popup = tv.s; p = 0;
                        add_int(msg, &p, t); add_str(msg, &p, " °C ("); add_str(msg, &p, status(t)); add_str(msg, &p, ")");
                        if (!marked20 && mins >= 20) { marked20 = 1; add_str(msg, &p, " | Session: 20 min"); }
                        notify(msg);
                    } else if (interval == 0 && !marked20 && mins >= 20) {
                        marked20 = 1; p = 0;
                        add_str(msg, &p, "Session: 20 min | "); add_int(msg, &p, t); add_str(msg, &p, " °C ("); add_str(msg, &p, status(t)); add_str(msg, &p, ")");
                        notify(msg);
                    }
                } else if (active) {
                    int avg = n ? (int)(sum / n) : t, mins = (int)((tv.s - start) / 60);
                    int lim = (hcount < MAX_HISTORY) ? hcount++ : MAX_HISTORY - 1;
                    for (int i = lim; i > 0; i--) hist[i] = hist[i - 1];
                    copy_str(hist[0].title, cur_title, TITLE_MAX); hist[0].max_t = max; hist[0].avg_t = avg; hist[0].mins = mins;
                    active = 0; cur_title[0] = 0; last_popup = tv.s; p = 0;
                    add_str(msg, &p, "Max: "); add_int(msg, &p, max); add_str(msg, &p, " °C | Avg: "); add_int(msg, &p, avg);
                    add_str(msg, &p, " °C"); msg[p++] = 10; add_str(msg, &p, "Session: "); add_int(msg, &p, mins); add_str(msg, &p, " min");
                    notify(msg);
                } else if (interval > 0 && tv.s - last_popup >= interval) {
                    last_popup = tv.s; p = 0;
                    add_str(msg, &p, "Menu: "); add_int(msg, &p, t); add_str(msg, &p, " °C ("); add_str(msg, &p, status(t)); add_str(msg, &p, ")");
                    notify(msg);
                }
            }
        }
        if (srv >= 0) {
            struct pollfd pfd = { srv, 1, 0 };
            if (sys(209, (long)&pfd, 1, 1000, 0, 0, 0) > 0 && (pfd.revents & 1)) {
                handle_client(srv, t, active, cur_title, max, (active && n > 0) ? (int)(sum / n) : t, active ? (int)((tv.s - start) / 60) : 0, hist, hcount);
            }
        } else {
            struct { long s, ns; } ts = { 1, 0 }; sys(240, (long)&ts, 0, 0, 0, 0, 0);
        }
    }
    if (srv >= 0) sys(6, srv, 0, 0, 0, 0, 0);
    return 0;
}


