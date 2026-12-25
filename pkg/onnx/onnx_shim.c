// A small bridge to Microsoft's ONNX Runtime. The library is opened from an explicit path (absolute or relative with
// a directory separator, never by a bare name), and only when a model is first used. Sessions are numbers into a fixed
// table, so a wrong or closed one is an error, not a crash. See contracts/onnx.md.
#ifdef _WIN32
#include <windows.h>
typedef SRWLOCK OnnxLock;
#define ONNX_LOCK_INIT SRWLOCK_INIT
static inline void onnx_lock(OnnxLock *l) { AcquireSRWLockExclusive(l); }
static inline void onnx_unlock(OnnxLock *l) { ReleaseSRWLockExclusive(l); }
static inline int onnx_trylock(OnnxLock *l) { return TryAcquireSRWLockExclusive(l) ? 0 : 1; }
typedef HMODULE OnnxLib;
#else
#include <dlfcn.h>
#include <pthread.h>
typedef pthread_mutex_t OnnxLock;
#define ONNX_LOCK_INIT PTHREAD_MUTEX_INITIALIZER
static inline void onnx_lock(OnnxLock *l) { pthread_mutex_lock(l); }
static inline void onnx_unlock(OnnxLock *l) { pthread_mutex_unlock(l); }
static inline int onnx_trylock(OnnxLock *l) { return pthread_mutex_trylock(l); }
typedef void *OnnxLib;
#endif
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 1.23 is the last ONNX Runtime with an Intel Mac build. Every function used here is older than that.
#define API_VERSION 23u
#define SESSIONS 8u
#define MAX_RANK 8u
#define MAX_OUTPUT_ELEMENTS 67108864ULL
#define TENSOR_FLOAT 1

#define OK 0
#define FAILED 1
#define NOT_FLOAT 2
#define NOT_LOADED 3

typedef struct Status Status;
typedef struct {
    const void *(*get_api)(uint32_t version);
    const char *(*get_version)(void);
} ApiBase;

// The places of the functions in `struct OrtApi` of onnxruntime_c_api.h. New ones are only ever added at the end.
enum {
    GET_ERROR_MESSAGE = 2,
    CREATE_ENV = 3,
    CREATE_SESSION = 7,
    RUN = 9,
    CREATE_SESSION_OPTIONS = 10,
    SESSION_GET_INPUT_COUNT = 30,
    SESSION_GET_OUTPUT_COUNT = 31,
    SESSION_GET_INPUT_TYPE_INFO = 33,
    SESSION_GET_INPUT_NAME = 36,
    SESSION_GET_OUTPUT_NAME = 37,
    CREATE_TENSOR_WITH_DATA = 49,
    IS_TENSOR = 50,
    GET_TENSOR_MUTABLE_DATA = 51,
    CAST_TYPE_INFO_TO_TENSOR_INFO = 55,
    GET_TENSOR_ELEMENT_TYPE = 60,
    GET_DIMENSIONS_COUNT = 61,
    GET_DIMENSIONS = 62,
    GET_TENSOR_SHAPE_ELEMENT_COUNT = 64,
    GET_TENSOR_TYPE_AND_SHAPE = 65,
    CREATE_CPU_MEMORY_INFO = 69,
    ALLOCATOR_FREE = 76,
    GET_ALLOCATOR = 78,
    RELEASE_ENV = 92,
    RELEASE_STATUS = 93,
    RELEASE_MEMORY_INFO = 94,
    RELEASE_SESSION = 95,
    RELEASE_VALUE = 96,
    RELEASE_TYPE_INFO = 98,
    RELEASE_TENSOR_INFO = 99,
    RELEASE_SESSION_OPTIONS = 100
};

#ifndef ONNX_SHIM_CHECK

typedef void (*AnyFn)(void);

typedef struct {
    OnnxLock lock;
    uint32_t round;
    void *session;
    char *input;
    char *output;
    void *result;
} Slot;

static OnnxLock load_lock = ONNX_LOCK_INIT;
static const AnyFn *api;
static void *env;
static Slot slots[SESSIONS] = {
    {.lock = ONNX_LOCK_INIT}, {.lock = ONNX_LOCK_INIT}, {.lock = ONNX_LOCK_INIT},
    {.lock = ONNX_LOCK_INIT}, {.lock = ONNX_LOCK_INIT}, {.lock = ONNX_LOCK_INIT},
    {.lock = ONNX_LOCK_INIT}, {.lock = ONNX_LOCK_INIT},
};

#define CALL(slot, type) ((type)api[slot])

typedef Status *(*MakeFn)(void **);
typedef Status *(*CountFn)(const void *, size_t *);
typedef Status *(*NameFn)(const void *, size_t, void *, char **);
typedef void (*FreeFn)(void *);

// Text goes back with a zero byte at its end, cut when the room is too small.
static void say(uint8_t *err, uint64_t room, const char *text) {
    if (room == 0) return;
    size_t n = strlen(text);
    if (n > room - 1) n = (size_t)room - 1;
    memcpy(err, text, n);
    err[n] = 0;
}

// 1 when the call failed; its message is copied and the status freed.
static int bad(Status *s, uint8_t *err, uint64_t room) {
    if (!s) return 0;
    const char *msg = CALL(GET_ERROR_MESSAGE, const char *(*)(const Status *))(s);
    say(err, room, msg ? msg : "ONNX Runtime error");
    CALL(RELEASE_STATUS, void (*)(Status *))(s);
    return 1;
}

static char *path_of(const uint8_t *path, uint64_t n) {
    if (n == 0 || n > 4095 || memchr(path, 0, (size_t)n)) return NULL;
    char *s = malloc((size_t)n + 1);
    if (!s) return NULL;
    memcpy(s, path, (size_t)n);
    s[n] = 0;
    return s;
}

#ifdef _WIN32
static wchar_t *utf8_to_wide(const char *s) {
    int needed = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, NULL, 0);
    if (needed <= 0) return NULL;
    wchar_t *w = malloc((size_t)needed * sizeof(wchar_t));
    if (!w) return NULL;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, w, needed) <= 0) {
        free(w);
        return NULL;
    }
    return w;
}

static void close_lib(OnnxLib lib) {
    if (lib) FreeLibrary(lib);
}
#else
static void close_lib(OnnxLib lib) {
    if (lib) dlclose(lib);
}
#endif

// Opens the library at the explicit path `path` once for the life of the program.
int32_t blood_onnx_load(const uint8_t *path, uint64_t path_len, uint8_t *err, uint64_t room) {
    onnx_lock(&load_lock);
    if (env) {
        onnx_unlock(&load_lock);
        return OK;
    }
    int32_t code = FAILED;
    char *name = path_of(path, path_len);
    OnnxLib opened_lib = NULL;
    int installed_api = 0;
#ifdef _WIN32
    if (!name || (!strchr(name, '\\') && !strchr(name, '/'))) {
        say(err, room, "the path of the library must include a directory");
        goto done;
    }
#else
    if (!name || !strchr(name, '/')) {
        say(err, room, "the path of the library must include a directory");
        goto done;
    }
#endif
    if (!api) {
        const ApiBase *(*base)(void) = NULL;
#ifdef _WIN32
        wchar_t *wname = utf8_to_wide(name);
        if (!wname) {
            say(err, room, "the path of the library is not valid UTF-8");
            goto done;
        }
        DWORD req = GetFullPathNameW(wname, 0, NULL, NULL);
        wchar_t *wfull = req > 0 ? malloc((size_t)req * sizeof(wchar_t)) : NULL;
        if (!wfull || GetFullPathNameW(wname, req, wfull, NULL) == 0) {
            free(wfull);
            free(wname);
            say(err, room, "the path of the library could not be resolved");
            goto done;
        }
        free(wname);
        opened_lib = LoadLibraryExW(wfull, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
        free(wfull);
        if (!opened_lib) {
            char text[96];
            snprintf(text, sizeof text, "the library could not be opened (error %lu)", (unsigned long)GetLastError());
            say(err, room, text);
            goto done;
        }
        FARPROC found = GetProcAddress(opened_lib, "OrtGetApiBase");
        if (found) memcpy(&base, &found, sizeof base);
#else
        char *resolved = realpath(name, NULL);
        if (!resolved) {
            say(err, room, "the path of the library could not be resolved");
            goto done;
        }
        opened_lib = dlopen(resolved, RTLD_NOW | RTLD_LOCAL);
        free(resolved);
        if (!opened_lib) {
            const char *why = dlerror();
            say(err, room, why ? why : "the library could not be opened");
            goto done;
        }
        void *found = dlsym(opened_lib, "OrtGetApiBase");
        if (found) memcpy(&base, &found, sizeof base);
#endif
        const ApiBase *b = base ? base() : NULL;
        const void *table = (b && b->get_api) ? b->get_api(API_VERSION) : NULL;
        if (!table) {
            const char *ver = (b && b->get_version) ? b->get_version() : NULL;
            if (!ver) ver = "another library";
            char text[160];
            snprintf(text, sizeof text, "version 1.%u or newer is needed, this is %s", API_VERSION, ver);
            say(err, room, text);
            close_lib(opened_lib);
            opened_lib = NULL;
            goto done;
        }
        api = (const AnyFn *)table;
        installed_api = 1;
    }
    // Level 3: errors only.
    void *made = NULL;
    if (bad(CALL(CREATE_ENV, Status *(*)(int, const char *, void **))(3, "ShareX", &made), err, room)) {
        if (installed_api) {
            api = NULL;
            close_lib(opened_lib);
            opened_lib = NULL;
        }
        goto done;
    }
    env = made;
    code = OK;
done:
    free(name);
    onnx_unlock(&load_lock);
    return code;
}

// The slot behind a handle with its lock held, or NULL.
static Slot *hold(uint64_t handle) {
    uint32_t i = (uint32_t)(handle & 0xff), round = (uint32_t)(handle >> 8);
    if (i >= SESSIONS) return NULL;
    Slot *s = &slots[i];
    onnx_lock(&s->lock);
    if (s->session && s->round == round) return s;
    onnx_unlock(&s->lock);
    return NULL;
}

static void drop_result(Slot *s) {
    if (s->result) CALL(RELEASE_VALUE, FreeFn)(s->result);
    s->result = NULL;
}

static void drop_session(Slot *s) {
    drop_result(s);
    if (s->session) CALL(RELEASE_SESSION, FreeFn)(s->session);
    free(s->input);
    free(s->output);
    s->session = NULL;
    s->input = s->output = NULL;
}

// A copy of an input's or output's name in our own memory.
static int own_name(int which, const void *session, char **out, uint8_t *err, uint64_t room) {
    void *allocator = NULL;
    char *name = NULL;
    if (bad(CALL(GET_ALLOCATOR, MakeFn)(&allocator), err, room)) return 0;
    if (bad(CALL(which, NameFn)(session, 0, allocator, &name), err, room)) return 0;
    size_t n = strlen(name) + 1;
    *out = malloc(n);
    if (*out) memcpy(*out, name, n);
    else say(err, room, "out of memory");
    bad(CALL(ALLOCATOR_FREE, Status *(*)(void *, void *))(allocator, name), err, 0);
    return *out != NULL;
}

// Opens a model file on the processor. The handle is never 0.
int32_t blood_onnx_open(const uint8_t *path, uint64_t path_len, uint64_t *handle, uint8_t *err, uint64_t room) {
    *handle = 0;
    onnx_lock(&load_lock);
    void *e = env;
    onnx_unlock(&load_lock);
    if (!e) return NOT_LOADED;
    char *name = path_of(path, path_len);
    if (!name) {
        say(err, room, "the path of the model is not valid");
        return FAILED;
    }
#ifdef _WIN32
    wchar_t *wname = utf8_to_wide(name);
    if (!wname) {
        say(err, room, "the path of the model is not valid UTF-8");
        free(name);
        return FAILED;
    }
#endif
    int32_t code = FAILED;
    void *options = NULL;
    Slot *s = NULL;
    uint32_t index = 0;
    for (; index < SESSIONS; index++) {
        // A slot in use by a running model is not free either.
        if (onnx_trylock(&slots[index].lock) != 0) continue;
        if (!slots[index].session) {
            s = &slots[index];
            break;
        }
        onnx_unlock(&slots[index].lock);
    }
    if (!s) {
        say(err, room, "too many models are open");
#ifdef _WIN32
        free(wname);
#endif
        free(name);
        return FAILED;
    }
    if (bad(CALL(CREATE_SESSION_OPTIONS, MakeFn)(&options), err, room)) goto done;
#ifdef _WIN32
    if (bad(CALL(CREATE_SESSION, Status *(*)(const void *, const wchar_t *, const void *, void **))(e, wname, options, &s->session), err, room)) goto done;
#else
    if (bad(CALL(CREATE_SESSION, Status *(*)(const void *, const char *, const void *, void **))(e, name, options, &s->session), err, room)) goto done;
#endif
    size_t inputs = 0, outputs = 0;
    if (bad(CALL(SESSION_GET_INPUT_COUNT, CountFn)(s->session, &inputs), err, room)) goto done;
    if (bad(CALL(SESSION_GET_OUTPUT_COUNT, CountFn)(s->session, &outputs), err, room)) goto done;
    if (inputs != 1 || outputs == 0) {
        say(err, room, inputs == 0 ? "the model has no input" : outputs == 0 ? "the model has no output" : "the model needs more than one input");
        goto done;
    }
    if (!own_name(SESSION_GET_INPUT_NAME, s->session, &s->input, err, room)) goto done;
    if (!own_name(SESSION_GET_OUTPUT_NAME, s->session, &s->output, err, room)) goto done;
    s->round++;
    if (s->round == 0) s->round = 1;
    *handle = ((uint64_t)s->round << 8) | index;
    code = OK;
done:
    if (options) CALL(RELEASE_SESSION_OPTIONS, FreeFn)(options);
    if (code != OK) drop_session(s);
    onnx_unlock(&s->lock);
#ifdef _WIN32
    free(wname);
#endif
    free(name);
    return code;
}

static int read_shape(const void *info, int64_t *out, uint64_t cap, uint64_t *rank, uint8_t *err, uint64_t room) {
    size_t n = 0;
    if (bad(CALL(GET_DIMENSIONS_COUNT, CountFn)(info, &n), err, room)) return FAILED;
    if (n > cap) {
        say(err, room, "the tensor has too many dimensions");
        return FAILED;
    }
    if (n && bad(CALL(GET_DIMENSIONS, Status *(*)(const void *, int64_t *, size_t))(info, out, n), err, room)) return FAILED;
    *rank = n;
    return OK;
}

// The size the model declares for its input; -1 for a size it leaves open.
int32_t blood_onnx_input_shape(uint64_t handle, int64_t *out, uint64_t cap, uint64_t *rank, uint8_t *err, uint64_t room) {
    *rank = 0;
    Slot *s = hold(handle);
    if (!s) return NOT_LOADED;
    int32_t code = FAILED;
    void *type = NULL;
    const void *info = NULL;
    if (!bad(CALL(SESSION_GET_INPUT_TYPE_INFO, Status *(*)(const void *, size_t, void **))(s->session, 0, &type), err, room) &&
        !bad(CALL(CAST_TYPE_INFO_TO_TENSOR_INFO, Status *(*)(const void *, const void **))(type, &info), err, room)) {
        // No tensor information: the input is another kind of value. Rank 0 then.
        code = info ? read_shape(info, out, cap, rank, err, room) : OK;
    }
    if (type) CALL(RELEASE_TYPE_INFO, FreeFn)(type);
    onnx_unlock(&s->lock);
    return code;
}

// Runs the model on one tensor of floats and keeps its first output until the next run or close.
int32_t blood_onnx_run(uint64_t handle, const float *data, uint64_t data_len, const int64_t *shape, uint64_t rank,
                       uint64_t *count, uint8_t *err, uint64_t room) {
    *count = 0;
    if (rank == 0 || rank > MAX_RANK) {
        say(err, room, "the input has a wrong number of dimensions");
        return FAILED;
    }
    uint64_t want = 1;
    for (uint64_t i = 0; i < rank; i++) {
        if (shape[i] <= 0 || (uint64_t)shape[i] > (UINT64_MAX / 8) / want) {
            say(err, room, "the input has a wrong size");
            return FAILED;
        }
        want *= (uint64_t)shape[i];
    }
    if (want != data_len) {
        say(err, room, "the input has a wrong size");
        return FAILED;
    }
    Slot *s = hold(handle);
    if (!s) return NOT_LOADED;
    drop_result(s);
    int32_t code = FAILED;
    void *memory = NULL, *input = NULL, *info = NULL;
    // Arena allocator 1, default memory 0: the caller's own memory, only read by the run.
    if (bad(CALL(CREATE_CPU_MEMORY_INFO, Status *(*)(int, int, void **))(1, 0, &memory), err, room)) goto done;
    if (bad(CALL(CREATE_TENSOR_WITH_DATA, Status *(*)(const void *, void *, size_t, const int64_t *, size_t, int, void **))(
                memory, (void *)(uintptr_t)data, (size_t)(data_len * sizeof(float)), shape, (size_t)rank, TENSOR_FLOAT, &input),
            err, room))
        goto done;
    const char *in_names[1] = {s->input}, *out_names[1] = {s->output};
    const void *in_values[1] = {input};
    if (bad(CALL(RUN, Status *(*)(void *, const void *, const char *const *, const void *const *, size_t, const char *const *, size_t, void **))(
                s->session, NULL, in_names, in_values, 1, out_names, 1, &s->result),
            err, room))
        goto done;
    int tensor = 0, element = 0;
    size_t n = 0;
    if (bad(CALL(IS_TENSOR, Status *(*)(const void *, int *))(s->result, &tensor), err, room)) goto done;
    if (!tensor) {
        code = NOT_FLOAT;
        goto done;
    }
    if (bad(CALL(GET_TENSOR_TYPE_AND_SHAPE, Status *(*)(const void *, void **))(s->result, &info), err, room)) goto done;
    if (bad(CALL(GET_TENSOR_ELEMENT_TYPE, Status *(*)(const void *, int *))(info, &element), err, room)) goto done;
    if (element != TENSOR_FLOAT) {
        code = NOT_FLOAT;
        goto done;
    }
    if (bad(CALL(GET_TENSOR_SHAPE_ELEMENT_COUNT, CountFn)(info, &n), err, room)) goto done;
    if ((uint64_t)n > MAX_OUTPUT_ELEMENTS) {
        say(err, room, "the model output is too large");
        goto done;
    }
    *count = n;
    code = OK;
done:
    if (info) CALL(RELEASE_TENSOR_INFO, FreeFn)(info);
    if (input) CALL(RELEASE_VALUE, FreeFn)(input);
    if (memory) CALL(RELEASE_MEMORY_INFO, FreeFn)(memory);
    if (code != OK) drop_result(s);
    onnx_unlock(&s->lock);
    return code;
}

// Copies the kept output and its size out, then frees it.
int32_t blood_onnx_take(uint64_t handle, float *out, uint64_t out_len, int64_t *shape, uint64_t cap, uint64_t *rank, uint8_t *err, uint64_t room) {
    *rank = 0;
    Slot *s = hold(handle);
    if (!s) return NOT_LOADED;
    int32_t code = FAILED;
    void *info = NULL, *data = NULL;
    size_t n = 0;
    if (!s->result) {
        say(err, room, "the model has not run");
        goto done;
    }
    if (bad(CALL(GET_TENSOR_TYPE_AND_SHAPE, Status *(*)(const void *, void **))(s->result, &info), err, room)) goto done;
    if (bad(CALL(GET_TENSOR_SHAPE_ELEMENT_COUNT, CountFn)(info, &n), err, room)) goto done;
    if (n != out_len) {
        say(err, room, "the output has another size");
        goto done;
    }
    if (read_shape(info, shape, cap, rank, err, room) != OK) goto done;
    if (n) {
        if (bad(CALL(GET_TENSOR_MUTABLE_DATA, Status *(*)(void *, void **))(s->result, &data), err, room)) goto done;
        memcpy(out, data, n * sizeof(float));
    }
    code = OK;
done:
    if (info) CALL(RELEASE_TENSOR_INFO, FreeFn)(info);
    drop_result(s);
    onnx_unlock(&s->lock);
    return code;
}

// Frees a model, after a run in progress. A handle that is not open is left alone.
void blood_onnx_close(uint64_t handle) {
    Slot *s = hold(handle);
    if (!s) return;
    drop_session(s);
    onnx_unlock(&s->lock);
}
#endif
