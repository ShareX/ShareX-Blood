// Native HTTPS (libcurl on Linux, WinHTTP on Windows) and bounded safe tar.gz extraction
// (libarchive on Linux; Windows extracts .zip in pure Blood via pkg/updater/zip_extract.blood).
// On unsupported targets (macOS), functions return explicit unsupported status codes (fail closed)
// until maintained platform-native transports are wired and verified.

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <errno.h>

static void set_err(uint8_t *out, uint64_t cap, const char *msg) {
    if (!out || cap == 0) return;
    size_t n = strlen(msg);
    if (n >= (size_t)cap) n = (size_t)cap - 1;
    memcpy(out, msg, n);
    out[n] = 0;
}

static char *dup_cstr(const uint8_t *p, uint64_t n) {
    if (n > (uint64_t)1024 * 1024) return NULL;
    if (n > 0 && memchr(p, 0, (size_t)n) != NULL) return NULL;
    char *s = (char *)malloc((size_t)n + 1);
    if (!s) return NULL;
    if (n > 0) memcpy(s, p, (size_t)n);
    s[n] = 0;
    return s;
}

static int is_loopback_http_url(const char *url) {
    if (!url) return 0;
    return strncmp(url, "http://127.0.0.1:", 17) == 0 ||
           strncmp(url, "http://127.0.0.1/", 17) == 0 ||
           strncmp(url, "http://localhost:", 17) == 0 ||
           strncmp(url, "http://localhost/", 17) == 0;
}

static int is_https_url(const char *url) {
    return url && strncmp(url, "https://", 8) == 0;
}

static int ascii_starts_ci(const char *line, size_t len, const char *prefix) {
    size_t plen = strlen(prefix);
    if (len < plen) return 0;
    for (size_t i = 0; i < plen; i++) {
        if (tolower((unsigned char)line[i]) != tolower((unsigned char)prefix[i])) return 0;
    }
    return 1;
}

typedef struct {
    int64_t retry_after;
    int64_t rl_remaining;
    int64_t rl_reset;
    int has_retry_after;
    int has_rl_remaining;
    int has_rl_reset;
} HeaderState;

static int parse_i64_val(const char *s, size_t n, int64_t *out) {
    while (n > 0 && (*s == ' ' || *s == '\t')) { s++; n--; }
    while (n > 0 && (s[n - 1] == '\r' || s[n - 1] == '\n' || s[n - 1] == ' ' || s[n - 1] == '\t')) n--;
    if (n == 0 || n > 20) return 0;
    char buf[24];
    memcpy(buf, s, n);
    buf[n] = 0;
    char *end = NULL;
    errno = 0;
    long long v = strtoll(buf, &end, 10);
    if (errno != 0 || !end || *end != 0) return 0;
    *out = (int64_t)v;
    return 1;
}

// Meta layout (48 bytes):
//   0..4   u32 status
//   4      u8  has_retry_after
//   5      u8  has_rl_remaining
//   6      u8  has_rl_reset
//   8..16  i64 retry_after
//   16..24 i64 rl_remaining
//   24..32 i64 rl_reset
//   32..40 u64 body_len
static void pack_meta48(uint8_t *meta48, long status, const HeaderState *hs, uint64_t len) {
    memset(meta48, 0, 48);
    uint32_t st = (status >= 0 && status <= 999) ? (uint32_t)status : 0u;
    memcpy(meta48 + 0, &st, 4);
    meta48[4] = (uint8_t)hs->has_retry_after;
    meta48[5] = (uint8_t)hs->has_rl_remaining;
    meta48[6] = (uint8_t)hs->has_rl_reset;
    memcpy(meta48 + 8, &hs->retry_after, 8);
    memcpy(meta48 + 16, &hs->rl_remaining, 8);
    memcpy(meta48 + 24, &hs->rl_reset, 8);
    memcpy(meta48 + 32, &len, 8);
}

#ifdef __linux__
#include <fcntl.h>
#include <limits.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <curl/curl.h>
#include <archive.h>
#include <archive_entry.h>

static size_t header_cb(char *buffer, size_t size, size_t nitems, void *userdata) {
    size_t total = size * nitems;
    HeaderState *hs = (HeaderState *)userdata;
    if (ascii_starts_ci(buffer, total, "retry-after:")) {
        int64_t v = 0;
        if (parse_i64_val(buffer + 12, total - 12, &v) && v >= 0) {
            hs->retry_after = v;
            hs->has_retry_after = 1;
        }
    } else if (ascii_starts_ci(buffer, total, "x-ratelimit-remaining:")) {
        int64_t v = 0;
        if (parse_i64_val(buffer + 22, total - 22, &v) && v >= 0) {
            hs->rl_remaining = v;
            hs->has_rl_remaining = 1;
        }
    } else if (ascii_starts_ci(buffer, total, "x-ratelimit-reset:")) {
        int64_t v = 0;
        if (parse_i64_val(buffer + 18, total - 18, &v) && v >= 0) {
            hs->rl_reset = v;
            hs->has_rl_reset = 1;
        }
    }
    return total;
}

typedef struct {
    uint8_t *buf;
    uint64_t cap;
    uint64_t len;
    uint64_t max_bytes;
    int overflow;
} MemSink;

static size_t mem_write_cb(char *ptr, size_t size, size_t nmemb, void *userdata) {
    MemSink *ms = (MemSink *)userdata;
    size_t n = size * nmemb;
    if (n > ms->max_bytes || ms->len > ms->max_bytes - n) {
        ms->overflow = 1;
        return 0;
    }
    if (n > ms->cap || ms->len > ms->cap - n) {
        ms->overflow = 1;
        return 0;
    }
    memcpy(ms->buf + ms->len, ptr, n);
    ms->len += n;
    return n;
}

typedef struct {
    int fd;
    uint64_t written;
    uint64_t max_bytes;
    int overflow;
    int io_err;
} FileSink;

static size_t file_write_cb(char *ptr, size_t size, size_t nmemb, void *userdata) {
    FileSink *fs = (FileSink *)userdata;
    size_t n = size * nmemb;
    if (n > fs->max_bytes || fs->written > fs->max_bytes - n) {
        fs->overflow = 1;
        return 0;
    }
    size_t off = 0;
    while (off < n) {
        ssize_t w = write(fs->fd, ptr + off, n - off);
        if (w < 0) {
            if (errno == EINTR) continue;
            fs->io_err = errno;
            return 0;
        }
        off += (size_t)w;
    }
    fs->written += n;
    return n;
}

static int configure_common(CURL *curl, const char *url, const char *proxy, const char *proxy_auth,
                            const char *ua, uint32_t timeout_s, int allow_loopback, HeaderState *hs) {
    const char *protos = (allow_loopback && is_loopback_http_url(url)) ? "http,https" : "https";
    if (curl_easy_setopt(curl, CURLOPT_URL, url) != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_USERAGENT, (ua && ua[0]) ? ua : "ShareX-Blood-Updater/1") != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L) != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L) != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 15L) != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_TIMEOUT, (long)(timeout_s > 0 ? timeout_s : 30)) != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L) != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L) != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_PROXY_SSL_VERIFYPEER, 1L) != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_PROXY_SSL_VERIFYHOST, 2L) != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L) != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, protos) != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS_STR, protos) != CURLE_OK) return 0;
    if (proxy && proxy[0]) {
        if (curl_easy_setopt(curl, CURLOPT_PROXY, proxy) != CURLE_OK) return 0;
        if (proxy_auth && proxy_auth[0]) {
            if (curl_easy_setopt(curl, CURLOPT_PROXYUSERPWD, proxy_auth) != CURLE_OK) return 0;
        }
    }
    if (curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, header_cb) != CURLE_OK) return 0;
    if (curl_easy_setopt(curl, CURLOPT_HEADERDATA, hs) != CURLE_OK) return 0;
    return 1;
}

// Writes [status_u32_le, has_ra_u8, ra_i64_le, has_rem_u8, rem_i64_le, has_rst_u8, rst_i64_le, body_len_u64_le]
// into a fixed 40-byte meta buffer for simple FFI marshaling without pointer outputs.
static void pack_meta(uint8_t *meta40, long status, const HeaderState *hs, uint64_t len) {
    memset(meta40, 0, 40);
    uint32_t st = (status >= 0 && status <= 999) ? (uint32_t)status : 0u;
    memcpy(meta40 + 0, &st, 4);
    meta40[4] = (uint8_t)hs->has_retry_after;
    memcpy(meta40 + 8, &hs->retry_after, 8);
    meta40[16] = (uint8_t)hs->has_rl_remaining;
    memcpy(meta40 + 20, &hs->rl_remaining, 8);
    meta40[28] = (uint8_t)hs->has_rl_reset;
    // Use aligned copies: store reset at 28? No, keep offsets clean: use 48 bytes total.
    (void)len;
}

// Returns 0 on HTTP transfer completion (check status in meta48), 1 unsupported, 2 bad URL/args,
// 3 byte limit exceeded, 4 curl error.
uint32_t sharex_upd_http_get(
    const uint8_t *url_p, uint64_t url_n,
    const uint8_t *proxy_p, uint64_t proxy_n,
    const uint8_t *proxy_auth_p, uint64_t proxy_auth_n,
    const uint8_t *ua_p, uint64_t ua_n,
    uint32_t timeout_s,
    uint64_t max_bytes,
    uint32_t allow_loopback,
    uint8_t *meta48, uint64_t meta_cap,
    uint8_t *out_buf, uint64_t out_cap,
    uint8_t *err_buf, uint64_t err_cap
) {
    (void)pack_meta;
    if (!meta48 || meta_cap < 48 || !out_buf) {
        set_err(err_buf, err_cap, "invalid buffer");
        return 2u;
    }
    memset(meta48, 0, 48);
    char *url = dup_cstr(url_p, url_n);
    char *proxy = dup_cstr(proxy_p, proxy_n);
    char *proxy_auth = dup_cstr(proxy_auth_p, proxy_auth_n);
    char *ua = dup_cstr(ua_p, ua_n);
    if (!url || !proxy || !proxy_auth || !ua) {
        free(url); free(proxy); free(proxy_auth); free(ua);
        set_err(err_buf, err_cap, "allocation failed");
        return 2u;
    }
    if (!is_https_url(url) && !(allow_loopback && is_loopback_http_url(url))) {
        free(url); free(proxy); free(proxy_auth); free(ua);
        set_err(err_buf, err_cap, "refused non-HTTPS URL");
        return 2u;
    }
    CURL *curl = curl_easy_init();
    if (!curl) {
        free(url); free(proxy); free(proxy_auth); free(ua);
        set_err(err_buf, err_cap, "curl init failed");
        return 4u;
    }
    HeaderState hs;
    memset(&hs, 0, sizeof(hs));
    MemSink ms = { out_buf, out_cap, 0, max_bytes, 0 };
    if (!configure_common(curl, url, proxy, proxy_auth, ua, timeout_s, (int)allow_loopback, &hs)) {
        curl_easy_cleanup(curl);
        free(url); free(proxy); free(proxy_auth); free(ua);
        set_err(err_buf, err_cap, "could not apply TLS/protocol security options");
        return 4u;
    }
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, mem_write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &ms);

    struct curl_slist *hdrs = NULL;
    hdrs = curl_slist_append(hdrs, "Accept: application/vnd.github+json, application/octet-stream, */*");
    if (hdrs) curl_easy_setopt(curl, CURLOPT_HTTPHEADER, hdrs);

    CURLcode rc = curl_easy_perform(curl);
    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    if (hdrs) curl_slist_free_all(hdrs);
    curl_easy_cleanup(curl);
    free(url); free(proxy); free(proxy_auth); free(ua);

    if (ms.overflow) {
        set_err(err_buf, err_cap, "response exceeded size limit");
        return 3u;
    }
    if (rc != CURLE_OK) {
        set_err(err_buf, err_cap, curl_easy_strerror(rc));
        return 4u;
    }
    pack_meta48(meta48, status, &hs, ms.len);
    return 0u;
}

uint32_t sharex_upd_http_download(
    const uint8_t *url_p, uint64_t url_n,
    const uint8_t *dest_p, uint64_t dest_n,
    const uint8_t *proxy_p, uint64_t proxy_n,
    const uint8_t *proxy_auth_p, uint64_t proxy_auth_n,
    const uint8_t *ua_p, uint64_t ua_n,
    uint32_t timeout_s,
    uint64_t max_bytes,
    uint32_t allow_loopback,
    uint8_t *meta48, uint64_t meta_cap,
    uint8_t *err_buf, uint64_t err_cap
) {
    if (!meta48 || meta_cap < 48) {
        set_err(err_buf, err_cap, "invalid meta buffer");
        return 2u;
    }
    memset(meta48, 0, 48);
    char *url = dup_cstr(url_p, url_n);
    char *dest = dup_cstr(dest_p, dest_n);
    char *proxy = dup_cstr(proxy_p, proxy_n);
    char *proxy_auth = dup_cstr(proxy_auth_p, proxy_auth_n);
    char *ua = dup_cstr(ua_p, ua_n);
    if (!url || !dest || !proxy || !proxy_auth || !ua) {
        free(url); free(dest); free(proxy); free(proxy_auth); free(ua);
        set_err(err_buf, err_cap, "allocation failed");
        return 2u;
    }
    if (!is_https_url(url) && !(allow_loopback && is_loopback_http_url(url))) {
        free(url); free(dest); free(proxy); free(proxy_auth); free(ua);
        set_err(err_buf, err_cap, "refused non-HTTPS URL");
        return 2u;
    }
    int fd = open(dest, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0) {
        set_err(err_buf, err_cap, strerror(errno));
        free(url); free(dest); free(proxy); free(proxy_auth); free(ua);
        return 5u;
    }
    CURL *curl = curl_easy_init();
    if (!curl) {
        close(fd);
        unlink(dest);
        free(url); free(dest); free(proxy); free(proxy_auth); free(ua);
        set_err(err_buf, err_cap, "curl init failed");
        return 4u;
    }
    HeaderState hs;
    memset(&hs, 0, sizeof(hs));
    FileSink fs = { fd, 0, max_bytes, 0, 0 };
    if (!configure_common(curl, url, proxy, proxy_auth, ua, timeout_s, (int)allow_loopback, &hs)) {
        curl_easy_cleanup(curl);
        close(fd);
        unlink(dest);
        free(url); free(dest); free(proxy); free(proxy_auth); free(ua);
        set_err(err_buf, err_cap, "could not apply TLS/protocol security options");
        return 4u;
    }
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, file_write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &fs);

    CURLcode rc = curl_easy_perform(curl);
    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    curl_easy_cleanup(curl);
    int sync_rc = fsync(fd);
    close(fd);

    if (fs.overflow) {
        unlink(dest);
        free(url); free(dest); free(proxy); free(proxy_auth); free(ua);
        set_err(err_buf, err_cap, "download exceeded size limit");
        return 3u;
    }
    if (fs.io_err != 0 || sync_rc != 0) {
        unlink(dest);
        free(url); free(dest); free(proxy); free(proxy_auth); free(ua);
        set_err(err_buf, err_cap, "disk write error during download");
        return 5u;
    }
    if (rc != CURLE_OK) {
        unlink(dest);
        free(url); free(dest); free(proxy); free(proxy_auth); free(ua);
        set_err(err_buf, err_cap, curl_easy_strerror(rc));
        return 4u;
    }
    free(url); free(dest); free(proxy); free(proxy_auth); free(ua);
    pack_meta48(meta48, status, &hs, fs.written);
    return 0u;
}

typedef struct {
    char **items;
    size_t count;
    size_t cap;
} PathSet;

static void pathset_free(PathSet *ps) {
    for (size_t i = 0; i < ps->count; i++) free(ps->items[i]);
    free(ps->items);
    ps->items = NULL;
    ps->count = 0;
    ps->cap = 0;
}

static int path_eq_ci(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}

static int pathset_add_unique(PathSet *ps, const char *rel) {
    for (size_t i = 0; i < ps->count; i++) {
        if (path_eq_ci(ps->items[i], rel)) return 0;
    }
    if (ps->count == ps->cap) {
        size_t ncap = ps->cap == 0 ? 64 : ps->cap * 2;
        char **ni = (char **)realloc(ps->items, ncap * sizeof(char *));
        if (!ni) return -1;
        ps->items = ni;
        ps->cap = ncap;
    }
    char *copy = strdup(rel);
    if (!copy) return -1;
    ps->items[ps->count++] = copy;
    return 1;
}

// Validates and normalizes a tar entry path. Strips optional trailing '/' for directories.
// Rejects leading '/', '\', drive letters, '..', '.', NUL/control bytes.
static int validate_entry_path(const char *raw, int is_dir, char *out, size_t out_cap) {
    if (!raw || raw[0] == 0) return 0;
    size_t n = strlen(raw);
    if (n >= out_cap) return 0;
    if (raw[0] == '/' || raw[0] == '\\') return 0;
    if (n >= 2 && isalpha((unsigned char)raw[0]) && raw[1] == ':') return 0;
    // Strip leading "./" only once if tar packed "./foo"
    const char *p = raw;
    if (strncmp(p, "./", 2) == 0) {
        p += 2;
        n -= 2;
        if (n == 0) return is_dir ? 2 : 0; // root "." dir entry is safely skipped
    }
    if (strcmp(p, ".") == 0) return is_dir ? 2 : 0;
    while (n > 0 && p[n - 1] == '/') {
        if (!is_dir) return 0;
        n--;
    }
    if (n == 0) return is_dir ? 2 : 0;

    size_t seg_start = 0;
    for (size_t i = 0; i <= n; i++) {
        unsigned char c = (i < n) ? (unsigned char)p[i] : (unsigned char)'/';
        if (c == '\\' || (i < n && (c < 32 || c == 127))) return 0;
        if (c == '/') {
            size_t seg_len = i - seg_start;
            if (seg_len == 0) return 0;
            if (seg_len == 1 && p[seg_start] == '.') return 0;
            if (seg_len == 2 && p[seg_start] == '.' && p[seg_start + 1] == '.') return 0;
            seg_start = i + 1;
        }
    }
    if (n >= out_cap) return 0;
    memcpy(out, p, n);
    out[n] = 0;
    return 1;
}

static int ensure_safe_dirs(const char *root, const char *rel_dir) {
    if (!rel_dir || !rel_dir[0]) return 0;
    char full[PATH_MAX];
    size_t rlen = strlen(root);
    size_t dlen = strlen(rel_dir);
    if (rlen + 1 + dlen >= sizeof(full)) return -1;
    memcpy(full, root, rlen);
    size_t pos = rlen;
    if (pos == 0 || full[pos - 1] != '/') full[pos++] = '/';

    const char *p = rel_dir;
    while (*p) {
        const char *slash = strchr(p, '/');
        size_t slen = slash ? (size_t)(slash - p) : strlen(p);
        if (pos + slen + 1 >= sizeof(full)) return -1;
        memcpy(full + pos, p, slen);
        pos += slen;
        full[pos] = 0;
        struct stat st;
        if (lstat(full, &st) == 0) {
            if (!S_ISDIR(st.st_mode)) return -1; // refuse symlink or non-dir
        } else {
            if (errno != ENOENT) return -1;
            if (mkdir(full, 0755) != 0) return -1;
        }
        if (!slash) break;
        full[pos++] = '/';
        p = slash + 1;
    }
    return 0;
}

// Safe bounded tar.gz extraction via libarchive.
// Rejects symlinks, hardlinks, FIFOs, devices, sockets, traversal, duplicate normalized paths.
// Bounds total decompressed bytes AND per-entry bytes, INCLUDING skipped entries.
// Writes newline-separated extracted regular file paths into out_files_buf (len packed in u64 meta).
// Returns 0 on success, 1 unsupported, 2 bad args, 3 unsafe archive/limit exceeded, 4 io/extract error.
uint32_t sharex_upd_extract_tar_gz(
    const uint8_t *arch_p, uint64_t arch_n,
    const uint8_t *dest_p, uint64_t dest_n,
    uint64_t max_total_bytes,
    uint64_t max_entry_bytes,
    uint32_t max_entries,
    uint8_t *files_buf, uint64_t files_cap,
    uint8_t *files_len_out8, uint64_t len_out_cap,
    uint8_t *err_buf, uint64_t err_cap
) {
    if (!files_len_out8 || len_out_cap < 8) {
        set_err(err_buf, err_cap, "invalid out len buffer");
        return 2u;
    }
    uint64_t files_len = 0;
    memcpy(files_len_out8, &files_len, 8);

    char *arch_path = dup_cstr(arch_p, arch_n);
    char *dest_dir = dup_cstr(dest_p, dest_n);
    if (!arch_path || !dest_dir) {
        free(arch_path); free(dest_dir);
        set_err(err_buf, err_cap, "allocation failed");
        return 2u;
    }
    struct stat dst_st;
    if (lstat(dest_dir, &dst_st) != 0 || !S_ISDIR(dst_st.st_mode)) {
        free(arch_path); free(dest_dir);
        set_err(err_buf, err_cap, "destination must be a real directory");
        return 2u;
    }

    struct archive *a = archive_read_new();
    if (!a) {
        free(arch_path); free(dest_dir);
        set_err(err_buf, err_cap, "archive_read_new failed");
        return 4u;
    }
    archive_read_support_filter_gzip(a);
    archive_read_support_format_tar(a);

    if (archive_read_open_filename(a, arch_path, 65536) != ARCHIVE_OK) {
        set_err(err_buf, err_cap, archive_error_string(a) ? archive_error_string(a) : "cannot open archive");
        archive_read_free(a);
        free(arch_path); free(dest_dir);
        return 3u;
    }

    PathSet seen = { NULL, 0, 0 };
    struct archive_entry *entry = NULL;
    uint64_t total_bytes = 0;
    uint32_t entry_count = 0;
    uint32_t rc = 0;
    uint8_t buf[65536];

    while (1) {
        int r = archive_read_next_header(a, &entry);
        if (r == ARCHIVE_EOF) break;
        if (r != ARCHIVE_OK) {
            set_err(err_buf, err_cap, archive_error_string(a) ? archive_error_string(a) : "corrupt archive");
            rc = 3u;
            break;
        }
        entry_count++;
        if (max_entries > 0 && entry_count > max_entries) {
            set_err(err_buf, err_cap, "archive has too many entries");
            rc = 3u;
            break;
        }
        mode_t ftype = archive_entry_filetype(entry);
        const char *hardlink = archive_entry_hardlink(entry);
        const char *symlink_tgt = archive_entry_symlink(entry);
        if (hardlink != NULL && hardlink[0] != 0) {
            set_err(err_buf, err_cap, "archive contains forbidden hardlink");
            rc = 3u;
            break;
        }
        if (symlink_tgt != NULL && symlink_tgt[0] != 0) {
            set_err(err_buf, err_cap, "archive contains forbidden symlink");
            rc = 3u;
            break;
        }
        if (ftype != AE_IFREG && ftype != AE_IFDIR) {
            set_err(err_buf, err_cap, "archive contains forbidden non-regular entry");
            rc = 3u;
            break;
        }

        const char *raw_path = archive_entry_pathname(entry);
        char rel[PATH_MAX];
        int v = validate_entry_path(raw_path, ftype == AE_IFDIR, rel, sizeof(rel));
        if (v == 0) {
            set_err(err_buf, err_cap, "archive contains unsafe path");
            rc = 3u;
            break;
        }
        if (v == 2) {
            // Root "." directory entry: still bound and drain any unexpected data bytes.
            uint64_t entry_bytes = 0;
            while (1) {
                la_ssize_t n = archive_read_data(a, buf, sizeof(buf));
                if (n == 0) break;
                if (n < 0) {
                    set_err(err_buf, err_cap, archive_error_string(a) ? archive_error_string(a) : "decompression error");
                    rc = 3u;
                    break;
                }
                uint64_t un = (uint64_t)n;
                if (un > max_entry_bytes || entry_bytes > max_entry_bytes - un || un > max_total_bytes || total_bytes > max_total_bytes - un) {
                    set_err(err_buf, err_cap, "archive entry exceeded size limit");
                    rc = 3u;
                    break;
                }
                entry_bytes += un;
                total_bytes += un;
            }
            if (rc != 0) break;
            continue;
        }
        int uniq = pathset_add_unique(&seen, rel);
        if (uniq == 0) {
            set_err(err_buf, err_cap, "archive contains duplicate path");
            rc = 3u;
            break;
        }
        if (uniq < 0) {
            set_err(err_buf, err_cap, "out of memory tracking archive paths");
            rc = 4u;
            break;
        }

        if (ftype == AE_IFDIR) {
            if (ensure_safe_dirs(dest_dir, rel) != 0) {
                set_err(err_buf, err_cap, "could not create archive directory");
                rc = 4u;
                break;
            }
            uint64_t dbytes = 0;
            while (1) {
                la_ssize_t n = archive_read_data(a, buf, sizeof(buf));
                if (n == 0) break;
                if (n < 0) {
                    set_err(err_buf, err_cap, archive_error_string(a) ? archive_error_string(a) : "decompression error");
                    rc = 3u;
                    break;
                }
                uint64_t un = (uint64_t)n;
                if (un > max_entry_bytes || dbytes > max_entry_bytes - un || un > max_total_bytes || total_bytes > max_total_bytes - un) {
                    set_err(err_buf, err_cap, "archive directory entry exceeded size limit");
                    rc = 3u;
                    break;
                }
                dbytes += un;
                total_bytes += un;
            }
            if (rc != 0) break;
            continue;
        }

        // Regular file: ensure parent dir is safe and real.
        char parent_rel[PATH_MAX];
        parent_rel[0] = 0;
        const char *last_slash = strrchr(rel, '/');
        if (last_slash) {
            size_t plen = (size_t)(last_slash - rel);
            memcpy(parent_rel, rel, plen);
            parent_rel[plen] = 0;
            if (ensure_safe_dirs(dest_dir, parent_rel) != 0) {
                set_err(err_buf, err_cap, "could not create parent directory");
                rc = 4u;
                break;
            }
        }

        char full[PATH_MAX];
        int fn = snprintf(full, sizeof(full), "%s/%s", dest_dir, rel);
        if (fn <= 0 || (size_t)fn >= sizeof(full)) {
            set_err(err_buf, err_cap, "archive path too long");
            rc = 3u;
            break;
        }
        // Safe mode only: 0755 if owner-exec bit set, else 0644 (never setuid/setgid/world-write).
        mode_t raw_mode = archive_entry_perm(entry);
        mode_t safe_mode = (raw_mode & 0100) ? 0755 : 0644;
        int out_fd = open(full, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, safe_mode);
        if (out_fd < 0) {
            set_err(err_buf, err_cap, strerror(errno));
            rc = 4u;
            break;
        }

        uint64_t entry_bytes = 0;
        while (1) {
            la_ssize_t n = archive_read_data(a, buf, sizeof(buf));
            if (n == 0) break;
            if (n < 0) {
                set_err(err_buf, err_cap, archive_error_string(a) ? archive_error_string(a) : "decompression error");
                rc = 3u;
                break;
            }
            uint64_t un = (uint64_t)n;
            if (un > max_entry_bytes || entry_bytes > max_entry_bytes - un) {
                set_err(err_buf, err_cap, "archive entry exceeded size limit");
                rc = 3u;
                break;
            }
            if (un > max_total_bytes || total_bytes > max_total_bytes - un) {
                set_err(err_buf, err_cap, "archive total exceeded size limit");
                rc = 3u;
                break;
            }
            entry_bytes += un;
            total_bytes += un;
            size_t off = 0;
            while (off < (size_t)n) {
                ssize_t w = write(out_fd, buf + off, (size_t)n - off);
                if (w < 0) {
                    if (errno == EINTR) continue;
                    set_err(err_buf, err_cap, strerror(errno));
                    rc = 4u;
                    break;
                }
                off += (size_t)w;
            }
            if (rc != 0) break;
        }
        if (fchmod(out_fd, safe_mode) != 0 && rc == 0) {
            set_err(err_buf, err_cap, strerror(errno));
            rc = 4u;
        }
        close(out_fd);
        if (rc != 0) break;

        if (files_buf && files_cap > 0) {
            size_t rlen = strlen(rel);
            if (rlen + 1 > files_cap || files_len > files_cap - (rlen + 1)) {
                set_err(err_buf, err_cap, "archive file list exceeded buffer limit");
                rc = 3u;
                break;
            }
            memcpy(files_buf + files_len, rel, rlen);
            files_len += rlen;
            files_buf[files_len++] = '\n';
        }
    }

    pathset_free(&seen);
    archive_read_free(a);
    free(arch_path);
    free(dest_dir);
    memcpy(files_len_out8, &files_len, 8);
    return rc;
}

#elif defined(_WIN32)
#include <limits.h>
#include <windows.h>
#include <winhttp.h>

static wchar_t *utf8_to_wide_strict(const char *s, size_t n) {
    if (n > (size_t)INT_MAX) return NULL;
    if (n == 0) {
        wchar_t *empty = (wchar_t *)malloc(sizeof(wchar_t));
        if (empty) empty[0] = 0;
        return empty;
    }
    int need = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, (int)n, NULL, 0);
    if (need <= 0) return NULL;
    wchar_t *w = (wchar_t *)malloc(((size_t)need + 1) * sizeof(wchar_t));
    if (!w) return NULL;
    int got = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, (int)n, w, need);
    if (got != need) {
        free(w);
        return NULL;
    }
    w[need] = 0;
    return w;
}

static char *wide_to_utf8_strict(const wchar_t *w, size_t wn) {
    if (wn > (size_t)INT_MAX) return NULL;
    if (wn == 0) {
        char *empty = (char *)malloc(1);
        if (empty) empty[0] = 0;
        return empty;
    }
    int need = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w, (int)wn, NULL, 0, NULL, NULL);
    if (need <= 0) return NULL;
    char *s = (char *)malloc((size_t)need + 1);
    if (!s) return NULL;
    int got = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w, (int)wn, s, need, NULL, NULL);
    if (got != need) {
        free(s);
        return NULL;
    }
    s[need] = 0;
    return s;
}

static int url_allowed(const char *url, uint32_t allow_loopback) {
    if (!url || !url[0]) return 0;
    for (const char *p = url; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < 32 || c == 127) return 0;
    }
    return is_https_url(url) || (allow_loopback && is_loopback_http_url(url));
}

static int win_query_header_i64(HINTERNET hReq, const wchar_t *name, int64_t *out) {
    wchar_t wbuf[128];
    DWORD bytes = sizeof(wbuf);
    if (!WinHttpQueryHeaders(hReq, WINHTTP_QUERY_CUSTOM, name, wbuf, &bytes, WINHTTP_NO_HEADER_INDEX)) {
        return 0;
    }
    size_t wn = (size_t)(bytes / sizeof(wchar_t));
    while (wn > 0 && wbuf[wn - 1] == 0) wn--;
    char *u8 = wide_to_utf8_strict(wbuf, wn);
    if (!u8) return 0;
    int ok = parse_i64_val(u8, strlen(u8), out);
    free(u8);
    return ok && *out >= 0;
}

static char *win_resolve_redirect(const char *cur_url, const char *loc, int cur_is_https,
                                  const char *cur_host, INTERNET_PORT cur_port) {
    if (!loc || !loc[0]) return NULL;
    for (const char *p = loc; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < 32 || c == 127) return NULL;
    }
    if (strncmp(loc, "https://", 8) == 0 || strncmp(loc, "http://", 7) == 0) {
        size_t n = strlen(loc);
        char *copy = (char *)malloc(n + 1);
        if (!copy) return NULL;
        memcpy(copy, loc, n + 1);
        return copy;
    }
    if (strncmp(loc, "//", 2) == 0) {
        const char *scheme = cur_is_https ? "https:" : "http:";
        size_t slen = strlen(scheme);
        size_t llen = strlen(loc);
        char *out = (char *)malloc(slen + llen + 1);
        if (!out) return NULL;
        memcpy(out, scheme, slen);
        memcpy(out + slen, loc, llen + 1);
        return out;
    }
    if (loc[0] == '/') {
        const char *scheme = cur_is_https ? "https" : "http";
        int default_port = (cur_is_https && cur_port == INTERNET_DEFAULT_HTTPS_PORT) ||
                           (!cur_is_https && cur_port == INTERNET_DEFAULT_HTTP_PORT);
        int need;
        if (default_port) {
            need = snprintf(NULL, 0, "%s://%s%s", scheme, cur_host, loc);
        } else {
            need = snprintf(NULL, 0, "%s://%s:%u%s", scheme, cur_host, (unsigned)cur_port, loc);
        }
        if (need <= 0 || need > 8192) return NULL;
        char *out = (char *)malloc((size_t)need + 1);
        if (!out) return NULL;
        if (default_port) {
            snprintf(out, (size_t)need + 1, "%s://%s%s", scheme, cur_host, loc);
        } else {
            snprintf(out, (size_t)need + 1, "%s://%s:%u%s", scheme, cur_host, (unsigned)cur_port, loc);
        }
        return out;
    }
    (void)cur_url;
    return NULL;
}

static DWORD win_choose_proxy_scheme(DWORD supported) {
    if (supported & WINHTTP_AUTH_SCHEME_NEGOTIATE) return WINHTTP_AUTH_SCHEME_NEGOTIATE;
    if (supported & WINHTTP_AUTH_SCHEME_NTLM) return WINHTTP_AUTH_SCHEME_NTLM;
    if (supported & WINHTTP_AUTH_SCHEME_DIGEST) return WINHTTP_AUTH_SCHEME_DIGEST;
    if (supported & WINHTTP_AUTH_SCHEME_BASIC) return WINHTTP_AUTH_SCHEME_BASIC;
    return 0;
}

static void win_zero_and_free(void *p, size_t n) {
    if (!p) return;
    if (n > 0) SecureZeroMemory(p, n);
    free(p);
}

static uint32_t win_http_transfer(
    const uint8_t *url_p, uint64_t url_n,
    const uint8_t *dest_p, uint64_t dest_n,
    const uint8_t *proxy_p, uint64_t proxy_n,
    const uint8_t *proxy_auth_p, uint64_t proxy_auth_n,
    const uint8_t *ua_p, uint64_t ua_n,
    uint32_t timeout_s,
    uint64_t max_bytes,
    uint32_t allow_loopback,
    int is_file,
    uint8_t *meta48, uint64_t meta_cap,
    uint8_t *out_buf, uint64_t out_cap,
    uint8_t *err_buf, uint64_t err_cap
) {
    if (!meta48 || meta_cap < 48 || (!is_file && !out_buf)) {
        set_err(err_buf, err_cap, "invalid buffer");
        return 2u;
    }
    memset(meta48, 0, 48);

    char *cur_url = dup_cstr(url_p, url_n);
    char *proxy = dup_cstr(proxy_p, proxy_n);
    char *proxy_auth = dup_cstr(proxy_auth_p, proxy_auth_n);
    char *ua = dup_cstr(ua_p, ua_n);
    char *dest = is_file ? dup_cstr(dest_p, dest_n) : NULL;
    if (!cur_url || !proxy || !proxy_auth || !ua || (is_file && !dest)) {
        free(cur_url); free(proxy); free(proxy_auth); free(ua); free(dest);
        set_err(err_buf, err_cap, "allocation failed");
        return 2u;
    }
    if (!url_allowed(cur_url, allow_loopback)) {
        free(cur_url); free(proxy); free(proxy_auth); free(ua); free(dest);
        set_err(err_buf, err_cap, "refused non-HTTPS URL");
        return 2u;
    }

    wchar_t *wua = utf8_to_wide_strict(ua[0] ? ua : "ShareX-Blood-Updater/1",
                                       strlen(ua[0] ? ua : "ShareX-Blood-Updater/1"));
    wchar_t *wproxy = proxy[0] ? utf8_to_wide_strict(proxy, strlen(proxy)) : NULL;
    wchar_t *wdest = dest ? utf8_to_wide_strict(dest, strlen(dest)) : NULL;
    if (!wua || (proxy[0] && !wproxy) || (is_file && !wdest)) {
        free(wua); free(wproxy); free(wdest);
        free(cur_url); free(proxy); free(proxy_auth); free(ua); free(dest);
        set_err(err_buf, err_cap, "invalid UTF-8 argument");
        return 2u;
    }

    wchar_t *wproxy_user = NULL;
    wchar_t *wproxy_pass = NULL;
    if (proxy[0] && proxy_auth[0]) {
        const char *colon = strchr(proxy_auth, ':');
        if (colon) {
            wproxy_user = utf8_to_wide_strict(proxy_auth, (size_t)(colon - proxy_auth));
            wproxy_pass = utf8_to_wide_strict(colon + 1, strlen(colon + 1));
        } else {
            wproxy_user = utf8_to_wide_strict(proxy_auth, strlen(proxy_auth));
            wproxy_pass = utf8_to_wide_strict("", 0);
        }
        if (!wproxy_user || !wproxy_pass) {
            free(wproxy_user); free(wproxy_pass);
            free(wua); free(wproxy); free(wdest);
            free(cur_url); free(proxy); free(proxy_auth); free(ua); free(dest);
            set_err(err_buf, err_cap, "invalid proxy credentials");
            return 2u;
        }
    }

    DWORD access = proxy[0] ? WINHTTP_ACCESS_TYPE_NAMED_PROXY : WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY;
    HINTERNET hSession = WinHttpOpen(
        wua,
        access,
        proxy[0] ? wproxy : WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );
    free(wua); free(wproxy);
    if (!hSession) {
        free(wproxy_user); free(wproxy_pass); free(wdest);
        free(cur_url); free(proxy); free(proxy_auth); free(ua); free(dest);
        set_err(err_buf, err_cap, "WinHttpOpen failed");
        return 4u;
    }

    uint32_t clamped_s = timeout_s == 0 ? 30u : (timeout_s > 1800u ? 1800u : timeout_s);
    int recv_ms = clamped_s > 60u ? 60000 : (int)(clamped_s * 1000u);
    ULONGLONG deadline_ms = GetTickCount64() + (ULONGLONG)clamped_s * 1000ULL;
    WinHttpSetTimeouts(hSession, 15000, 15000, 30000, recv_ms);

    DWORD tls_protos = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
#ifdef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3
    DWORD tls_with_13 = tls_protos | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3;
    if (!WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls_with_13, sizeof(tls_with_13))) {
        if (!WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls_protos, sizeof(tls_protos))) {
            WinHttpCloseHandle(hSession);
            if (wproxy_user) win_zero_and_free(wproxy_user, wcslen(wproxy_user) * sizeof(wchar_t));
            if (wproxy_pass) win_zero_and_free(wproxy_pass, wcslen(wproxy_pass) * sizeof(wchar_t));
            free(wdest);
            free(cur_url); free(proxy);
            win_zero_and_free(proxy_auth, strlen(proxy_auth));
            free(ua); free(dest);
            set_err(err_buf, err_cap, "failed to enforce TLS 1.2+ protocol policy");
            return 4u;
        }
    }
#else
    if (!WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls_protos, sizeof(tls_protos))) {
        WinHttpCloseHandle(hSession);
        if (wproxy_user) win_zero_and_free(wproxy_user, wcslen(wproxy_user) * sizeof(wchar_t));
        if (wproxy_pass) win_zero_and_free(wproxy_pass, wcslen(wproxy_pass) * sizeof(wchar_t));
        free(wdest);
        free(cur_url); free(proxy);
        win_zero_and_free(proxy_auth, strlen(proxy_auth));
        free(ua); free(dest);
        set_err(err_buf, err_cap, "failed to enforce TLS 1.2+ protocol policy");
        return 4u;
    }
#endif

    uint32_t rc = 0u;
    long status_out = 0;
    HeaderState hs;
    memset(&hs, 0, sizeof(hs));
    uint64_t total_written = 0;
    HANDLE hFile = INVALID_HANDLE_VALUE;
    int file_created = 0;

    for (int hop = 0; hop < 6; hop++) {
        if (GetTickCount64() > deadline_ms) {
            set_err(err_buf, err_cap, "HTTPS request timed out");
            rc = 4u;
            break;
        }
        if (!url_allowed(cur_url, allow_loopback)) {
            set_err(err_buf, err_cap, "refused non-HTTPS redirect");
            rc = 2u;
            break;
        }
        wchar_t *wurl = utf8_to_wide_strict(cur_url, strlen(cur_url));
        if (!wurl) {
            set_err(err_buf, err_cap, "invalid UTF-8 URL");
            rc = 2u;
            break;
        }
        URL_COMPONENTS uc;
        memset(&uc, 0, sizeof(uc));
        uc.dwStructSize = sizeof(uc);
        uc.dwSchemeLength = (DWORD)-1;
        uc.dwHostNameLength = (DWORD)-1;
        uc.dwUserNameLength = (DWORD)-1;
        uc.dwPasswordLength = (DWORD)-1;
        uc.dwUrlPathLength = (DWORD)-1;
        uc.dwExtraInfoLength = (DWORD)-1;
        if (!WinHttpCrackUrl(wurl, (DWORD)wcslen(wurl), 0, &uc)) {
            free(wurl);
            set_err(err_buf, err_cap, "invalid URL");
            rc = 2u;
            break;
        }
        if (uc.dwUserNameLength > 0 || uc.dwPasswordLength > 0) {
            free(wurl);
            set_err(err_buf, err_cap, "URL credentials are forbidden");
            rc = 2u;
            break;
        }
        int is_https = (uc.nScheme == INTERNET_SCHEME_HTTPS);
        int is_http = (uc.nScheme == INTERNET_SCHEME_HTTP);
        if (!is_https && !(is_http && allow_loopback && is_loopback_http_url(cur_url))) {
            free(wurl);
            set_err(err_buf, err_cap, "refused non-HTTPS URL scheme");
            rc = 2u;
            break;
        }
        if (uc.dwHostNameLength == 0 || uc.dwHostNameLength > 255) {
            free(wurl);
            set_err(err_buf, err_cap, "invalid URL host");
            rc = 2u;
            break;
        }

        wchar_t whost[260];
        memcpy(whost, uc.lpszHostName, uc.dwHostNameLength * sizeof(wchar_t));
        whost[uc.dwHostNameLength] = 0;

        size_t plen = (size_t)uc.dwUrlPathLength;
        size_t elen = (size_t)uc.dwExtraInfoLength;
        wchar_t *wpath = (wchar_t *)malloc((plen + elen + 2) * sizeof(wchar_t));
        if (!wpath) {
            free(wurl);
            set_err(err_buf, err_cap, "allocation failed");
            rc = 4u;
            break;
        }
        if (plen == 0) {
            wpath[0] = L'/';
            wpath[1] = 0;
        } else {
            memcpy(wpath, uc.lpszUrlPath, plen * sizeof(wchar_t));
            if (elen > 0) memcpy(wpath + plen, uc.lpszExtraInfo, elen * sizeof(wchar_t));
            wpath[plen + elen] = 0;
        }

        char *cur_host_u8 = wide_to_utf8_strict(whost, wcslen(whost));
        INTERNET_PORT cur_port = uc.nPort;
        HINTERNET hConnect = WinHttpConnect(hSession, whost, cur_port, 0);
        if (!hConnect || !cur_host_u8) {
            if (hConnect) WinHttpCloseHandle(hConnect);
            free(cur_host_u8); free(wpath); free(wurl);
            set_err(err_buf, err_cap, "WinHttpConnect failed");
            rc = 4u;
            break;
        }

        DWORD req_flags = is_https ? WINHTTP_FLAG_SECURE : 0;
        HINTERNET hReq = WinHttpOpenRequest(hConnect, L"GET", wpath, NULL, WINHTTP_NO_REFERER,
                                            WINHTTP_DEFAULT_ACCEPT_TYPES, req_flags);
        free(wpath);
        free(wurl);
        if (!hReq) {
            WinHttpCloseHandle(hConnect);
            free(cur_host_u8);
            set_err(err_buf, err_cap, "WinHttpOpenRequest failed");
            rc = 4u;
            break;
        }

        // Disable automatic redirects so every hop is re-validated against HTTPS policy.
        DWORD disable_redir = WINHTTP_DISABLE_REDIRECTS;
        if (!WinHttpSetOption(hReq, WINHTTP_OPTION_DISABLE_FEATURE, &disable_redir, sizeof(disable_redir))) {
            WinHttpCloseHandle(hReq);
            WinHttpCloseHandle(hConnect);
            free(cur_host_u8);
            set_err(err_buf, err_cap, "failed to disable automatic HTTP redirects");
            rc = 4u;
            break;
        }

        // Never auto-forward Windows/NTLM credentials to arbitrary hosts or redirects.
        DWORD autologon = WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH;
        if (!WinHttpSetOption(hReq, WINHTTP_OPTION_AUTOLOGON_POLICY, &autologon, sizeof(autologon))) {
            WinHttpCloseHandle(hReq);
            WinHttpCloseHandle(hConnect);
            free(cur_host_u8);
            set_err(err_buf, err_cap, "failed to enforce strict autologon policy");
            rc = 4u;
            break;
        }

        const wchar_t *hdrs = L"Accept: application/vnd.github+json, application/octet-stream, */*\r\n";
        DWORD status = 0;
        int proxy_retried = 0;
        int req_failed = 0;
        for (;;) {
            BOOL ok = WinHttpSendRequest(hReq, hdrs, (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
                      WinHttpReceiveResponse(hReq, NULL);
            if (!ok) {
                set_err(err_buf, err_cap, "HTTPS request failed");
                rc = 4u;
                req_failed = 1;
                break;
            }
            DWORD status_sz = sizeof(status);
            if (!WinHttpQueryHeaders(hReq, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                     WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_sz, WINHTTP_NO_HEADER_INDEX)) {
                set_err(err_buf, err_cap, "failed to read HTTP status");
                rc = 4u;
                req_failed = 1;
                break;
            }
            if (status == 407 && !proxy_retried && wproxy_user && wproxy_pass) {
                DWORD supported = 0, first = 0, target = 0;
                if (WinHttpQueryAuthSchemes(hReq, &supported, &first, &target) &&
                    (target & WINHTTP_AUTH_TARGET_PROXY)) {
                    DWORD scheme = win_choose_proxy_scheme(supported);
                    if (scheme != 0 &&
                        WinHttpSetCredentials(hReq, WINHTTP_AUTH_TARGET_PROXY, scheme,
                                              wproxy_user, wproxy_pass, NULL)) {
                        proxy_retried = 1;
                        continue;
                    }
                }
            }
            break;
        }
        if (req_failed) {
            WinHttpCloseHandle(hReq);
            WinHttpCloseHandle(hConnect);
            free(cur_host_u8);
            break;
        }

        if (status == 301 || status == 302 || status == 303 || status == 307 || status == 308) {
            if (hop == 5) {
                WinHttpCloseHandle(hReq);
                WinHttpCloseHandle(hConnect);
                free(cur_host_u8);
                set_err(err_buf, err_cap, "too many redirects");
                rc = 4u;
                break;
            }
            wchar_t wloc[4096];
            DWORD loc_bytes = sizeof(wloc);
            if (!WinHttpQueryHeaders(hReq, WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX,
                                     wloc, &loc_bytes, WINHTTP_NO_HEADER_INDEX)) {
                WinHttpCloseHandle(hReq);
                WinHttpCloseHandle(hConnect);
                free(cur_host_u8);
                set_err(err_buf, err_cap, "redirect missing Location header");
                rc = 4u;
                break;
            }
            size_t lwn = (size_t)(loc_bytes / sizeof(wchar_t));
            while (lwn > 0 && wloc[lwn - 1] == 0) lwn--;
            char *loc_u8 = wide_to_utf8_strict(wloc, lwn);
            char *next_url = loc_u8 ? win_resolve_redirect(cur_url, loc_u8, is_https, cur_host_u8, cur_port) : NULL;
            free(loc_u8);
            free(cur_host_u8);
            WinHttpCloseHandle(hReq);
            WinHttpCloseHandle(hConnect);
            if (!next_url) {
                set_err(err_buf, err_cap, "unsupported or invalid redirect target");
                rc = 2u;
                break;
            }
            if (is_https && !is_https_url(next_url)) {
                free(next_url);
                set_err(err_buf, err_cap, "refused HTTPS-to-HTTP redirect downgrade");
                rc = 2u;
                break;
            }
            free(cur_url);
            cur_url = next_url;
            continue;
        }

        free(cur_host_u8);
        status_out = (long)status;
        if (win_query_header_i64(hReq, L"Retry-After", &hs.retry_after)) hs.has_retry_after = 1;
        if (win_query_header_i64(hReq, L"X-RateLimit-Remaining", &hs.rl_remaining)) hs.has_rl_remaining = 1;
        if (win_query_header_i64(hReq, L"X-RateLimit-Reset", &hs.rl_reset)) hs.has_rl_reset = 1;

        if (is_file) {
            hFile = CreateFileW(wdest, GENERIC_WRITE, 0, NULL, CREATE_NEW,
                                FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
            if (hFile == INVALID_HANDLE_VALUE) {
                WinHttpCloseHandle(hReq);
                WinHttpCloseHandle(hConnect);
                set_err(err_buf, err_cap, "failed to create download file");
                rc = 5u;
                break;
            }
            file_created = 1;
            BY_HANDLE_FILE_INFORMATION bfi;
            if (!GetFileInformationByHandle(hFile, &bfi) ||
                (bfi.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0) {
                WinHttpCloseHandle(hReq);
                WinHttpCloseHandle(hConnect);
                set_err(err_buf, err_cap, "download destination is not a regular file");
                rc = 5u;
                break;
            }
        }

        uint8_t buf[65536];
        for (;;) {
            if (GetTickCount64() > deadline_ms) {
                set_err(err_buf, err_cap, "HTTPS download timed out");
                rc = 4u;
                break;
            }
            DWORD avail = 0;
            if (!WinHttpQueryDataAvailable(hReq, &avail)) {
                set_err(err_buf, err_cap, "network read error");
                rc = 4u;
                break;
            }
            if (avail == 0) break;
            DWORD to_read = avail > sizeof(buf) ? (DWORD)sizeof(buf) : avail;
            DWORD got = 0;
            if (!WinHttpReadData(hReq, buf, to_read, &got)) {
                set_err(err_buf, err_cap, "network read error");
                rc = 4u;
                break;
            }
            if (got == 0) break;
            if ((uint64_t)got > max_bytes || total_written > max_bytes - (uint64_t)got) {
                set_err(err_buf, err_cap, is_file ? "download exceeded size limit" : "response exceeded size limit");
                rc = 3u;
                break;
            }
            if (is_file) {
                DWORD off = 0;
                while (off < got) {
                    DWORD wr = 0;
                    if (!WriteFile(hFile, buf + off, got - off, &wr, NULL) || wr == 0) {
                        set_err(err_buf, err_cap, "disk write error during download");
                        rc = 5u;
                        break;
                    }
                    off += wr;
                }
                if (rc != 0u) break;
            } else {
                if ((uint64_t)got > out_cap || total_written > out_cap - (uint64_t)got) {
                    set_err(err_buf, err_cap, "response exceeded buffer limit");
                    rc = 3u;
                    break;
                }
                memcpy(out_buf + total_written, buf, got);
            }
            total_written += (uint64_t)got;
        }

        WinHttpCloseHandle(hReq);
        WinHttpCloseHandle(hConnect);
        break;
    }

    if (hFile != INVALID_HANDLE_VALUE) {
        if (rc == 0u && !FlushFileBuffers(hFile)) {
            set_err(err_buf, err_cap, "disk flush error during download");
            rc = 5u;
        }
        CloseHandle(hFile);
    }
    if (rc != 0u && file_created && wdest) {
        DeleteFileW(wdest);
    }

    WinHttpCloseHandle(hSession);
    if (wproxy_user) win_zero_and_free(wproxy_user, wcslen(wproxy_user) * sizeof(wchar_t));
    if (wproxy_pass) win_zero_and_free(wproxy_pass, wcslen(wproxy_pass) * sizeof(wchar_t));
    free(wdest);
    free(cur_url); free(proxy);
    win_zero_and_free(proxy_auth, strlen(proxy_auth));
    free(ua); free(dest);

    if (rc == 0u) {
        pack_meta48(meta48, status_out, &hs, total_written);
    }
    return rc;
}

uint32_t sharex_upd_http_get(
    const uint8_t *url_p, uint64_t url_n,
    const uint8_t *proxy_p, uint64_t proxy_n,
    const uint8_t *proxy_auth_p, uint64_t proxy_auth_n,
    const uint8_t *ua_p, uint64_t ua_n,
    uint32_t timeout_s, uint64_t max_bytes, uint32_t allow_loopback,
    uint8_t *meta48, uint64_t meta_cap,
    uint8_t *out_buf, uint64_t out_cap,
    uint8_t *err_buf, uint64_t err_cap
) {
    return win_http_transfer(
        url_p, url_n, NULL, 0,
        proxy_p, proxy_n, proxy_auth_p, proxy_auth_n, ua_p, ua_n,
        timeout_s, max_bytes, allow_loopback, 0,
        meta48, meta_cap, out_buf, out_cap, err_buf, err_cap
    );
}

uint32_t sharex_upd_http_download(
    const uint8_t *url_p, uint64_t url_n,
    const uint8_t *dest_p, uint64_t dest_n,
    const uint8_t *proxy_p, uint64_t proxy_n,
    const uint8_t *proxy_auth_p, uint64_t proxy_auth_n,
    const uint8_t *ua_p, uint64_t ua_n,
    uint32_t timeout_s, uint64_t max_bytes, uint32_t allow_loopback,
    uint8_t *meta48, uint64_t meta_cap,
    uint8_t *err_buf, uint64_t err_cap
) {
    return win_http_transfer(
        url_p, url_n, dest_p, dest_n,
        proxy_p, proxy_n, proxy_auth_p, proxy_auth_n, ua_p, ua_n,
        timeout_s, max_bytes, allow_loopback, 1,
        meta48, meta_cap, NULL, 0, err_buf, err_cap
    );
}

uint32_t sharex_upd_extract_tar_gz(
    const uint8_t *arch_p, uint64_t arch_n,
    const uint8_t *dest_p, uint64_t dest_n,
    uint64_t max_total_bytes, uint64_t max_entry_bytes, uint32_t max_entries,
    uint8_t *files_buf, uint64_t files_cap,
    uint8_t *files_len_out8, uint64_t len_out_cap,
    uint8_t *err_buf, uint64_t err_cap
) {
    (void)arch_p; (void)arch_n; (void)dest_p; (void)dest_n;
    (void)max_total_bytes; (void)max_entry_bytes; (void)max_entries;
    (void)files_buf; (void)files_cap;
    if (files_len_out8 && len_out_cap >= 8) memset(files_len_out8, 0, 8);
    set_err(err_buf, err_cap, "tar.gz extraction is not used on Windows; use ZIP extraction");
    return 1u;
}
#else
static void set_err_stub(uint8_t *out, uint64_t cap, const char *msg) {
    if (!out || cap == 0) return;
    size_t n = strlen(msg);
    if (n >= (size_t)cap) n = (size_t)cap - 1;
    memcpy(out, msg, n);
    out[n] = 0;
}

uint32_t sharex_upd_http_get(
    const uint8_t *url_p, uint64_t url_n,
    const uint8_t *proxy_p, uint64_t proxy_n,
    const uint8_t *proxy_auth_p, uint64_t proxy_auth_n,
    const uint8_t *ua_p, uint64_t ua_n,
    uint32_t timeout_s, uint64_t max_bytes, uint32_t allow_loopback,
    uint8_t *meta48, uint64_t meta_cap,
    uint8_t *out_buf, uint64_t out_cap,
    uint8_t *err_buf, uint64_t err_cap
) {
    (void)url_p; (void)url_n; (void)proxy_p; (void)proxy_n;
    (void)proxy_auth_p; (void)proxy_auth_n; (void)ua_p; (void)ua_n;
    (void)timeout_s; (void)max_bytes; (void)allow_loopback;
    (void)out_buf; (void)out_cap;
    if (meta48 && meta_cap >= 48) memset(meta48, 0, 48);
    set_err_stub(err_buf, err_cap, "online HTTPS updater transport is not enabled on this platform yet");
    return 1u;
}

uint32_t sharex_upd_http_download(
    const uint8_t *url_p, uint64_t url_n,
    const uint8_t *dest_p, uint64_t dest_n,
    const uint8_t *proxy_p, uint64_t proxy_n,
    const uint8_t *proxy_auth_p, uint64_t proxy_auth_n,
    const uint8_t *ua_p, uint64_t ua_n,
    uint32_t timeout_s, uint64_t max_bytes, uint32_t allow_loopback,
    uint8_t *meta48, uint64_t meta_cap,
    uint8_t *err_buf, uint64_t err_cap
) {
    (void)url_p; (void)url_n; (void)dest_p; (void)dest_n;
    (void)proxy_p; (void)proxy_n; (void)proxy_auth_p; (void)proxy_auth_n;
    (void)ua_p; (void)ua_n; (void)timeout_s; (void)max_bytes; (void)allow_loopback;
    if (meta48 && meta_cap >= 48) memset(meta48, 0, 48);
    set_err_stub(err_buf, err_cap, "online HTTPS updater download is not enabled on this platform yet");
    return 1u;
}

uint32_t sharex_upd_extract_tar_gz(
    const uint8_t *arch_p, uint64_t arch_n,
    const uint8_t *dest_p, uint64_t dest_n,
    uint64_t max_total_bytes, uint64_t max_entry_bytes, uint32_t max_entries,
    uint8_t *files_buf, uint64_t files_cap,
    uint8_t *files_len_out8, uint64_t len_out_cap,
    uint8_t *err_buf, uint64_t err_cap
) {
    (void)arch_p; (void)arch_n; (void)dest_p; (void)dest_n;
    (void)max_total_bytes; (void)max_entry_bytes; (void)max_entries;
    (void)files_buf; (void)files_cap;
    if (files_len_out8 && len_out_cap >= 8) memset(files_len_out8, 0, 8);
    set_err_stub(err_buf, err_cap, "safe archive extraction is not enabled on this platform yet");
    return 1u;
}
#endif
