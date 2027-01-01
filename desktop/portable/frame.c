// Adapt libmpv's parameter list to a checked, caller-owned RGBA slice.
#include <stdint.h>
#include <stddef.h>
#include <mpv/render.h>

#ifdef _WIN32
// Blood links the package C object even into isolated model tests whose
// runtime omits mpv. Only bind renderer entry points when a player exists.
// The player already imports this exact DLL. Never search for another copy.
#include <windows.h>
#define RESOLVE(fn, failure) \
    HMODULE module_##fn = GetModuleHandleW(L"libmpv-2.dll"); \
    if (!module_##fn) return failure; \
    __typeof__(&fn) call_##fn = (__typeof__(&fn))GetProcAddress(module_##fn, #fn); \
    if (!call_##fn) return failure
#else
#define RESOLVE(fn, failure)
#define call_mpv_render_context_create mpv_render_context_create
#define call_mpv_render_context_update mpv_render_context_update
#define call_mpv_render_context_render mpv_render_context_render
#define call_mpv_command_async mpv_command_async
#endif

mpv_render_context *bt_surface_open(mpv_handle *player) {
    mpv_render_context *ctx = NULL;
    mpv_render_param params[] = {{MPV_RENDER_PARAM_API_TYPE, (void *)MPV_RENDER_API_TYPE_SW}, {0}};
    RESOLVE(mpv_render_context_create, NULL);
    return call_mpv_render_context_create(&ctx, player, params) < 0 ? NULL : ctx;
}

int bt_surface_draw(mpv_render_context *ctx, unsigned char *rgba, uint64_t capacity,
                    uint64_t w, uint64_t h, int force) {
    if (!ctx || !rgba || !w || !h || w > 4096 || h > 4096 || capacity < w*h*4) return -1;
    RESOLVE(mpv_render_context_update, -1);
    RESOLVE(mpv_render_context_render, -1);
    if (!(call_mpv_render_context_update(ctx) & MPV_RENDER_UPDATE_FRAME) && !force) return 0;
    int size[] = {(int)w, (int)h}, block = 0;
    size_t stride = w * 4;
    mpv_render_param params[] = {
        {MPV_RENDER_PARAM_SW_SIZE, size}, {MPV_RENDER_PARAM_SW_FORMAT, (void *)"rgb0"},
        {MPV_RENDER_PARAM_SW_STRIDE, &stride}, {MPV_RENDER_PARAM_SW_POINTER, rgba},
        {MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME, &block}, {0}
    };
    if (call_mpv_render_context_render(ctx, params) < 0) return -1;
    for (size_t i = 3; i < w*h*4; i += 4) rgba[i] = 255;
    return 1;
}

// URL and title are opaque arguments, never parsed as commands.
int bt_surface_track(mpv_handle *h, int subtitle, const char *url, const char *name) {
    const char *args[] = {subtitle ? "sub-add" : "audio-add", url, "select", name, NULL};
    RESOLVE(mpv_command_async, -1);
    return call_mpv_command_async(h, 0, args);
}
