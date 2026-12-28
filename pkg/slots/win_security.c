// Native Windows launcher security bridge for `pkg/slots` and `sharex-launcher`.
// Implements DLL search path hardening, parent console attachment, full parent-chain
// reparse/owner/DACL checks, DLL/load-dir protection, and a single atomic
// pin + ACL + SHA-256 + Authenticode + CreateProcessW operation.
// On non-Windows hosts, functions compile as explicit fail-closed stubs.

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <aclapi.h>
#include <bcrypt.h>
#include <sddl.h>
#include <softpub.h>
#include <wincrypt.h>
#include <wintrust.h>

#define SX_MAX_UTF8_ARG (1024u * 1024u)
#define SX_MAX_UTF8_ENV (16u * 1024u * 1024u)

#define SX_WRITE_RIGHTS ( \
    FILE_WRITE_DATA | FILE_APPEND_DATA | FILE_WRITE_EA | FILE_WRITE_ATTRIBUTES | \
    DELETE | FILE_DELETE_CHILD | WRITE_DAC | WRITE_OWNER | GENERIC_WRITE | GENERIC_ALL)

static void set_err(uint8_t *buf, uint64_t cap, const char *msg) {
    if (!buf || cap == 0) return;
    size_t n = strlen(msg);
    if (n >= (size_t)cap) n = (size_t)cap - 1;
    memcpy(buf, msg, n);
    buf[n] = 0;
}

static int has_embedded_nul(const uint8_t *p, uint64_t n) {
    if (!p || n == 0) return 0;
    return memchr(p, 0, (size_t)n) != NULL;
}

static wchar_t *wcs_dup(const wchar_t *s) {
    if (!s) return NULL;
    size_t n = wcslen(s);
    wchar_t *out = (wchar_t *)calloc(n + 1, sizeof(wchar_t));
    if (!out) return NULL;
    memcpy(out, s, (n + 1) * sizeof(wchar_t));
    return out;
}

static wchar_t *utf8_to_wide(const uint8_t *p, uint64_t n) {
    if (!p || n == 0) {
        return (wchar_t *)calloc(1, sizeof(wchar_t));
    }
    if (n > SX_MAX_UTF8_ARG || n > (uint64_t)INT_MAX) return NULL;
    if (has_embedded_nul(p, n)) return NULL;
    int need = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)p, (int)n, NULL, 0);
    if (need <= 0) return NULL;
    wchar_t *w = (wchar_t *)calloc((size_t)need + 1, sizeof(wchar_t));
    if (!w) return NULL;
    int got = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)p, (int)n, w, need);
    if (got != need) {
        free(w);
        return NULL;
    }
    return w;
}

static wchar_t *utf8_buf_to_wide_multi(const uint8_t *p, uint64_t n) {
    // Converts double-NUL terminated UTF-8 block (KEY=VAL\0...\0\0) to UTF-16 block.
    // Fails closed on invalid UTF-8, oversized buffers, or missing double-NUL terminator.
    if (!p || n == 0) {
        return (wchar_t *)calloc(2, sizeof(wchar_t));
    }
    if (n < 2 || n > SX_MAX_UTF8_ENV || n > (uint64_t)INT_MAX) return NULL;
    if (p[n - 1] != 0 || p[n - 2] != 0) return NULL;
    int need = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)p, (int)n, NULL, 0);
    if (need <= 0) return NULL;
    wchar_t *w = (wchar_t *)calloc((size_t)need + 2, sizeof(wchar_t));
    if (!w) return NULL;
    int got = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)p, (int)n, w, need);
    if (got != need) {
        free(w);
        return NULL;
    }
    return w;
}

static int is_ascii_alpha(wchar_t c) {
    return (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z');
}

static int is_sep(wchar_t c) {
    return c == L'\\' || c == L'/';
}

// Requires an absolute drive-letter path (`X:\...` or `X:/...`) with no `.` or `..` components.
static int is_abs_win_no_dotdot(const wchar_t *p) {
    if (!p || !is_ascii_alpha(p[0]) || p[1] != L':' || !is_sep(p[2])) return 0;
    const wchar_t *s = p + 3;
    while (*s) {
        while (is_sep(*s)) s++;
        if (!*s) break;
        const wchar_t *start = s;
        while (*s && !is_sep(*s)) s++;
        size_t len = (size_t)(s - start);
        if (len == 1 && start[0] == L'.') return 0;
        if (len == 2 && start[0] == L'.' && start[1] == L'.') return 0;
    }
    return 1;
}

// Strips trailing path separators while keeping the drive root (`X:\`) intact.
static void strip_trailing_seps(wchar_t *s) {
    if (!s) return;
    size_t len = wcslen(s);
    while (len > 3 && is_sep(s[len - 1])) {
        s[--len] = 0;
    }
}

void sharex_win_restrict_dll_search(void) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
}

void sharex_win_attach_parent_console(void) {
    AttachConsole(ATTACH_PARENT_PROCESS);
}

static int is_trusted_sid_str(const wchar_t *sid, const wchar_t *user_sid) {
    if (!sid || !sid[0]) return 0;
    if (user_sid && wcscmp(sid, user_sid) == 0) return 1;
    if (wcscmp(sid, L"S-1-5-18") == 0) return 1;       // LocalSystem
    if (wcscmp(sid, L"S-1-5-32-544") == 0) return 1;   // Administrators
    if (wcscmp(sid, L"S-1-5-80-956008885-3418522649-1831038044-1853292631-2271478464") == 0) return 1; // TrustedInstaller
    return 0;
}

static wchar_t *current_user_sid_str(void) {
    HANDLE tok = NULL;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) return NULL;
    DWORD needed = 0;
    GetTokenInformation(tok, TokenUser, NULL, 0, &needed);
    if (needed == 0) { CloseHandle(tok); return NULL; }
    uint64_t *buf = (uint64_t *)calloc((needed + 7) / 8, sizeof(uint64_t));
    if (!buf) { CloseHandle(tok); return NULL; }
    wchar_t *out = NULL;
    if (GetTokenInformation(tok, TokenUser, buf, needed, &needed)) {
        TOKEN_USER *tu = (TOKEN_USER *)buf;
        LPWSTR s = NULL;
        if (ConvertSidToStringSidW(tu->User.Sid, &s) && s) {
            out = wcs_dup(s);
            LocalFree(s);
        }
    }
    free(buf);
    CloseHandle(tok);
    return out;
}

// Checks owner and DACL fields obtained from either GetNamedSecurityInfoW or GetSecurityInfo.
static int check_acl_from_sd(PSID owner, PACL dacl, const wchar_t *user_sid, uint8_t *err, uint64_t err_cap) {
    int ok = 1;
    LPWSTR owner_str = NULL;
    if (!owner || !ConvertSidToStringSidW(owner, &owner_str) || !is_trusted_sid_str(owner_str, user_sid)) {
        set_err(err, err_cap, "path belongs to an untrusted owner");
        ok = 0;
    }
    if (owner_str) LocalFree(owner_str);

    if (ok && !dacl) {
        set_err(err, err_cap, "path has NULL DACL (world writable)");
        ok = 0;
    }
    if (ok && dacl) {
        for (DWORD i = 0; i < (DWORD)dacl->AceCount; i++) {
            LPVOID ace_ptr = NULL;
            if (!GetAce(dacl, i, &ace_ptr) || !ace_ptr) {
                set_err(err, err_cap, "cannot inspect DACL entry");
                ok = 0;
                break;
            }
            ACE_HEADER *hdr = (ACE_HEADER *)ace_ptr;
            if (hdr->AceType == ACCESS_ALLOWED_ACE_TYPE ||
                hdr->AceType == ACCESS_ALLOWED_CALLBACK_ACE_TYPE ||
                hdr->AceType == ACCESS_ALLOWED_OBJECT_ACE_TYPE ||
                hdr->AceType == ACCESS_ALLOWED_CALLBACK_OBJECT_ACE_TYPE) {
                ACCESS_ALLOWED_ACE *aa = (ACCESS_ALLOWED_ACE *)ace_ptr;
                int inherit_only = (hdr->AceFlags & INHERIT_ONLY_ACE) != 0;
                int inherits = (hdr->AceFlags & (OBJECT_INHERIT_ACE | CONTAINER_INHERIT_ACE)) != 0;
                if ((!inherit_only || inherits) && (aa->Mask & SX_WRITE_RIGHTS) != 0) {
                    if (hdr->AceType == ACCESS_ALLOWED_OBJECT_ACE_TYPE ||
                        hdr->AceType == ACCESS_ALLOWED_CALLBACK_OBJECT_ACE_TYPE) {
                        set_err(err, err_cap, "path has untrusted object ACE with write rights");
                        ok = 0;
                        break;
                    }
                    LPWSTR ace_sid = NULL;
                    if (!ConvertSidToStringSidW((PSID)&aa->SidStart, &ace_sid) || !ace_sid) {
                        set_err(err, err_cap, "path has unreadable write ACE");
                        ok = 0;
                        break;
                    }
                    int allowed = (wcscmp(ace_sid, L"S-1-3-0") == 0) || is_trusted_sid_str(ace_sid, user_sid);
                    LocalFree(ace_sid);
                    if (!allowed) {
                        set_err(err, err_cap, "path grants write access to another user or group");
                        ok = 0;
                        break;
                    }
                }
            }
        }
    }
    return ok ? 0 : 1;
}

static int check_acl_and_owner(const wchar_t *path, const wchar_t *user_sid, uint8_t *err, uint64_t err_cap) {
    PSECURITY_DESCRIPTOR sd = NULL;
    PSID owner = NULL;
    PACL dacl = NULL;
    DWORD st = GetNamedSecurityInfoW(path, SE_FILE_OBJECT,
        OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
        &owner, NULL, &dacl, NULL, &sd);
    if (st != ERROR_SUCCESS) {
        set_err(err, err_cap, "cannot read Windows security descriptor");
        return 1;
    }
    int rc = check_acl_from_sd(owner, dacl, user_sid, err, err_cap);
    if (sd) LocalFree(sd);
    return rc;
}

static int check_acl_handle(HANDLE h, const wchar_t *user_sid, uint8_t *err, uint64_t err_cap) {
    PSECURITY_DESCRIPTOR sd = NULL;
    PSID owner = NULL;
    PACL dacl = NULL;
    DWORD st = GetSecurityInfo(h, SE_FILE_OBJECT,
        OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
        &owner, NULL, &dacl, NULL, &sd);
    if (st != ERROR_SUCCESS) {
        set_err(err, err_cap, "cannot read Windows security descriptor on pinned handle");
        return 1;
    }
    int rc = check_acl_from_sd(owner, dacl, user_sid, err, err_cap);
    if (sd) LocalFree(sd);
    return rc;
}

// Validates path (trailing separators stripped first) and every ancestor component back to
// drive root: rejects reparse points/junctions/symlinks and fails closed on attribute errors.
static int check_chain_wide(const wchar_t *path, const wchar_t *user_sid, int skip_leaf_acl, uint8_t *err, uint64_t err_cap) {
    if (!is_abs_win_no_dotdot(path)) {
        set_err(err, err_cap, "path must be absolute without dot components");
        return 1;
    }
    wchar_t *cur = wcs_dup(path);
    if (!cur) { set_err(err, err_cap, "out of memory"); return 1; }
    strip_trailing_seps(cur);

    DWORD attrs = GetFileAttributesW(cur);
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        free(cur);
        set_err(err, err_cap, "path does not exist or cannot be inspected");
        return 1;
    }
    if (attrs & FILE_ATTRIBUTE_REPARSE_POINT) {
        free(cur);
        set_err(err, err_cap, "path is a Windows reparse point or junction");
        return 1;
    }
    if (!skip_leaf_acl && check_acl_and_owner(cur, user_sid, err, err_cap) != 0) {
        free(cur);
        return 1;
    }

    size_t len = wcslen(cur);
    int rc = 0;
    while (len > 3) {
        size_t pos = len;
        while (pos > 0 && !is_sep(cur[pos - 1])) pos--;
        while (pos > 3 && is_sep(cur[pos - 1])) pos--;
        if (pos < 3) break;
        cur[pos] = 0;
        len = pos;
        DWORD pa = GetFileAttributesW(cur);
        if (pa == INVALID_FILE_ATTRIBUTES) {
            set_err(err, err_cap, "cannot inspect parent folder attributes");
            rc = 1;
            break;
        }
        if (pa & FILE_ATTRIBUTE_REPARSE_POINT) {
            set_err(err, err_cap, "parent folder is a Windows reparse point or junction");
            rc = 1;
            break;
        }
    }
    free(cur);
    return rc;
}

static int check_dll_dir_wide(const wchar_t *exe_path, const wchar_t *user_sid, uint8_t *err, uint64_t err_cap) {
    if (!is_abs_win_no_dotdot(exe_path)) {
        set_err(err, err_cap, "executable path must be absolute without dot components");
        return 1;
    }
    wchar_t *dir = wcs_dup(exe_path);
    if (!dir) { set_err(err, err_cap, "out of memory"); return 1; }
    size_t len = wcslen(dir);
    while (len > 0 && !is_sep(dir[len - 1])) len--;
    if (len == 0) {
        free(dir);
        set_err(err, err_cap, "cannot determine executable load folder");
        return 1;
    }
    dir[len] = 0;
    if (check_chain_wide(dir, user_sid, 0, err, err_cap) != 0) {
        free(dir);
        return 1;
    }
    size_t dlen = wcslen(dir);
    wchar_t *pat = (wchar_t *)calloc(dlen + 6, sizeof(wchar_t));
    if (!pat) { free(dir); set_err(err, err_cap, "out of memory"); return 1; }
    wcscpy(pat, dir);
    wcscat(pat, L"*.dll");
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    DWORD find_err = (h == INVALID_HANDLE_VALUE) ? GetLastError() : ERROR_SUCCESS;
    free(pat);
    int rc = 0;
    if (h == INVALID_HANDLE_VALUE) {
        if (find_err != ERROR_FILE_NOT_FOUND && find_err != ERROR_NO_MORE_FILES) {
            set_err(err, err_cap, "cannot scan DLLs in load folder");
            rc = 1;
        }
    } else {
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
                set_err(err, err_cap, "DLL in load folder is a reparse point or junction");
                rc = 1;
                break;
            }
            size_t flen = wcslen(fd.cFileName);
            wchar_t *fp = (wchar_t *)calloc(dlen + flen + 1, sizeof(wchar_t));
            if (!fp) {
                set_err(err, err_cap, "out of memory");
                rc = 1;
                break;
            }
            wcscpy(fp, dir);
            wcscat(fp, fd.cFileName);
            if (check_acl_and_owner(fp, user_sid, err, err_cap) != 0) {
                free(fp);
                rc = 1;
                break;
            }
            free(fp);
        } while (FindNextFileW(h, &fd));
        if (rc == 0) {
            DWORD next_err = GetLastError();
            if (next_err != ERROR_NO_MORE_FILES) {
                set_err(err, err_cap, "error while enumerating DLLs in load folder");
                rc = 1;
            }
        }
        FindClose(h);
    }
    free(dir);
    return rc;
}

uint32_t sharex_win_check_path_safe(const uint8_t *path_p, uint64_t path_n, uint8_t *err, uint64_t err_cap, uint32_t require_private_acl) {
    wchar_t *wpath = utf8_to_wide(path_p, path_n);
    if (!wpath) { set_err(err, err_cap, "invalid UTF-8 path"); return 1u; }
    wchar_t *user_sid = NULL;
    if (require_private_acl) {
        user_sid = current_user_sid_str();
        if (!user_sid) { free(wpath); set_err(err, err_cap, "cannot determine Windows user SID"); return 1u; }
    }
    int rc = check_chain_wide(wpath, user_sid, require_private_acl ? 0 : 1, err, err_cap);
    free(user_sid);
    free(wpath);
    return (uint32_t)rc;
}

// Checks that a Portable marker is a regular file (not a folder or reparse point)
// and, on volumes with persistent ACLs (NTFS/ReFS), is owned by the current user or a
// trusted system account. Does not inspect the file's DACL so user-unzipped copies in
// inherited-write folders still work. Volumes without FILE_PERSISTENT_ACLS (FAT/exFAT)
// are allowed. Fails closed if attributes, volume flags, or owner cannot be read.
uint32_t sharex_win_check_portable_marker(const uint8_t *path_p, uint64_t path_n, uint8_t *err, uint64_t err_cap) {
    wchar_t *wpath = utf8_to_wide(path_p, path_n);
    if (!wpath) {
        set_err(err, err_cap, "invalid UTF-8 portable marker path");
        return 1u;
    }
    HANDLE h = CreateFileW(wpath, READ_CONTROL | FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    free(wpath);
    if (h == INVALID_HANDLE_VALUE) {
        set_err(err, err_cap, "cannot open portable marker");
        return 1u;
    }
    BY_HANDLE_FILE_INFORMATION bfi;
    if (!GetFileInformationByHandle(h, &bfi) ||
        (bfi.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
        CloseHandle(h);
        set_err(err, err_cap, "portable marker is a folder or reparse point");
        return 1u;
    }
    DWORD fs_flags = 0;
    if (!GetVolumeInformationByHandleW(h, NULL, 0, NULL, NULL, &fs_flags, NULL, 0)) {
        CloseHandle(h);
        set_err(err, err_cap, "cannot inspect volume flags for portable marker");
        return 1u;
    }
    if ((fs_flags & FILE_PERSISTENT_ACLS) == 0) {
        CloseHandle(h);
        return 0u;
    }
    wchar_t *user_sid = current_user_sid_str();
    if (!user_sid) {
        CloseHandle(h);
        set_err(err, err_cap, "cannot determine Windows user SID");
        return 1u;
    }
    PSECURITY_DESCRIPTOR sd = NULL;
    PSID owner = NULL;
    DWORD st = GetSecurityInfo(h, SE_FILE_OBJECT, OWNER_SECURITY_INFORMATION,
        &owner, NULL, NULL, NULL, &sd);
    CloseHandle(h);
    if (st != ERROR_SUCCESS || !owner) {
        if (sd) LocalFree(sd);
        free(user_sid);
        set_err(err, err_cap, "cannot read owner of portable marker");
        return 1u;
    }
    LPWSTR owner_str = NULL;
    int ok = ConvertSidToStringSidW(owner, &owner_str) && is_trusted_sid_str(owner_str, user_sid);
    if (owner_str) LocalFree(owner_str);
    if (sd) LocalFree(sd);
    free(user_sid);
    if (!ok) {
        set_err(err, err_cap, "portable marker belongs to an untrusted owner");
        return 1u;
    }
    return 0u;
}

// SHA-256 of an already-pinned handle using Windows CNG (BCrypt).
static int hash_handle_sha256_hex(HANDLE h, char out_hex[65]) {
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0) != 0) return 1;
    DWORD obj_len = 0, cb = 0;
    if (BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&obj_len, sizeof(obj_len), &cb, 0) != 0) {
        BCryptCloseAlgorithmProvider(alg, 0);
        return 1;
    }
    PUCHAR obj = (PUCHAR)calloc(1, obj_len);
    if (!obj || BCryptCreateHash(alg, &hash, obj, obj_len, NULL, 0, 0) != 0) {
        free(obj);
        BCryptCloseAlgorithmProvider(alg, 0);
        return 1;
    }
    LARGE_INTEGER zero = { 0 };
    if (!SetFilePointerEx(h, zero, NULL, FILE_BEGIN)) {
        BCryptDestroyHash(hash);
        free(obj);
        BCryptCloseAlgorithmProvider(alg, 0);
        return 1;
    }
    uint8_t buf[65536];
    DWORD read = 0;
    int rc = 0;
    for (;;) {
        if (!ReadFile(h, buf, sizeof(buf), &read, NULL)) {
            rc = 1;
            break;
        }
        if (read == 0) break;
        if (BCryptHashData(hash, buf, read, 0) != 0) {
            rc = 1;
            break;
        }
    }
    uint8_t digest[32];
    if (rc == 0 && BCryptFinishHash(hash, digest, 32, 0) != 0) rc = 1;
    BCryptDestroyHash(hash);
    free(obj);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (rc != 0) return 1;
    static const char *HEX = "0123456789abcdef";
    for (int i = 0; i < 32; i++) {
        out_hex[i * 2] = HEX[(digest[i] >> 4) & 0xF];
        out_hex[i * 2 + 1] = HEX[digest[i] & 0xF];
    }
    out_hex[64] = 0;
    return 0;
}

typedef struct {
    int signed_ok;     // 0 = unsigned, 1 = valid signature, -1 = invalid/tampered/error
    wchar_t *subject;
    wchar_t *issuer;
} SignerInfo;

static void signer_info_free(SignerInfo *info) {
    if (!info) return;
    free(info->subject);
    free(info->issuer);
    info->subject = NULL;
    info->issuer = NULL;
}

static wchar_t *cert_name_dup(CERT_NAME_BLOB *blob) {
    if (!blob) return NULL;
    DWORD need = CertNameToStrW(X509_ASN_ENCODING, blob, CERT_X500_NAME_STR, NULL, 0);
    if (need <= 1) return NULL;
    wchar_t *buf = (wchar_t *)calloc((size_t)need, sizeof(wchar_t));
    if (!buf) return NULL;
    DWORD got = CertNameToStrW(X509_ASN_ENCODING, blob, CERT_X500_NAME_STR, buf, need);
    if (got != need || !buf[0]) {
        free(buf);
        return NULL;
    }
    return buf;
}

// Extracts Authenticode status and (subject, issuer) matching ShareX Canary's rule.
static SignerInfo verify_authenticode(const wchar_t *path, HANDLE pinned) {
    SignerInfo info;
    memset(&info, 0, sizeof(info));
    info.signed_ok = -1;

    WINTRUST_FILE_INFO file_info;
    memset(&file_info, 0, sizeof(file_info));
    file_info.cbStruct = sizeof(file_info);
    file_info.pcwszFilePath = path;
    if (pinned != NULL && pinned != INVALID_HANDLE_VALUE) {
        LARGE_INTEGER zero = { 0 };
        if (!SetFilePointerEx(pinned, zero, NULL, FILE_BEGIN)) {
            return info;
        }
        file_info.hFile = pinned;
    }

    WINTRUST_DATA wtd;
    memset(&wtd, 0, sizeof(wtd));
    wtd.cbStruct = sizeof(wtd);
    wtd.dwUIChoice = WTD_UI_NONE;
    wtd.fdwRevocationChecks = WTD_REVOKE_NONE;
    wtd.dwUnionChoice = WTD_CHOICE_FILE;
    wtd.pFile = &file_info;
    wtd.dwStateAction = WTD_STATEACTION_VERIFY;
    wtd.dwProvFlags = 0;

    GUID policy = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    LONG st = WinVerifyTrust(NULL, &policy, &wtd);
    if (st == TRUST_E_NOSIGNATURE) {
        DWORD trust_err = GetLastError();
        wtd.dwStateAction = WTD_STATEACTION_CLOSE;
        WinVerifyTrust(NULL, &policy, &wtd);
        if (trust_err == TRUST_E_NOSIGNATURE ||
            trust_err == TRUST_E_SUBJECT_FORM_UNKNOWN ||
            trust_err == TRUST_E_PROVIDER_UNKNOWN) {
            info.signed_ok = 0;
        } else {
            info.signed_ok = -1;
        }
        return info;
    }
    if (st != ERROR_SUCCESS) {
        wtd.dwStateAction = WTD_STATEACTION_CLOSE;
        WinVerifyTrust(NULL, &policy, &wtd);
        info.signed_ok = -1;
        return info;
    }

    CRYPT_PROVIDER_DATA *pdata = WTHelperProvDataFromStateData(wtd.hWVTStateData);
    CRYPT_PROVIDER_SGNR *sgnr = pdata ? WTHelperGetProvSignerFromChain(pdata, 0, FALSE, 0) : NULL;
    CRYPT_PROVIDER_CERT *cert = sgnr ? WTHelperGetProvCertFromChain(sgnr, 0) : NULL;
    if (cert && cert->pCert && cert->pCert->pCertInfo) {
        wchar_t *subj = cert_name_dup(&cert->pCert->pCertInfo->Subject);
        wchar_t *iss = cert_name_dup(&cert->pCert->pCertInfo->Issuer);
        if (subj && iss) {
            info.subject = subj;
            info.issuer = iss;
            info.signed_ok = 1;
        } else {
            free(subj);
            free(iss);
            info.signed_ok = -1;
        }
    } else {
        info.signed_ok = -1;
    }
    wtd.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust(NULL, &policy, &wtd);
    return info;
}

static int valid_handle(HANDLE h) {
    return h != NULL && h != INVALID_HANDLE_VALUE;
}

// Single native operation: open+pin exe first with FILE_SHARE_READ, validate ACL on pinned handle
// (when require_private_acl != 0; skipped only in portable launch_without_slots fallback matching
// ShareX Canary), validate parent chain (& DLL dir when require_private_acl != 0) while pinned,
// verify SHA-256 while pinned, enforce Canary Authenticode publisher continuity rule, spawn child
// while pinned, wait for exit code, release pin.
// Returns 0 on launch+wait success (exit code in out_exit4), nonzero on security/launch failure.
uint32_t sharex_win_pin_check_and_spawn(
    const uint8_t *launcher_p, uint64_t launcher_n,
    const uint8_t *exe_p, uint64_t exe_n,
    const uint8_t *sha64_p, uint64_t sha64_n,
    const uint8_t *cwd_p, uint64_t cwd_n,
    const uint8_t *cmdline_p, uint64_t cmdline_n,
    const uint8_t *env_p, uint64_t env_n,
    uint8_t *out_exit4, uint64_t exit_cap,
    uint8_t *err, uint64_t err_cap,
    uint32_t require_private_acl
) {
    if (!out_exit4 || exit_cap < 4 || !sha64_p || sha64_n != 64 || !launcher_p || !exe_p || !cmdline_p) {
        set_err(err, err_cap, "invalid arguments to pin_check_and_spawn");
        return 2u;
    }
    if (has_embedded_nul(launcher_p, launcher_n) ||
        has_embedded_nul(exe_p, exe_n) ||
        has_embedded_nul(cwd_p, cwd_n) ||
        has_embedded_nul(cmdline_p, cmdline_n)) {
        set_err(err, err_cap, "embedded NUL byte in launcher path, cwd, or command line");
        return 2u;
    }
    memset(out_exit4, 0, 4);

    wchar_t *launcher = utf8_to_wide(launcher_p, launcher_n);
    wchar_t *exe = utf8_to_wide(exe_p, exe_n);
    wchar_t *cwd = utf8_to_wide(cwd_p, cwd_n);
    wchar_t *cmdline = utf8_to_wide(cmdline_p, cmdline_n);
    wchar_t *env = utf8_buf_to_wide_multi(env_p, env_n);
    wchar_t *user_sid = current_user_sid_str();
    if (!launcher || !exe || !cwd || !cmdline || !env || !user_sid) {
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "invalid input, environment block, or SID failure");
        return 1u;
    }
    if (!is_abs_win_no_dotdot(launcher) || !is_abs_win_no_dotdot(exe)) {
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "launcher and executable paths must be absolute without dot components");
        return 3u;
    }

    // Pin executable FIRST so ACL, chain, DLL dir, SHA-256, Authenticode, and CreateProcessW all
    // bind to the exact opened file object without pre-pin TOCTOU.
    HANDLE pinned = CreateFileW(exe, GENERIC_READ | READ_CONTROL, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (pinned == INVALID_HANDLE_VALUE) {
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "could not pin executable for verification");
        return 3u;
    }
    BY_HANDLE_FILE_INFORMATION bfi;
    if (!GetFileInformationByHandle(pinned, &bfi) ||
        (bfi.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
        CloseHandle(pinned);
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "pinned target is a directory or reparse point");
        return 3u;
    }
    int acl_rc = require_private_acl
        ? (check_acl_handle(pinned, user_sid, err, err_cap) != 0 ||
           check_chain_wide(exe, user_sid, 1, err, err_cap) != 0 ||
           check_dll_dir_wide(exe, user_sid, err, err_cap) != 0)
        : (check_chain_wide(exe, user_sid, 1, err, err_cap) != 0);
    if (acl_rc) {
        CloseHandle(pinned);
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        return 3u;
    }

    char got_hex[65];
    if (hash_handle_sha256_hex(pinned, got_hex) != 0) {
        CloseHandle(pinned);
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "could not hash pinned executable");
        return 3u;
    }
    if (memcmp(got_hex, sha64_p, 64) != 0) {
        CloseHandle(pinned);
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "executable SHA-256 mismatch while pinned");
        return 4u;
    }

    // Also pin launcher read-only during its Authenticode check so both files are checked on handle.
    HANDLE pinned_launcher = CreateFileW(launcher, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                         FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (pinned_launcher == INVALID_HANDLE_VALUE) {
        CloseHandle(pinned);
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "could not open launcher for Authenticode verification");
        return 5u;
    }
    BY_HANDLE_FILE_INFORMATION lbfi;
    if (!GetFileInformationByHandle(pinned_launcher, &lbfi) ||
        (lbfi.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
        CloseHandle(pinned_launcher);
        CloseHandle(pinned);
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "pinned launcher is a directory or reparse point");
        return 5u;
    }
    SignerInfo ls = verify_authenticode(launcher, pinned_launcher);
    CloseHandle(pinned_launcher);
    SignerInfo ps = verify_authenticode(exe, pinned);
    if (ls.signed_ok < 0) {
        signer_info_free(&ls); signer_info_free(&ps);
        CloseHandle(pinned);
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "launcher Authenticode signature is invalid");
        return 5u;
    }
    if (ps.signed_ok < 0) {
        signer_info_free(&ls); signer_info_free(&ps);
        CloseHandle(pinned);
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "program Authenticode signature is invalid");
        return 5u;
    }
    if (ls.signed_ok == 1) {
        if (ps.signed_ok != 1) {
            signer_info_free(&ls); signer_info_free(&ps);
            CloseHandle(pinned);
            free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
            set_err(err, err_cap, "program is unsigned but launcher is signed");
            return 5u;
        }
        if (wcscmp(ls.subject, ps.subject) != 0 || wcscmp(ls.issuer, ps.issuer) != 0) {
            signer_info_free(&ls); signer_info_free(&ps);
            CloseHandle(pinned);
            free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
            set_err(err, err_cap, "program is not signed by the same publisher as the launcher");
            return 5u;
        }
    }
    signer_info_free(&ls);
    signer_info_free(&ps);

    // Forward caller's stdio handles (matching ShareX Canary) so redirected CLI output works.
    STARTUPINFOW parent_si;
    memset(&parent_si, 0, sizeof(parent_si));
    parent_si.cb = sizeof(parent_si);
    GetStartupInfoW(&parent_si);

    STARTUPINFOW si;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    if (parent_si.dwFlags & STARTF_USESHOWWINDOW) {
        si.dwFlags |= STARTF_USESHOWWINDOW;
        si.wShowWindow = parent_si.wShowWindow;
    }
    HANDLE h_in = (parent_si.dwFlags & STARTF_USESTDHANDLES) ? parent_si.hStdInput : GetStdHandle(STD_INPUT_HANDLE);
    HANDLE h_out = (parent_si.dwFlags & STARTF_USESTDHANDLES) ? parent_si.hStdOutput : GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE h_err = (parent_si.dwFlags & STARTF_USESTDHANDLES) ? parent_si.hStdError : GetStdHandle(STD_ERROR_HANDLE);
    BOOL inherit_handles = FALSE;
    if (valid_handle(h_in) || valid_handle(h_out) || valid_handle(h_err)) {
        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdInput = valid_handle(h_in) ? h_in : NULL;
        si.hStdOutput = valid_handle(h_out) ? h_out : NULL;
        si.hStdError = valid_handle(h_err) ? h_err : NULL;
        inherit_handles = TRUE;
    }

    PROCESS_INFORMATION pi;
    memset(&pi, 0, sizeof(pi));
    DWORD flags = CREATE_UNICODE_ENVIRONMENT;
    BOOL ok = CreateProcessW(exe, cmdline, NULL, NULL, inherit_handles, flags, env, cwd[0] ? cwd : NULL, &si, &pi);
    // Keep pin handle open through CreateProcessW, then release once the kernel holds the image section.
    CloseHandle(pinned);
    free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
    if (!ok) {
        set_err(err, err_cap, "CreateProcessW failed");
        return 6u;
    }
    DWORD waited = WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    if (waited != WAIT_OBJECT_0 || !GetExitCodeProcess(pi.hProcess, &code)) {
        code = 1;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    uint32_t c32 = (uint32_t)code;
    memcpy(out_exit4, &c32, 4);
    return 0u;
}

static HANDLE g_app_mutex = NULL;

uint32_t sharex_win_hold_app_mutex(const uint8_t *name_p, uint64_t name_n) {
    if (g_app_mutex != NULL) return 0u;
    if (!name_p || name_n == 0 || name_n > 240) return 2u;
    wchar_t *wname = utf8_to_wide(name_p, name_n);
    if (!wname) return 2u;
    HANDLE h = CreateMutexW(NULL, FALSE, wname);
    free(wname);
    if (!h) return 1u;
    g_app_mutex = h;
    return 0u;
}
#else
static void set_err_stub(uint8_t *buf, uint64_t cap, const char *msg) {
    if (!buf || cap == 0) return;
    size_t n = strlen(msg);
    if (n >= (size_t)cap) n = (size_t)cap - 1;
    memcpy(buf, msg, n);
    buf[n] = 0;
}

void sharex_win_restrict_dll_search(void) {}
void sharex_win_attach_parent_console(void) {}
uint32_t sharex_win_hold_app_mutex(const uint8_t *name_p, uint64_t name_n) {
    (void)name_p; (void)name_n;
    return 0u;
}

uint32_t sharex_win_check_path_safe(const uint8_t *path_p, uint64_t path_n, uint8_t *err, uint64_t err_cap, uint32_t require_private_acl) {
    (void)path_p; (void)path_n; (void)require_private_acl;
    set_err_stub(err, err_cap, "Windows security check is only supported on Windows");
    return 1u;
}

uint32_t sharex_win_check_portable_marker(const uint8_t *path_p, uint64_t path_n, uint8_t *err, uint64_t err_cap) {
    (void)path_p; (void)path_n;
    set_err_stub(err, err_cap, "Windows portable marker check is only supported on Windows");
    return 1u;
}

uint32_t sharex_win_pin_check_and_spawn(
    const uint8_t *launcher_p, uint64_t launcher_n,
    const uint8_t *exe_p, uint64_t exe_n,
    const uint8_t *sha64_p, uint64_t sha64_n,
    const uint8_t *cwd_p, uint64_t cwd_n,
    const uint8_t *cmdline_p, uint64_t cmdline_n,
    const uint8_t *env_p, uint64_t env_n,
    uint8_t *out_exit4, uint64_t exit_cap,
    uint8_t *err, uint64_t err_cap,
    uint32_t require_private_acl
) {
    (void)launcher_p; (void)launcher_n; (void)exe_p; (void)exe_n;
    (void)sha64_p; (void)sha64_n; (void)cwd_p; (void)cwd_n;
    (void)cmdline_p; (void)cmdline_n; (void)env_p; (void)env_n;
    (void)require_private_acl;
    if (out_exit4 && exit_cap >= 4) memset(out_exit4, 0, 4);
    set_err_stub(err, err_cap, "Windows pin/check/spawn is only supported on Windows");
    return 1u;
}
#endif
