/* lrrun: headless libretro frontend for tests. Runs a core as fast as possible, plays a script (input, pokes,
   screenshots, conditions on variables), records WAV and memory traces. See README.md. */
#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <libgen.h>
#include <png.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include "libretro.h"

#define MEMORY_AICA_RAM 0x100 /* only in our build of flycast */

static void die(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "lrrun: ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    exit(2);
}

/* ------------------------------------------------------------------ clock */

/* The core calls time() (RTC of the Dreamcast): this one takes its place, so that runs are reproducible.
   2000-01-01 12:00 plus emulated time. */
static long gFrame; /* number of finished retro_run calls */
static double gFps = 60;
static int gRealTime;

time_t time(time_t *t) {
    struct timespec ts;
    time_t v;
    if (gRealTime) {
        clock_gettime(CLOCK_REALTIME, &ts);
        v = ts.tv_sec;
    } else {
        v = 946728000 + (time_t)(gFrame / gFps);
    }
    if (t)
        *t = v;
    return v;
}

/* ------------------------------------------------------------------ core */

static struct {
    void *h;
    void (*init)(void), (*deinit)(void), (*run)(void), (*reset)(void), (*unload_game)(void);
    void (*set_environment)(retro_environment_t);
    void (*set_video_refresh)(retro_video_refresh_t);
    void (*set_audio_sample)(retro_audio_sample_t);
    void (*set_audio_sample_batch)(retro_audio_sample_batch_t);
    void (*set_input_poll)(retro_input_poll_t);
    void (*set_input_state)(retro_input_state_t);
    void (*get_system_info)(struct retro_system_info *);
    void (*get_system_av_info)(struct retro_system_av_info *);
    void (*set_controller_port_device)(unsigned, unsigned);
    bool (*load_game)(const struct retro_game_info *);
    void *(*get_memory_data)(unsigned);
    size_t (*get_memory_size)(unsigned);
    size_t (*serialize_size)(void);
    bool (*serialize)(void *, size_t);
    bool (*unserialize)(const void *, size_t);
} core;

static int gIsDreamcast;
static int gVerbose;
static char gSystemDir[4096] = "/tmp", gSaveDir[4096];
static enum retro_pixel_format gPixelFormat = RETRO_PIXEL_FORMAT_0RGB1555;
static int gShutdown;

/* ---- core options */

typedef struct { char *key, *value; int fixed; char *info; } Opt;
static Opt gOpts[1024];
static int gOptCount, gOptsChanged;

static Opt *opt_find(const char *key) {
    for (int i = 0; i < gOptCount; i++)
        if (!strcmp(gOpts[i].key, key))
            return &gOpts[i];
    return NULL;
}

static void opt_set(const char *key, const char *value, int fixed, const char *info) {
    Opt *o = opt_find(key);
    if (!o) {
        if (gOptCount == 1024)
            return;
        o = &gOpts[gOptCount++];
        o->key = strdup(key);
        o->value = NULL;
        o->fixed = 0;
        o->info = NULL;
    }
    if (info)
        o->info = strdup(info);
    if (o->fixed && !fixed)
        return;
    o->value = value ? strdup(value) : NULL;
    o->fixed = fixed;
}

static void opt_values(const char *key, const char *def, const struct retro_core_option_value *v) {
    char info[4096] = "";
    for (int i = 0; i < RETRO_NUM_CORE_OPTION_VALUES_MAX && v[i].value; i++) {
        size_t n = strlen(info);
        snprintf(info + n, sizeof info - n, "%s%s", i ? "|" : "", v[i].value);
    }
    opt_set(key, def ? def : v[0].value, 0, info);
}

/* ---- pictures */

static uint8_t *gPicture; /* RGB of the last frame */
static unsigned gPicW, gPicH;
static struct retro_hw_render_callback gHw;
static int gHwUsed;
static GLuint gFbo;
static unsigned gFboW, gFboH;
static PFNGLBINDFRAMEBUFFERPROC pglBindFramebuffer;
static int gWantPicture; /* the picture of the next frame is needed */

static int gNewPictures; /* that the core has shown in this frame */

static void video_refresh(const void *data, unsigned w, unsigned h, size_t pitch) {
    if (!data || !w || !h)
        return; /* same picture as before */
    gNewPictures++;
    if (data == RETRO_HW_FRAME_BUFFER_VALID) {
        gPicW = w;
        gPicH = h;
        return; /* read from the frame buffer when it is needed */
    }
    if (!gWantPicture)
        return;
    gPicW = w;
    gPicH = h;
    gPicture = realloc(gPicture, w * h * 3);
    for (unsigned y = 0; y < h; y++) {
        const uint8_t *s = (const uint8_t *)data + y * pitch;
        uint8_t *d = gPicture + y * w * 3;
        for (unsigned x = 0; x < w; x++, d += 3) {
            if (gPixelFormat == RETRO_PIXEL_FORMAT_XRGB8888) {
                uint32_t c = ((const uint32_t *)s)[x];
                d[0] = c >> 16, d[1] = c >> 8, d[2] = c;
            } else {
                unsigned c = ((const uint16_t *)s)[x], r, g, b;
                b = c & 31;
                if (gPixelFormat == RETRO_PIXEL_FORMAT_RGB565)
                    r = c >> 11, g = (c >> 6) & 31;
                else
                    r = (c >> 10) & 31, g = (c >> 5) & 31;
                d[0] = r << 3 | r >> 2, d[1] = g << 3 | g >> 2, d[2] = b << 3 | b >> 2;
            }
        }
    }
}

static void read_hw_picture(void) {
    uint8_t *tmp;
    if (!gHwUsed || !gPicW)
        return;
    tmp = malloc(gPicW * gPicH * 4);
    gPicture = realloc(gPicture, gPicW * gPicH * 3);
    pglBindFramebuffer(GL_FRAMEBUFFER, gFbo);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(0, 0, gPicW, gPicH, GL_RGBA, GL_UNSIGNED_BYTE, tmp);
    for (unsigned y = 0; y < gPicH; y++) {
        const uint8_t *s = tmp + (gHw.bottom_left_origin ? gPicH - 1 - y : y) * gPicW * 4;
        uint8_t *d = gPicture + y * gPicW * 3;
        for (unsigned x = 0; x < gPicW; x++, d += 3, s += 4)
            memcpy(d, s, 3);
    }
    free(tmp);
}

static char *gOutDir = ".";

static const char *out_path(const char *name, const char *ext) {
    static char path[8192];
    size_t n = strlen(name), e = strlen(ext);
    const char *x = n > e && !strcmp(name + n - e, ext) ? "" : ext;
    if (name[0] == '/')
        snprintf(path, sizeof path, "%s%s", name, x);
    else
        snprintf(path, sizeof path, "%s/%s%s", gOutDir, name, x);
    for (char *p = path + 1; (p = strchr(p, '/')); p++) {
        *p = 0;
        mkdir(path, 0777);
        *p = '/';
    }
    return path;
}

static void write_png(const char *name) {
    const char *path = out_path(name, ".png");
    png_image img = {0};
    read_hw_picture();
    if (!gPicture || !gPicW) {
        fprintf(stderr, "lrrun: frame %ld: no picture for %s\n", gFrame, path);
        return;
    }
    img.version = PNG_IMAGE_VERSION;
    img.width = gPicW;
    img.height = gPicH;
    img.format = PNG_FORMAT_RGB;
    if (!png_image_write_to_file(&img, path, 0, gPicture, 0, NULL))
        fprintf(stderr, "lrrun: cannot write %s\n", path);
}

/* ---- OpenGL without a display */

static EGLDisplay gEglDisplay;

static void gl_init(void) {
    PFNEGLGETPLATFORMDISPLAYEXTPROC get = (void *)eglGetProcAddress("eglGetPlatformDisplayEXT");
    EGLint major, minor, n;
    EGLConfig config;
    EGLContext ctx = EGL_NO_CONTEXT;
    int es = gHw.context_type == RETRO_HW_CONTEXT_OPENGLES2 || gHw.context_type == RETRO_HW_CONTEXT_OPENGLES3
             || gHw.context_type == RETRO_HW_CONTEXT_OPENGLES_VERSION;
    EGLint configAttr[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, es ? EGL_OPENGL_ES3_BIT : EGL_OPENGL_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE};
    static const int versions[][2] = {{0, 0}, {4, 5}, {4, 3}, {3, 3}, {3, 1}, {3, 0}, {2, 0}};

    gEglDisplay = get ? get(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL) : EGL_NO_DISPLAY;
    if (gEglDisplay == EGL_NO_DISPLAY || !eglInitialize(gEglDisplay, &major, &minor))
        die("no EGL display without a window system (install libegl1 libegl-mesa0 libgl1-mesa-dri)");
    eglBindAPI(es ? EGL_OPENGL_ES_API : EGL_OPENGL_API);
    if (!eglChooseConfig(gEglDisplay, configAttr, &config, 1, &n) || n < 1)
        die("no EGL configuration");
    for (unsigned i = 0; i < sizeof versions / sizeof *versions && ctx == EGL_NO_CONTEXT; i++) {
        int ma = i ? versions[i][0] : (int)gHw.version_major, mi = i ? versions[i][1] : (int)gHw.version_minor;
        EGLint attr[] = {EGL_CONTEXT_MAJOR_VERSION, ma, EGL_CONTEXT_MINOR_VERSION, mi,
            es ? EGL_NONE : EGL_CONTEXT_OPENGL_PROFILE_MASK, gHw.context_type == RETRO_HW_CONTEXT_OPENGL_CORE
                ? EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT : EGL_CONTEXT_OPENGL_COMPATIBILITY_PROFILE_BIT, EGL_NONE};
        if (ma == 0)
            continue;
        ctx = eglCreateContext(gEglDisplay, config, EGL_NO_CONTEXT, attr);
    }
    if (ctx == EGL_NO_CONTEXT || !eglMakeCurrent(gEglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx))
        die("no OpenGL context (EGL error %x)", eglGetError());
    if (gVerbose)
        fprintf(stderr, "lrrun: %s, %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));
}

#define GLP(type, name) type name = (type)eglGetProcAddress(#name)

static void fbo_init(unsigned w, unsigned h) {
    GLuint tex, rb;
    GLP(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers);
    GLP(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D);
    GLP(PFNGLGENRENDERBUFFERSPROC, glGenRenderbuffers);
    GLP(PFNGLBINDRENDERBUFFERPROC, glBindRenderbuffer);
    GLP(PFNGLRENDERBUFFERSTORAGEPROC, glRenderbufferStorage);
    GLP(PFNGLFRAMEBUFFERRENDERBUFFERPROC, glFramebufferRenderbuffer);
    GLP(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus);

    pglBindFramebuffer = (PFNGLBINDFRAMEBUFFERPROC)eglGetProcAddress("glBindFramebuffer");
    gFboW = w;
    gFboH = h;
    glGenFramebuffers(1, &gFbo);
    pglBindFramebuffer(GL_FRAMEBUFFER, gFbo);
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    glGenRenderbuffers(1, &rb);
    glBindRenderbuffer(GL_RENDERBUFFER, rb);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rb);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        die("frame buffer object incomplete");
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}

static uintptr_t get_current_framebuffer(void) {
    return gFbo;
}

/* ---- environment */

static void core_log(enum retro_log_level level, const char *fmt, ...) {
    va_list ap;
    if ((int)level < RETRO_LOG_ERROR - gVerbose)
        return;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}

static bool environment(unsigned cmd, void *data) {
    switch (cmd) {
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        ((struct retro_log_callback *)data)->log = core_log;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        gPixelFormat = *(enum retro_pixel_format *)data;
        return true;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        *(const char **)data = gSystemDir;
        return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)data = gSaveDir;
        return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
        *(bool *)data = true;
        return true;
    case RETRO_ENVIRONMENT_SHUTDOWN:
        gShutdown = 1;
        return true;
    case RETRO_ENVIRONMENT_SET_MESSAGE:
        fprintf(stderr, "core message: %s\n", ((const struct retro_message *)data)->msg);
        return true;
    case RETRO_ENVIRONMENT_SET_MESSAGE_EXT:
        fprintf(stderr, "core message: %s\n", ((const struct retro_message_ext *)data)->msg);
        return true;
    case RETRO_ENVIRONMENT_GET_MESSAGE_INTERFACE_VERSION:
        *(unsigned *)data = 1;
        return true;
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
        return true;
    case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION:
        *(unsigned *)data = 2;
        return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES:
        for (const struct retro_variable *v = data; v && v->key; v++) {
            const char *s = strstr(v->value, "; ");
            char def[256];
            s = s ? s + 2 : v->value;
            snprintf(def, sizeof def, "%.*s", (int)strcspn(s, "|"), s);
            opt_set(v->key, def, 0, s);
        }
        return true;
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_INTL:
        data = (void *)((const struct retro_core_options_intl *)data)->us;
        /* fall through */
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS:
        for (const struct retro_core_option_definition *d = data; d && d->key; d++)
            opt_values(d->key, d->default_value, d->values);
        return true;
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2_INTL:
        data = (void *)((const struct retro_core_options_v2_intl *)data)->us;
        /* fall through */
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2:
        for (const struct retro_core_option_v2_definition *d = ((const struct retro_core_options_v2 *)data)->definitions;
             d && d->key; d++)
            opt_values(d->key, d->default_value, d->values);
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        struct retro_variable *v = data;
        Opt *o = opt_find(v->key);
        v->value = o ? o->value : NULL;
        return v->value != NULL;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        *(bool *)data = gOptsChanged;
        gOptsChanged = 0;
        return true;
    case RETRO_ENVIRONMENT_GET_PREFERRED_HW_RENDER:
        *(unsigned *)data = RETRO_HW_CONTEXT_OPENGL_CORE;
        return true;
    case RETRO_ENVIRONMENT_SET_HW_RENDER: {
        struct retro_hw_render_callback *cb = data;
        if (cb->context_type != RETRO_HW_CONTEXT_OPENGL && cb->context_type != RETRO_HW_CONTEXT_OPENGL_CORE)
            return false;
        cb->get_current_framebuffer = get_current_framebuffer;
        cb->get_proc_address = (retro_hw_get_proc_address_t)eglGetProcAddress;
        gHw = *cb;
        gHwUsed = 1;
        return true;
    }
    case RETRO_ENVIRONMENT_GET_FASTFORWARDING:
        *(bool *)data = false;
        return true;
    case RETRO_ENVIRONMENT_GET_AUDIO_VIDEO_ENABLE:
        *(int *)data = 3;
        return true;
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:
    case RETRO_ENVIRONMENT_SET_GEOMETRY:
        return true;
    default:
        return false;
    }
}

/* ---- sound */

static FILE *gWav;
static uint32_t gWavBytes;
static int gSampleRate = 44100;

static void wav_header(void) {
    uint32_t h[11] = {0x46464952, 36 + gWavBytes, 0x45564157, 0x20746d66, 16, 0x00020001, gSampleRate, gSampleRate * 4,
        0x00100004, 0x61746164, gWavBytes};
    rewind(gWav);
    fwrite(h, 4, 11, gWav);
}

static void wav_close(void) {
    if (gWav) {
        wav_header();
        fclose(gWav);
        gWav = NULL;
    }
}

static void wav_open(const char *name) {
    wav_close();
    gWavBytes = 0;
    if (!(gWav = fopen(out_path(name, ".wav"), "wb")))
        die("cannot write %s", name);
    wav_header();
}

static size_t audio_batch(const int16_t *d, size_t frames) {
    if (gWav) {
        fwrite(d, 4, frames, gWav);
        gWavBytes += frames * 4;
    }
    return frames;
}

static void audio_sample(int16_t l, int16_t r) {
    int16_t d[2] = {l, r};
    audio_batch(d, 1);
}

/* ---- pad */

static uint32_t gPad[2];     /* bits by RETRO_DEVICE_ID_JOYPAD_* */
static int gStick[2][2][2];  /* port, left/right, x/y */

static const struct { const char *name; int id; } kButtons[] = {
    {"up", 4}, {"down", 5}, {"left", 6}, {"right", 7}, {"start", 3},
    /* PlayStation */
    {"cross", 0}, {"square", 1}, {"select", 2}, {"circle", 8}, {"triangle", 9}, {"l1", 10}, {"r1", 11}, {"l2", 12}, {"r2", 13},
    /* Dreamcast (as flycast maps them) */
    {"a", 0}, {"b", 8}, {"x", 1}, {"y", 9}, {"lt", 12}, {"rt", 13}, {"c", 10}, {"z", 11}, {"d", 2},
};

static void parse_pad(const char *s, int port) {
    uint32_t bits = 0;
    char buf[256], *save, *t;
    memset(gStick[port], 0, sizeof gStick[port]);
    snprintf(buf, sizeof buf, "%s", s);
    for (t = strtok_r(buf, ",+", &save); t; t = strtok_r(NULL, ",+", &save)) {
        unsigned i;
        if (!strcmp(t, "-") || !strcmp(t, "none"))
            continue;
        if ((t[0] == 'l' || t[0] == 'r') && (t[1] == 'x' || t[1] == 'y') && t[2] == '=') { /* lx=-32768...32767 */
            gStick[port][t[0] == 'r'][t[1] == 'y'] = atoi(t + 3);
            continue;
        }
        for (i = 0; i < sizeof kButtons / sizeof *kButtons; i++)
            if (!strcasecmp(t, kButtons[i].name))
                break;
        if (i == sizeof kButtons / sizeof *kButtons)
            die("unknown button \"%s\"", t);
        bits |= 1u << kButtons[i].id;
    }
    gPad[port] = bits;
}

static void input_poll(void) {}

static int16_t input_state(unsigned port, unsigned device, unsigned index, unsigned id) {
    if (port > 1)
        return 0;
    switch (device & RETRO_DEVICE_MASK) {
    case RETRO_DEVICE_JOYPAD:
        return id == RETRO_DEVICE_ID_JOYPAD_MASK ? (int16_t)gPad[port] : (int16_t)((gPad[port] >> id) & 1);
    case RETRO_DEVICE_ANALOG:
        if (index == RETRO_DEVICE_INDEX_ANALOG_BUTTON)
            return (gPad[port] >> id) & 1 ? 0x7FFF : 0;
        return index < 2 && id < 2 ? gStick[port][index][id] : 0;
    }
    return 0;
}

/* ------------------------------------------------------------------ guest memory and symbols */

static uint8_t *guest(uint32_t addr, uint32_t len) {
    unsigned type = RETRO_MEMORY_SYSTEM_RAM;
    uint32_t offset;
    uint8_t *p;

    if (gIsDreamcast) {
        uint32_t phys = addr & 0x1FFFFFFF;
        if ((phys >> 26) == 3)
            offset = phys & 0xFFFFFF;
        else if ((phys >> 24) == 4 || (phys >> 24) == 5) /* 0xA4000000 (64 bit), 0xA5000000 (32 bit bus): raw bytes */
            type = RETRO_MEMORY_VIDEO_RAM, offset = phys & 0x7FFFFF;
        else if (phys >= 0x00800000 && phys < 0x01000000)
            type = MEMORY_AICA_RAM, offset = phys & 0x1FFFFF;
        else
            die("address %08x is not in RAM", addr);
    } else {
        offset = addr & 0x1FFFFF;
    }
    p = core.get_memory_data(type);
    if (!p || offset + len > core.get_memory_size(type))
        die("address %08x (+%u) is not offered by the core", addr, len);
    return p + offset;
}

typedef struct { char *name; uint32_t addr; } Sym;
static Sym *gSyms;
static int gSymCount;

static int sym_cmp(const void *a, const void *b) {
    return strcmp(((const Sym *)a)->name, ((const Sym *)b)->name);
}

static void sym_add(const char *name, uint32_t addr) {
    if (!(gSymCount & 1023))
        gSyms = realloc(gSyms, (gSymCount + 1024) * sizeof *gSyms);
    gSyms[gSymCount].name = strdup(name);
    gSyms[gSymCount++].addr = addr;
}

static uint8_t *read_file(const char *path, size_t *size) {
    FILE *f = fopen(path, "rb");
    uint8_t *d;
    if (!f)
        die("cannot read %s: %s", path, strerror(errno));
    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    rewind(f);
    d = malloc(*size + 1);
    if (fread(d, 1, *size, f) != *size)
        die("cannot read %s", path);
    d[*size] = 0;
    fclose(f);
    return d;
}

/* ELF (32 bit, little endian) or a text with "name = 0x...;" or lines of nm. The underscore before C names of the
   SH-4 compiler is taken off. */
static void load_symbols(const char *path) {
    size_t size;
    uint8_t *d = read_file(path, &size);
#define U32(p) (*(uint32_t *)(p))
#define U16(p) (*(uint16_t *)(p))
    if (!memcmp(d, "\177ELF", 4)) {
        uint8_t *sh = d + U32(d + 32);
        int sh4 = U16(d + 18) == 42;
        for (int i = 0; i < U16(d + 48); i++) {
            uint8_t *s = sh + i * U16(d + 46);
            if (U32(s + 4) != 2) /* SHT_SYMTAB */
                continue;
            const char *str = (char *)d + U32(sh + U32(s + 24) * U16(d + 46) + 16);
            for (uint32_t o = 0; o < U32(s + 20); o += 16) {
                uint8_t *e = d + U32(s + 16) + o;
                const char *n = str + U32(e);
                if (*n && (e[12] & 15) < 3)
                    sym_add(sh4 && *n == '_' ? n + 1 : n, U32(e + 4));
            }
        }
    } else {
        char *save, *line = strtok_r((char *)d, "\n", &save);
        for (; line; line = strtok_r(NULL, "\n", &save)) {
            char name[256], type;
            unsigned addr;
            if (sscanf(line, " %255[A-Za-z0-9_$.] = %x", name, &addr) == 2)
                sym_add(name, addr);
            else if (sscanf(line, "%x %c %255s", &addr, &type, name) == 3)
                sym_add(name[0] == '_' ? name + 1 : name, addr);
        }
    }
    free(d);
    qsort(gSyms, gSymCount, sizeof *gSyms, sym_cmp);
}

/* "name", "name+0x10", "0x8001234", "name[3]*0x34" is not supported: compute it */
static uint32_t eval_addr(const char *s) {
    char name[256];
    uint32_t v;
    char *end;
    if (isdigit((unsigned char)*s)) {
        v = strtoul(s, &end, 0);
    } else {
        size_t n = strcspn(s, "+-");
        Sym key, *r;
        snprintf(name, sizeof name, "%.*s", (int)n, s);
        key.name = name;
        r = gSymCount ? bsearch(&key, gSyms, gSymCount, sizeof *gSyms, sym_cmp) : NULL;
        if (!r)
            die("unknown symbol \"%s\" (--sym?)", name);
        v = r->addr;
        end = (char *)s + n;
    }
    while (*end == '+' || *end == '-')
        v += strtol(end, &end, 0);
    if (*end)
        die("bad address \"%s\"", s);
    return v;
}

static int known(const char *s) {
    char name[256];
    Sym key = {name, 0};
    snprintf(name, sizeof name, "%.*s", (int)strcspn(s, "+-:=!<>&"), s);
    return isdigit((unsigned char)*s) || (gSymCount && bsearch(&key, gSyms, gSymCount, sizeof *gSyms, sym_cmp));
}

typedef struct { uint32_t addr; char sign; int size; char text[128]; } Ref;

/* ADDRESS[:s8|u8|s16|u16|s32|u32], s16 when not given */
static Ref parse_ref(const char *s) {
    Ref r = {0, 's', 2, ""};
    char buf[256], *c;
    snprintf(r.text, sizeof r.text, "%s", s);
    snprintf(buf, sizeof buf, "%s", s);
    if ((c = strchr(buf, ':'))) {
        *c++ = 0;
        r.sign = *c;
        r.size = atoi(c + 1) / 8;
        if ((r.sign != 's' && r.sign != 'u') || (r.size != 1 && r.size != 2 && r.size != 4))
            die("bad type \"%s\"", c);
    }
    r.addr = eval_addr(buf);
    return r;
}

static int64_t ref_read(const Ref *r) {
    uint8_t *p = guest(r->addr, r->size);
    switch (r->size) {
    case 1:
        return r->sign == 's' ? (int64_t)*(int8_t *)p : (int64_t)*p;
    case 2:
        return r->sign == 's' ? (int64_t)*(int16_t *)p : (int64_t)*(uint16_t *)p;
    default:
        return r->sign == 's' ? (int64_t)*(int32_t *)p : (int64_t)*(uint32_t *)p;
    }
}

typedef struct { Ref ref; char op[3]; int64_t value; } Test;
typedef struct { Test tests[4]; int count; } Cond; /* one of them must be true */

static Test parse_test(const char *s) {
    Test c;
    char left[256];
    size_t n = strcspn(s, "=!<>&");
    snprintf(left, sizeof left, "%.*s", (int)n, s);
    c.ref = parse_ref(left);
    s += n;
    c.op[0] = s[0];
    c.op[1] = s[1] == '=' ? '=' : 0;
    c.op[2] = 0;
    if (!*s || (c.op[0] == '=' && !c.op[1]) || (c.op[0] == '!' && !c.op[1]))
        die("bad condition (use == != < <= > >= &)");
    c.value = strtoll(s + strlen(c.op), NULL, 0);
    return c;
}

/* "A==1||B>2": no spaces */
static Cond parse_cond(const char *s) {
    Cond c;
    char buf[1024], *t = buf, *next;
    snprintf(buf, sizeof buf, "%s", s);
    c.count = 0;
    do {
        if ((next = strstr(t, "||"))) {
            *next = 0;
            next += 2;
        }
        if (c.count == 4)
            die("more than 4 tests in a condition");
        c.tests[c.count++] = parse_test(t);
    } while ((t = next));
    return c;
}

static int test_true(const Test *c) {
    int64_t v = ref_read(&c->ref);
    switch (c->op[0]) {
    case '=': return v == c->value;
    case '!': return v != c->value;
    case '<': return c->op[1] ? v <= c->value : v < c->value;
    case '>': return c->op[1] ? v >= c->value : v > c->value;
    default: return (v & c->value) != 0;
    }
}

static int cond_true(const Cond *c) {
    for (int i = 0; i < c->count; i++)
        if (test_true(&c->tests[i]))
            return 1;
    return 0;
}

/* ------------------------------------------------------------------ traces */

typedef struct { char name[128]; uint32_t addr, len; } Field;
static Field gFields[256];
static int gFieldCount;
static Cond gWhen[8];
static int gWhenCount;
static FILE *gTrace;
static long gTraceRecords;

static void add_field(const char *s, int optional) { /* ADDRESS:LENGTH */
    Field *f = &gFields[gFieldCount++];
    const char *c = strrchr(s, ':');
    if (!c || gFieldCount == 256)
        die("--field needs ADDRESS:LENGTH");
    snprintf(f->name, sizeof f->name, "%.*s", (int)(c - s), s);
    if (optional && !known(f->name)) { /* e.g. another program than the game */
        if (gVerbose)
            fprintf(stderr, "lrrun: no symbol for the field %s\n", f->name);
        gFieldCount--;
        return;
    }
    f->addr = eval_addr(f->name);
    f->len = strtoul(c + 1, NULL, 0);
}

static void trace_close(void) {
    if (gTrace) {
        fclose(gTrace);
        fprintf(stderr, "lrrun: frame %ld: trace closed, %ld records\n", gFrame, gTraceRecords);
        gTrace = NULL;
    }
}

static void trace_open(const char *name) {
    char head[65536];
    uint32_t len;
    trace_close();
    gTraceRecords = 0;
    if (!(gTrace = fopen(out_path(name, ".trc"), "wb")))
        die("cannot write %s", name);
    len = sprintf(head, "{\"system\":\"%s\",\"fields\":[", gIsDreamcast ? "dc" : "ps1");
    for (int i = 0; i < gFieldCount; i++)
        len += sprintf(head + len, "%s{\"name\":\"%s\",\"addr\":%u,\"len\":%u}", i ? "," : "", gFields[i].name,
            gFields[i].addr, gFields[i].len);
    len += sprintf(head + len, "]}");
    fwrite("LRTRACE1", 1, 8, gTrace);
    fwrite(&len, 4, 1, gTrace);
    fwrite(head, 1, len, gTrace);
}

static void trace_step(void) {
    uint32_t f = gFrame;
    if (!gTrace)
        return;
    for (int i = 0; i < gWhenCount; i++)
        if (!cond_true(&gWhen[i]))
            return;
    fwrite(&f, 4, 1, gTrace);
    for (int i = 0; i < gFieldCount; i++)
        fwrite(guest(gFields[i].addr, gFields[i].len), 1, gFields[i].len, gTrace);
    gTraceRecords++;
}

/* ------------------------------------------------------------------ script */

enum { CMD_MAX = 65536, SHOT_MAX = 64 };
static char *gCmds[CMD_MAX];
static int gCmdCount, gPc;
static long gWaitUntil = -1;      /* absolute frame */
static int gCondActive, gCondTry;
static Cond gCond;
static long gCondLimit;
static int gPressPhase;
static long gPressGap;
static char *gShots[SHOT_MAX];
static int gShotCount;
static char gBurst[256];
static int gBurstLeft, gBurstNumber;
static char *gStateSave, *gStateLoad;
static int gQuit;
static int gFailed;

/* dir: directory of the script, for include */
static void script_add(const char *text, const char *dir) {
    char *d = strdup(text), *save, *line;
    for (line = strtok_r(d, "\n;", &save); line; line = strtok_r(NULL, "\n;", &save)) {
        line[strcspn(line, "#\r")] = 0;
        line += strspn(line, " \t");
        if (!*line)
            continue;
        if (!strncmp(line, "pokefile ", 9)) { /* the file name is relative to the script, too */
            char where[256], name[2048], cmd[4600];
            if (sscanf(line + 9, "%255s %2047s", where, name) != 2)
                die("pokefile ADDRESS FILE");
            snprintf(cmd, sizeof cmd, name[0] == '/' ? "pokefile %s %.0s%s" : "pokefile %s %.2000s/%s", where, dir, name);
            gCmds[gCmdCount++] = strdup(cmd);
            continue;
        }
        if (!strncmp(line, "include ", 8)) {
            size_t size;
            char name[2048], path[4200], *sub;
            uint8_t *t;
            sscanf(line + 8, "%2047s", name);
            if (name[0] == '/')
                snprintf(path, sizeof path, "%s", name);
            else
                snprintf(path, sizeof path, "%.2000s/%s", dir, name);
            t = read_file(path, &size);
            sub = strdup(path);
            script_add((char *)t, dirname(sub));
            free(sub);
            free(t);
            continue;
        }
        if (gCmdCount == CMD_MAX)
            die("script too long");
        gCmds[gCmdCount++] = strdup(line);
    }
    free(d);
}

static void do_poke(const char *where, const char *value) {
    Ref r = parse_ref(where);
    uint8_t *p = guest(r.addr, r.size);
    int64_t v = isalpha((unsigned char)*value) || *value == '_' ? eval_addr(value) : strtoll(value, NULL, 0);
    memcpy(p, &v, r.size);
}

/* Runs commands until one has to wait. In flycast (our build) this is called at the start of the vertical blank, before
   the interrupt; else after retro_run, which is the same moment in the PS1 cores. */
static void script_step(void) {
    for (;;) {
        char cmd[32], a[1024], b[1024], *line;
        int n;

        if (gCondActive) {
            if (cond_true(&gCond)) {
                gCondActive = 0;
            } else if (gFrame >= gCondLimit) {
                gCondActive = 0;
                fprintf(stderr, "lrrun: frame %ld: timeout: %s (value %lld)\n", gFrame, gCmds[gPc - 1],
                    (long long)ref_read(&gCond.tests[0].ref));
                if (!gCondTry) {
                    gFailed = gQuit = 1;
                    gShots[gShotCount++] = strdup("timeout");
                    return;
                }
            } else {
                return;
            }
        }
        if (gFrame < gWaitUntil)
            return;
        if (gPressPhase) {
            gPressPhase = 0;
            gPad[0] = 0;
            gWaitUntil = gFrame + gPressGap;
            continue;
        }
        if (gPc >= gCmdCount || gQuit || gStateLoad || gStateSave)
            return;
        line = gCmds[gPc++];
        while (!strncmp(line, "if ", 3)) { /* if COND command */
            Cond c;
            int used = 0;
            if (sscanf(line, "if %1023s %n", a, &used) != 1 || !used || !line[used])
                die("if CONDITION COMMAND");
            c = parse_cond(a);
            line = cond_true(&c) ? line + used : "log -";
        }
        if (!strcmp(line, "log -"))
            continue;
        a[0] = b[0] = 0;
        n = sscanf(line, "%31s %1023s %1023s", cmd, a, b);
        if (gVerbose)
            fprintf(stderr, "lrrun: frame %ld: %s\n", gFrame, line);
        if (!strcmp(cmd, "wait")) {
            gWaitUntil = gFrame + atol(a);
        } else if (!strcmp(cmd, "at")) {
            gWaitUntil = atol(a);
        } else if (!strcmp(cmd, "until") || !strcmp(cmd, "try")) { /* until COND [frames] */
            gCond = parse_cond(a);
            gCondActive = 1;
            gCondTry = cmd[0] == 't';
            gCondLimit = gFrame + (n > 2 ? atol(b) : 3600);
        } else if (!strcmp(cmd, "pad")) {
            parse_pad(a, 0);
        } else if (!strcmp(cmd, "pad2")) {
            parse_pad(a, 1);
        } else if (!strcmp(cmd, "press")) { /* press BUTTONS [frames held] [frames after] */
            int hold = 4, gap = 4;
            sscanf(line, "%*s %*s %d %d", &hold, &gap);
            parse_pad(a, 0);
            gWaitUntil = gFrame + hold;
            gPressGap = gap;
            gPressPhase = 1;
        } else if (!strcmp(cmd, "poke")) {
            do_poke(a, b);
        } else if (!strcmp(cmd, "pokefile")) { /* pokefile ADDRESS FILE */
            size_t size;
            uint8_t *d = read_file(b, &size);
            memcpy(guest(eval_addr(a), size), d, size);
            free(d);
        } else if (!strcmp(cmd, "print")) {
            Ref r = parse_ref(a);
            long long v = ref_read(&r);
            printf("frame %ld: %s = %lld (0x%llx)\n", gFrame, a, v, v & (r.size == 4 ? 0xFFFFFFFFll : (1ll << r.size * 8) - 1));
            fflush(stdout);
        } else if (!strcmp(cmd, "log")) {
            printf("frame %ld: %s\n", gFrame, line + 4);
            fflush(stdout);
        } else if (!strcmp(cmd, "shot")) {
            if (gShotCount < SHOT_MAX)
                gShots[gShotCount++] = strdup(a);
        } else if (!strcmp(cmd, "shots")) { /* shots NAME COUNT: NAME_0, NAME_1 ... of consecutive frames */
            snprintf(gBurst, sizeof gBurst, "%.250s", a);
            gBurstLeft = n > 2 ? atoi(b) : 4;
            gBurstNumber = 0;
        } else if (!strcmp(cmd, "wav")) {
            if (!strcmp(a, "off"))
                wav_close();
            else
                wav_open(a);
        } else if (!strcmp(cmd, "trace")) {
            if (!strcmp(a, "off"))
                trace_close();
            else
                trace_open(a);
        } else if (!strcmp(cmd, "dumpmem")) { /* dumpmem FILE ADDRESS:LENGTH */
            char *c = strrchr(b, ':');
            FILE *f = fopen(out_path(a, ".bin"), "wb");
            uint32_t len;
            if (!c || !f)
                die("dumpmem FILE ADDRESS:LENGTH");
            *c = 0;
            len = strtoul(c + 1, NULL, 0);
            fwrite(guest(eval_addr(b), len), 1, len, f);
            fclose(f);
        } else if (!strcmp(cmd, "save")) {
            gStateSave = strdup(a);
        } else if (!strcmp(cmd, "load")) {
            gStateLoad = strdup(a);
        } else if (!strcmp(cmd, "option")) { /* option KEY=VALUE: changes a core option during the run */
            char *c = strchr(a, '=');
            if (!c)
                die("option KEY=VALUE");
            *c = 0;
            opt_set(a, c + 1, 1, NULL);
            gOptsChanged = 1;
        } else if (!strcmp(cmd, "reset")) {
            core.reset();
        } else if (!strcmp(cmd, "quit")) {
            gQuit = 1;
        } else {
            die("unknown command: %s", line);
        }
    }
}

static int gHookCalls;

/* Option -p, see frames.py. With threaded rendering the core calls the hook from another thread, and not exactly once in
   retro_run: so there are lines "game" from the hook and lines "picture" from retro_run. */
static FILE *gFrameLog;
static Ref gLogRefs[2];
static int gLogRefCount;

static double seconds(clockid_t clock) {
    struct timespec t;
    clock_gettime(clock, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

static void frame_log(double wall, double cpu) {
    uint32_t hash = 2166136261u;
    read_hw_picture();
    for (size_t i = 0; gPicture && i < (size_t)gPicW * gPicH * 3; i++)
        hash = (hash ^ gPicture[i]) * 16777619u;
    fprintf(gFrameLog, "picture %ld %08x %d %.0f %.0f\n", gFrame, hash, gNewPictures, wall * 1e6, cpu * 1e6);
}

static void vblank_hook(void) {
    if (gFrameLog && gLogRefCount == 2)
        fprintf(gFrameLog, "game %lld %lld\n", (long long)ref_read(&gLogRefs[0]), (long long)ref_read(&gLogRefs[1]));
    if (gHookCalls++)
        return;
    script_step();
    trace_step();
}

static FILE *gSerial;

static void serial_hook(unsigned char c) {
    fputc(c, gSerial);
    if (c == '\n')
        fflush(gSerial);
}

static void do_states(void) {
    if (gStateSave) {
        size_t n = core.serialize_size();
        uint8_t *d = calloc(1, n);
        FILE *f = fopen(out_path(gStateSave, ".state"), "wb");
        if (!f || !core.serialize(d, n) || fwrite(d, 1, n, f) != n)
            die("cannot save state %s", gStateSave);
        fclose(f);
        free(d);
        gStateSave = NULL;
    }
    if (gStateLoad) {
        size_t n;
        uint8_t *d = read_file(out_path(gStateLoad, ".state"), &n);
        if (!core.unserialize(d, n))
            die("cannot load state %s", gStateLoad);
        free(d);
        gStateLoad = NULL;
    }
}

/* ------------------------------------------------------------------ main */

static const char kUsage[] =
    "lrrun [options] CORE.so CONTENT\n"
    "  -n FRAMES         most frames; without a script: number of frames\n"
    "  -s FILE           script; -e 'COMMANDS' the same as text (separator: ;)\n"
    "  -y FILE           symbols: ELF, symbol_addrs.txt or output of nm (may be repeated)\n"
    "  -o DIR            directory for output files with a relative name\n"
    "  -O KEY=VALUE      core option; -l lists them\n"
    "  -f ADDRESS:LENGTH field of traces (may be repeated); -F FILE: a file with one per line\n"
    "  -w CONDITION      only frames where it holds go into the traces (may be repeated)\n"
    "  -t FILE           trace from the first frame; -a FILE.wav sound from the first frame\n"
    "  -c FILE           serial console of the Dreamcast (default: standard output)\n"
    "  -d DISC           .gdi/.cdi/.cue in the drive when CONTENT is an .elf (Dreamcast)\n"
    "  -m FILE           memory card / save RAM of the core: read at the start, written at the end\n"
    "  -p FILE           times and pictures of all frames, for frames.py\n"
    "  -S DIR            directory for saves of the core (default: a new one, deleted at the end)\n"
    "  -r                real time clock instead of 2000-01-01 12:00; -v more messages (-vv, -vvv)\n";

int main(int argc, char **argv) {
    struct retro_system_info info = {0};
    struct retro_system_av_info av = {0};
    struct retro_game_info game = {0};
    char *traceName = NULL, *wavName = NULL, *cardName = NULL, *logName = NULL;
    void (**hook)(void);
    void (**serial)(unsigned char);
    char *fieldArgs[256], *whenArgs[8];
    char fieldFromFile[256] = {0};
    int fieldArgCount = 0, whenArgCount = 0, c, list = 0, tempSave = 0;
    long limit = -1;
    uint8_t *gameData = NULL;
    struct timespec t0, t1;

    setenv("LIBGL_ALWAYS_SOFTWARE", "1", 0);
    gSerial = stdout;
    while ((c = getopt(argc, argv, "n:s:e:y:o:O:lf:F:w:t:a:c:d:m:S:p:rv")) != -1) {
        size_t size;
        char *eq, *save, *line;
        switch (c) {
        case 'n': limit = atol(optarg); break;
        case 's': script_add((char *)read_file(optarg, &size), dirname(strdup(optarg))); break;
        case 'e': script_add(optarg, "."); break;
        case 'y': load_symbols(optarg); break;
        case 'o': gOutDir = optarg; break;
        case 'O':
            if (!(eq = strchr(optarg, '=')))
                die("-O KEY=VALUE");
            *eq = 0;
            opt_set(optarg, eq + 1, 1, NULL);
            break;
        case 'l': list = 1; break;
        case 'f': fieldArgs[fieldArgCount++] = optarg; break;
        case 'd': setenv("LRRUN_DISC", optarg, 1); break;
        case 'F':
            for (line = strtok_r((char *)read_file(optarg, &size), "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
                line[strcspn(line, "# \t\r")] = 0;
                if (*line && fieldArgCount < 256) {
                    fieldFromFile[fieldArgCount] = 1;
                    fieldArgs[fieldArgCount++] = line;
                }
            }
            break;
        case 'w': whenArgs[whenArgCount++ & 7] = optarg; break;
        case 't': traceName = optarg; break;
        case 'a': wavName = optarg; break;
        case 'c':
            if (!(gSerial = fopen(optarg, "w")))
                die("cannot write %s", optarg);
            break;
        case 'm': cardName = optarg; break;
        case 'p': logName = optarg; break;
        case 'S': snprintf(gSaveDir, sizeof gSaveDir, "%s", optarg); mkdir(gSaveDir, 0777); break;
        case 'r': gRealTime = 1; break;
        case 'v': gVerbose++; break;
        default: fputs(kUsage, stderr); return 2;
        }
    }
    if (argc - optind < (list ? 1 : 2)) {
        fputs(kUsage, stderr);
        return 2;
    }
    for (int i = 0; i < fieldArgCount; i++)
        add_field(fieldArgs[i], fieldFromFile[i]);
    for (int i = 0; i < whenArgCount && i < 8; i++)
        if (known(whenArgs[i]))
            gWhen[gWhenCount++] = parse_cond(whenArgs[i]);
        else
            fprintf(stderr, "lrrun: no symbol for -w %s, it is ignored\n", whenArgs[i]);
    if (!gSaveDir[0]) {
        strcpy(gSaveDir, "/tmp/lrrunXXXXXX");
        if (!mkdtemp(gSaveDir))
            die("mkdtemp");
        tempSave = 1;
        strcpy(gSystemDir, gSaveDir);
    } else {
        strcpy(gSystemDir, gSaveDir);
    }

    if (!(core.h = dlopen(argv[optind], RTLD_NOW | RTLD_LOCAL)))
        die("%s", dlerror());
#define LOAD(name) if (!(*(void **)&core.name = dlsym(core.h, "retro_" #name))) die("no retro_" #name)
    LOAD(init); LOAD(deinit); LOAD(run); LOAD(reset); LOAD(unload_game); LOAD(set_environment); LOAD(set_video_refresh);
    LOAD(set_audio_sample); LOAD(set_audio_sample_batch); LOAD(set_input_poll); LOAD(set_input_state);
    LOAD(get_system_info); LOAD(get_system_av_info); LOAD(set_controller_port_device); LOAD(load_game);
    LOAD(get_memory_data); LOAD(get_memory_size); LOAD(serialize_size); LOAD(serialize); LOAD(unserialize);

    core.get_system_info(&info);
    gIsDreamcast = strcasestr(info.library_name, "flycast") != NULL;
    if (gIsDreamcast) {
        static const char *const kv[][2] = {
            {"hle_bios", "enabled"}, {"threaded_rendering", "disabled"}, {"vblank_pacing", "enabled"},
            {"internal_resolution", "640x480"}, {"alpha_sorting", "per-pixel (accurate)"}, {"oit_abuffer_size", "512MB"},
            {"cable_type", "VGA"}, {"region", "Japan"}, {"language", "Japanese"}, {"broadcast", "NTSC"},
            {"delay_frame_swapping", "disabled"}, {"auto_skip_frame", "disabled"}, {"frame_skipping", "disabled"},
            {"gdrom_fast_loading", "disabled"}, {"enable_dsp", "enabled"}, {"anisotropic_filtering", "off"},
            {"detect_vsync_swap_interval", "disabled"}, {"digital_triggers", "disabled"}, {"texupscale", "1"},
            {"native_depth_interpolation", "disabled"}, {"device_port1_slot1", "VMU"}, {"device_port1_slot2", "None"},
            {"enable_rttb", "enabled"}, {"dcnet", "disabled"}, {"upnp", "disabled"}, {"emulate_bba", "disabled"},
        };
        for (unsigned i = 0; i < sizeof kv / sizeof *kv; i++) {
            char key[128];
            snprintf(key, sizeof key, "reicast_%s", kv[i][0]);
            if (!opt_find(key))
                opt_set(key, kv[i][1], 1, NULL);
        }
    } else {
        static const char *const kv[][2] = {
            {"pcsx_rearmed_bios", "HLE"}, {"pcsx_rearmed_dithering", "disabled"}, {"pcsx_rearmed_spu_thread", "disabled"},
            {"pcsx_rearmed_gpu_thread_rendering", "disabled"}, {"pcsx_rearmed_cd_readahead", "0"},
            {"pcsx_rearmed_frameskip_type", "disabled"}, {"pcsx_rearmed_show_overscan", "disabled"},
        };
        for (unsigned i = 0; i < sizeof kv / sizeof *kv; i++)
            if (!opt_find(kv[i][0]))
                opt_set(kv[i][0], kv[i][1], 1, NULL);
    }
    core.set_environment(environment);
    core.init();
    core.set_video_refresh(video_refresh);
    core.set_audio_sample(audio_sample);
    core.set_audio_sample_batch(audio_batch);
    core.set_input_poll(input_poll);
    core.set_input_state(input_state);
    if (list) {
        printf("%s %s, extensions %s\n", info.library_name, info.library_version, info.valid_extensions);
        for (int i = 0; i < gOptCount; i++)
            printf("%s=%s   [%s]\n", gOpts[i].key, gOpts[i].value, gOpts[i].info ? gOpts[i].info : "not an option of this core");
        return 0;
    }

    game.path = realpath(argv[optind + 1], NULL);
    if (!game.path)
        die("cannot find %s", argv[optind + 1]);
    if (!info.need_fullpath) {
        gameData = read_file(game.path, &game.size);
        game.data = gameData;
    }
    if (!core.load_game(&game))
        die("the core does not load %s", game.path);
    core.get_system_av_info(&av);
    gFps = av.timing.fps;
    gSampleRate = (int)(av.timing.sample_rate + 0.5);
    if (gVerbose)
        fprintf(stderr, "lrrun: %s %s, %.4f fps, %d Hz, RAM %zu, VRAM %zu\n", info.library_name, info.library_version, gFps,
            gSampleRate, core.get_memory_size(RETRO_MEMORY_SYSTEM_RAM), core.get_memory_size(RETRO_MEMORY_VIDEO_RAM));
    /* Flycast reads the options of the expansion slots (VMU) only when all four ports have been set */
    for (unsigned i = 1; gHwUsed && i < 4; i++)
        core.set_controller_port_device(i, RETRO_DEVICE_NONE);
    core.set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
    if (gHwUsed) {
        unsigned w = av.geometry.max_width > 640 ? av.geometry.max_width : 640;
        unsigned h = av.geometry.max_height > 480 ? av.geometry.max_height : 480;
        gl_init();
        fbo_init(w, h);
        gHw.context_reset();
    }
    hook = dlsym(core.h, "lrrun_vblank_hook");
    serial = dlsym(core.h, "lrrun_serial_hook");
    if (hook)
        *hook = vblank_hook;
    if (serial)
        *serial = serial_hook;
    if (gIsDreamcast && !hook)
        fprintf(stderr, "lrrun: core without our patch: no serial console, no VRAM, traces after the vertical blank\n");
    if (cardName && access(cardName, R_OK) == 0) {
        size_t n, m = core.get_memory_size(RETRO_MEMORY_SAVE_RAM);
        uint8_t *d = read_file(cardName, &n);
        if (m)
            memcpy(core.get_memory_data(RETRO_MEMORY_SAVE_RAM), d, n < m ? n : m);
        free(d);
    }
    if (logName) {
        static const char *const names[] = {"gStageFrameCount", "gFlipEnabled"};
        gFrameLog = fopen(out_path(logName, ".txt"), "w");
        for (unsigned i = 0; gFrameLog && i < sizeof names / sizeof *names; i++)
            if (known(names[i]))
                gLogRefs[gLogRefCount++] = parse_ref(names[i]);
    }
    if (traceName)
        trace_open(traceName);
    if (wavName)
        wav_open(wavName);

    clock_gettime(CLOCK_MONOTONIC, &t0);
    while (!gShutdown && !gQuit && (limit < 0 || gFrame < limit)) {
        if ((limit < 0 || gCmdCount) && gPc >= gCmdCount && gFrame >= gWaitUntil && !gCondActive && !gPressPhase && !gBurstLeft)
            break;
        gWantPicture = 1;
        gHookCalls = 0;
        gNewPictures = 0;
        if (gFrameLog) {
            double wall = seconds(CLOCK_MONOTONIC), cpu = seconds(CLOCK_PROCESS_CPUTIME_ID);
            core.run();
            frame_log(seconds(CLOCK_MONOTONIC) - wall, seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu);
        } else {
            core.run();
        }
        if (!gHookCalls && !hook) /* with threads a slow host can return before the next vertical blank */
            vblank_hook();
        for (int i = 0; i < gShotCount; i++) {
            write_png(gShots[i]);
            free(gShots[i]);
        }
        gShotCount = 0;
        if (gBurstLeft) {
            char name[300];
            snprintf(name, sizeof name, "%s_%d", gBurst, gBurstNumber++);
            write_png(name);
            gBurstLeft--;
        }
        do_states();
        gFrame++;
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    if (gShutdown)
        fprintf(stderr, "lrrun: the core asked for the end\n");
    {
        double s = t1.tv_sec - t0.tv_sec + (t1.tv_nsec - t0.tv_nsec) / 1e9;
        fprintf(stderr, "lrrun: %ld frames in %.1f s (%.0f fps)\n", gFrame, s, gFrame / s);
    }
    trace_close();
    wav_close();
    if (gFrameLog)
        fclose(gFrameLog);
    if (cardName) {
        size_t m = core.get_memory_size(RETRO_MEMORY_SAVE_RAM);
        FILE *f = m ? fopen(cardName, "wb") : NULL;
        if (f) {
            fwrite(core.get_memory_data(RETRO_MEMORY_SAVE_RAM), 1, m, f);
            fclose(f);
        }
    }
    core.unload_game();
    fflush(NULL);
    if (tempSave) { /* two levels are enough: flycast makes dc/ */
        char path[8192];
        for (int pass = 0; pass < 2; pass++) {
            const char *sub = pass ? "" : "/dc";
            DIR *dir;
            struct dirent *e;
            snprintf(path, sizeof path, "%s%s", gSaveDir, sub);
            if (!(dir = opendir(path)))
                continue;
            while ((e = readdir(dir))) {
                snprintf(path, sizeof path, "%s%s/%s", gSaveDir, sub, e->d_name);
                unlink(path);
            }
            closedir(dir);
            snprintf(path, sizeof path, "%s%s", gSaveDir, sub);
            rmdir(path);
        }
    }
    _exit(gFailed ? 3 : gShutdown ? 4 : 0); /* some cores crash in their destructors */
}
