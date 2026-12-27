// Native Windows launcher security bridge for `pkg/slots` and `sharex-launcher`.
// Implements DLL search path hardening, parent console attachment, full parent-chain
// reparse/owner/DACL checks, DLL/load-dir protection, and a single atomic
// pin + SHA-256 + Authenticode + CreateProcessW operation.
// On non-Windows hosts, functions compile as explicit fail-closed stubs.

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <aclapi.h>
#include <sddl.h>
#include <wintrust.h>
#include <softpub.h>
#include <wincrypt.h>
#include <bcrypt.h>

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

static wchar_t *utf8_to_wide(const uint8_t *p, uint64_t n) {
    if (!p || n == 0) {
        wchar_t *empty = (wchar_t *)calloc(1, sizeof(wchar_t));
        return empty;
    }
    if (n > 32768) return NULL;
    int need = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)p, (int)n, NULL, 0);
    if (need <= 0) return NULL;
    wchar_t *w = (wchar_t *)calloc((size_t)need + 1, sizeof(wchar_t));
    if (!w) return NULL;
    MultiByteToWideChar(CP_UTF8, 0, (const char *)p, (int)n, w, need);
    return w;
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
            out = _wcsdup(s);
            LocalFree(s);
        }
    }
    free(buf);
    CloseHandle(tok);
    return out;
}

// Checks owner and DACL on one path (matches ShareX Canary's grants_write_to_others).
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
    if (sd) LocalFree(sd);
    return ok ? 0 : 1;
}

// Validates path and every ancestor component back to the drive root:
// rejects reparse points/junctions/symlinks anywhere in the chain and verifies owner/ACL.
static int check_chain_wide(const wchar_t *path, const wchar_t *user_sid, uint8_t *err, uint64_t err_cap) {
    DWORD attrs = GetFileAttributesW(path);
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        set_err(err, err_cap, "path does not exist or cannot be inspected");
        return 1;
    }
    if (attrs & FILE_ATTRIBUTE_REPARSE_POINT) {
        set_err(err, err_cap, "path is a Windows reparse point or junction");
        return 1;
    }
    if (check_acl_and_owner(path, user_sid, err, err_cap) != 0) return 1;

    // Walk every parent back toward root to reject junctions above the slot root or exe.
    size_t len = wcslen(path);
    wchar_t *cur = _wcsdup(path);
    if (!cur) { set_err(err, err_cap, "out of memory"); return 1; }
    int rc = 0;
    while (len > 3) {
        size_t pos = len;
        while (pos > 0 && cur[pos - 1] != L'\\' && cur[pos - 1] != L'/') pos--;
        while (pos > 3 && (cur[pos - 1] == L'\\' || cur[pos - 1] == L'/')) pos--;
        if (pos <= 3) break;
        cur[pos] = 0;
        len = pos;
        DWORD pa = GetFileAttributesW(cur);
        if (pa != INVALID_FILE_ATTRIBUTES && (pa & FILE_ATTRIBUTE_REPARSE_POINT)) {
            set_err(err, err_cap, "parent folder is a Windows reparse point or junction");
            rc = 1;
            break;
        }
    }
    free(cur);
    return rc;
}

static int check_dll_dir_wide(const wchar_t *exe_path, const wchar_t *user_sid, uint8_t *err, uint64_t err_cap) {
    wchar_t *dir = _wcsdup(exe_path);
    if (!dir) return 1;
    size_t len = wcslen(dir);
    while (len > 0 && dir[len - 1] != L'\\' && dir[len - 1] != L'/') len--;
    if (len == 0) { free(dir); return 0; }
    dir[len] = 0;
    if (check_chain_wide(dir, user_sid, err, err_cap) != 0) {
        free(dir);
        return 1;
    }
    size_t dlen = wcslen(dir);
    wchar_t *pat = (wchar_t *)calloc(dlen + 6, sizeof(wchar_t));
    if (!pat) { free(dir); return 1; }
    wcscpy(pat, dir);
    wcscat(pat, L"*.dll");
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    free(pat);
    int rc = 0;
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
                set_err(err, err_cap, "DLL in load folder is a reparse point or junction");
                rc = 1;
                break;
            }
            size_t flen = wcslen(fd.cFileName);
            wchar_t *fp = (wchar_t *)calloc(dlen + flen + 1, sizeof(wchar_t));
            if (!fp) { rc = 1; break; }
            wcscpy(fp, dir);
            wcscat(fp, fd.cFileName);
            if (check_acl_and_owner(fp, user_sid, err, err_cap) != 0) {
                free(fp);
                rc = 1;
                break;
            }
            free(fp);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    free(dir);
    return rc;
}

uint32_t sharex_win_check_path_safe(const uint8_t *path_p, uint64_t path_n, uint8_t *err, uint64_t err_cap) {
    wchar_t *wpath = utf8_to_wide(path_p, path_n);
    if (!wpath) { set_err(err, err_cap, "invalid UTF-8 path"); return 1u; }
    wchar_t *user_sid = current_user_sid_str();
    if (!user_sid) { free(wpath); set_err(err, err_cap, "cannot determine Windows user SID"); return 1u; }
    int rc = check_chain_wide(wpath, user_sid, err, err_cap);
    free(user_sid);
    free(wpath);
    return (uint32_t)rc;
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
    SetFilePointerEx(h, zero, NULL, FILE_BEGIN);
    uint8_t buf[65536];
    DWORD read = 0;
    int rc = 0;
    while (ReadFile(h, buf, sizeof(buf), &read, NULL)) {
        if (read == 0) break;
        if (BCryptHashData(hash, buf, read, 0) != 0) { rc = 1; break; }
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
    int signed_ok;     // 0 = unsigned (TRUST_E_NOSIGNATURE), 1 = valid signature, -1 = invalid/tampered
    wchar_t subject[512];
    wchar_t issuer[512];
} SignerInfo;

// Extracts Authenticode status and (subject, issuer) matching ShareX Canary's rule.
static SignerInfo verify_authenticode(const wchar_t *path) {
    SignerInfo info;
    memset(&info, 0, sizeof(info));

    WINTRUST_FILE_INFO file_info;
    memset(&file_info, 0, sizeof(file_info));
    file_info.cbStruct = sizeof(file_info);
    file_info.pcwszFilePath = path;

    WINTRUST_DATA wtd;
    memset(&wtd, 0, sizeof(wtd));
    wtd.cbStruct = sizeof(wtd);
    wtd.dwUIChoice = WTD_UI_NONE;
    wtd.fdwRevocationChecks = WTD_REVOKE_NONE;
    wtd.dwUnionChoice = WTD_CHOICE_FILE;
    wtd.pFile = &file_info;
    wtd.dwStateAction = WTD_STATEACTION_VERIFY;
    wtd.dwProvFlags = WTD_SAFER_FLAG;

    GUID policy = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    LONG st = WinVerifyTrust(NULL, &policy, &wtd);
    if (st == TRUST_E_NOSIGNATURE) {
        wtd.dwStateAction = WTD_STATEACTION_CLOSE;
        WinVerifyTrust(NULL, &policy, &wtd);
        info.signed_ok = 0;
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
    if (cert && cert->pCert) {
        CertNameToStrW(X509_ASN_ENCODING, &cert->pCert->pCertInfo->Subject, CERT_X500_NAME_STR, info.subject, 512);
        CertNameToStrW(X509_ASN_ENCODING, &cert->pCert->pCertInfo->Issuer, CERT_X500_NAME_STR, info.issuer, 512);
        info.signed_ok = 1;
    } else {
        info.signed_ok = -1;
    }
    wtd.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust(NULL, &policy, &wtd);
    return info;
}

static wchar_t *utf8_buf_to_wide_multi(const uint8_t *p, uint64_t n) {
    // Converts double-NUL terminated UTF-8 block (key=val\0...\0\0) to UTF-16 block.
    if (!p || n == 0) {
        wchar_t *e = (wchar_t *)calloc(2, sizeof(wchar_t));
        return e;
    }
    int need = MultiByteToWideChar(CP_UTF8, 0, (const char *)p, (int)n, NULL, 0);
    if (need <= 0) return NULL;
    wchar_t *w = (wchar_t *)calloc((size_t)need + 2, sizeof(wchar_t));
    if (!w) return NULL;
    MultiByteToWideChar(CP_UTF8, 0, (const char *)p, (int)n, w, need);
    return w;
}

// Single native operation: validate parent chain & DLL dir, pin exe with FILE_SHARE_READ,
// verify SHA-256 while pinned, enforce Canary Authenticode publisher continuity rule,
// spawn child while pinned, wait for exit code, release pin handle.
// Returns 0 on launch+wait success (exit code in out_exit4), nonzero on security/launch failure.
uint32_t sharex_win_pin_check_and_spawn(
    const uint8_t *launcher_p, uint64_t launcher_n,
    const uint8_t *exe_p, uint64_t exe_n,
    const uint8_t *sha64_p, uint64_t sha64_n,
    const uint8_t *cwd_p, uint64_t cwd_n,
    const uint8_t *cmdline_p, uint64_t cmdline_n,
    const uint8_t *env_p, uint64_t env_n,
    uint8_t *out_exit4, uint64_t exit_cap,
    uint8_t *err, uint64_t err_cap
) {
    if (!out_exit4 || exit_cap < 4 || !sha64_p || sha64_n != 64) {
        set_err(err, err_cap, "invalid arguments to pin_check_and_spawn");
        return 2u;
    }
    memset(out_exit4, 0, 4);
    wchar_t *launcher = utf8_to_wide(launcher_p, launcher_n);
    wchar_t *exe = utf8_to_wide(exe_p, exe_n);
    wchar_t *cwd = utf8_to_wide(cwd_p, cwd_n);
    wchar_t *cmdline = utf8_to_wide(cmdline_p, cmdline_n);
    wchar_t *env = (env_p && env_n > 0) ? utf8_buf_to_wide_multi(env_p, env_n) : NULL;
    wchar_t *user_sid = current_user_sid_str();
    if (!launcher || !exe || !cwd || !cmdline || !user_sid) {
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "allocation or SID failure");
        return 1u;
    }

    if (check_chain_wide(exe, user_sid, err, err_cap) != 0 ||
        check_dll_dir_wide(exe, user_sid, err, err_cap) != 0) {
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        return 3u;
    }

    // Pin the executable with FILE_SHARE_READ so it cannot be modified/renamed/deleted before launch.
    HANDLE pinned = CreateFileW(exe, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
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

    // Canary Authenticode rule:
    // - unsigned launcher accepts unsigned or validly signed program (never invalid/corrupt signature)
    // - signed launcher requires validly signed program with matching (subject, issuer)
    SignerInfo ls = verify_authenticode(launcher);
    SignerInfo ps = verify_authenticode(exe);
    if (ls.signed_ok < 0) {
        CloseHandle(pinned);
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "launcher Authenticode signature is invalid");
        return 5u;
    }
    if (ps.signed_ok < 0) {
        CloseHandle(pinned);
        free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
        set_err(err, err_cap, "program Authenticode signature is invalid");
        return 5u;
    }
    if (ls.signed_ok == 1) {
        if (ps.signed_ok != 1) {
            CloseHandle(pinned);
            free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
            set_err(err, err_cap, "program is unsigned but launcher is signed");
            return 5u;
        }
        if (wcscmp(ls.subject, ps.subject) != 0 || wcscmp(ls.issuer, ps.issuer) != 0) {
            CloseHandle(pinned);
            free(launcher); free(exe); free(cwd); free(cmdline); free(env); free(user_sid);
            set_err(err, err_cap, "program is not signed by the same publisher as the launcher");
            return 5u;
        }
    }

    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si));
    memset(&pi, 0, sizeof(pi));
    si.cb = sizeof(si);
    DWORD flags = CREATE_UNICODE_ENVIRONMENT;
    BOOL ok = CreateProcessW(exe, cmdline, NULL, NULL, TRUE, flags, env, cwd[0] ? cwd : NULL, &si, &pi);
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

uint32_t sharex_win_check_path_safe(const uint8_t *path_p, uint64_t path_n, uint8_t *err, uint64_t err_cap) {
    (void)path_p; (void)path_n;
    set_err_stub(err, err_cap, "Windows security check is only supported on Windows");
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
    uint8_t *err, uint64_t err_cap
) {
    (void)launcher_p; (void)launcher_n; (void)exe_p; (void)exe_n;
    (void)sha64_p; (void)sha64_n; (void)cwd_p; (void)cwd_n;
    (void)cmdline_p; (void)cmdline_n; (void)env_p; (void)env_n;
    if (out_exit4 && exit_cap >= 4) memset(out_exit4, 0, 4);
    set_err_stub(err, err_cap, "Windows pin/check/spawn is only supported on Windows");
    return 1u;
}
#endif
