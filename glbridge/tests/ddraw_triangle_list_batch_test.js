"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const { execFileSync } = require("node:child_process");

const root = path.resolve(__dirname, "..");
const directory = fs.mkdtempSync(path.join(os.tmpdir(), "ddraw-triangle-list-"));
const source = fs.readFileSync(path.join(root, "ddrawproxy/d3d7_proxy.inc"), "utf8");
function method(name) {
    const start = source.indexOf("static BOOL " + name + "(");
    assert(start >= 0, name);
    return source.slice(start, source.indexOf("\n}", start) + 2);
}
try {
    const code = `
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "d3d9proxy/d3d9_protocol.h"
#include "runtime/d9wg_screen_clip_cache.h"
typedef int BOOL;
typedef uint32_t UINT, DWORD, D3DPRIMITIVETYPE;
typedef uint8_t BYTE;
typedef struct { DWORD dwX, dwY, dwWidth, dwHeight; } D3DVIEWPORT7;
typedef struct {
    DWORD list_stride, list_sequence, list_offset, list_fvf, list_generation;
    DWORD wire_handle, render_states[256];
    D9WGClipLegacyStatus clip_status;
    D3DVIEWPORT7 viewport;
} D3D7Device;
#define TRUE 1
#define FALSE 0
#define D3DPT_TRIANGLELIST 4
#define D3DFVF_POSITION_MASK 14
#define D3DFVF_XYZRHW 4
#define D3DRENDERSTATE_CLIPPING 136
#define ZeroMemory(p,n) memset(p,0,n)
#define CopyMemory(d,s,n) memcpy(d,s,n)
#define EnterCriticalSection(p) assert(++lock_depth == 1)
#define LeaveCriticalSection(p) assert(--lock_depth == 0)

static BYTE wire[4096], *g_dma_buffer = wire;
static UINT g_batch_bytes = 32, g_command_count, g_sequence, g_transport_generation = 1;
static UINT capacity = sizeof(wire), lock_depth, full_clip_checks, declarations, dirty;
static BYTE *batch_base(void) { return wire; }
static UINT batch_capacity(void) { return capacity; }
static BOOL d3d7_primitive_counts(UINT type, UINT vertices, UINT *count) {
    *count = type == 4 ? vertices / 3 : vertices - 2;
    return vertices >= 3;
}
static BOOL d3d7_emit_fvf(D3D7Device *d, DWORD fvf, UINT *stride) {
    (void)d;
    declarations++;
    if (fvf != 0x144 && fvf != 0x244) return FALSE;
    *stride = fvf == 0x144 ? 28 : 36;
    g_sequence++; g_command_count++;
    return TRUE;
}
static BOOL reserve_command_locked(UINT op, UINT payload, UINT bytes, BYTE **out, BYTE **blob) {
    UINT size = D9WG_ALIGN8(sizeof(D9WGCommandHeader) + payload + bytes);
    if (size > capacity - g_batch_bytes) return FALSE;
    D9WGCommandHeader *hdr = (void *)(wire + g_batch_bytes);
    memset(hdr, 0, size);
    hdr->opcode = op; hdr->size = size; hdr->sequence = g_sequence++;
    *out = (BYTE *)(hdr + 1); *blob = *out + payload;
    g_batch_bytes += size; g_command_count++;
    return TRUE;
}
static BOOL d3d7_draw_clip_status_locked(D3D7Device *d, DWORD fvf, const void *v,
        UINT n, const void *indices, UINT ic, BOOL screen, D9WGClipLegacyStatus *s) {
    (void)d; (void)fvf; (void)v; (void)n; (void)indices; (void)ic; (void)screen;
    full_clip_checks++; s->status = 0xaa000005u; return TRUE;
}
static void d3d7_mark_draw_surfaces_dirty(D3D7Device *d) { (void)d; dirty++; }
${method("d3d7_multiply_u32")}
${method("d3d7_append_triangle_list")}
${method("d3d7_list_inside_viewport")}
${method("d3d7_emit_draw_up_raw")}

int main(void) {
    D3D7Device d = { .wire_handle = 7, .viewport = {0, 0, 800, 600} };
    d.render_states[D3DRENDERSTATE_CLIPPING] = 1;
    float vertices[6][9] = {0};
    float data[3][7] = {{0, 0, 0, 1}, {800, 600, 1, 1}, {7, 4, .5f, 1}};
    assert(d3d7_emit_draw_up_raw(&d, 4, 0x144, data, 3));
    UINT offset = d.list_offset;
    D9WGDrawPrimitiveUP *draw = (void *)(wire + offset + sizeof(D9WGCommandHeader));
    assert(draw->vertex_bytes == 84 && full_clip_checks == 1);
    d.clip_status.status = 0xaafff005u;
    data[2][1] = 42;
    assert(d3d7_emit_draw_up_raw(&d, 4, 0x144, data, 3));
    assert(dirty == 2 && declarations == 1 && d.list_offset == offset);
    assert(full_clip_checks == 1 && d.clip_status.status == 0xaa000005u);
    assert(draw->primitive_count == 2 && draw->vertex_bytes == 168 && draw->vertex_count == 6);
    assert(!memcmp(wire + draw->vertex_data_offset + 84, data, 84));
    assert(g_batch_bytes == D9WG_ALIGN8(draw->vertex_data_offset + 168));
    data[2][3] = -1;
    assert(d3d7_emit_draw_up_raw(&d, 4, 0x144, data, 3) && full_clip_checks == 2);
    g_sequence++; /* Any other packet, including a texture or sampler change. */
    assert(d3d7_emit_draw_up_raw(&d, 4, 0x144, data, 3) && d.list_offset != offset);
    offset = d.list_offset;
    assert(d3d7_emit_draw_up_raw(&d, 4, 0x244, vertices, 3) && d.list_offset != offset);
    assert(d3d7_emit_draw_up_raw(&d, 5, 0x244, vertices, 3) && !d.list_stride);
    assert(d3d7_emit_draw_up_raw(&d, 4, 0x144, vertices, 4) && !d.list_stride);
    assert(d3d7_emit_draw_up_raw(&d, 4, 0x144, data, 3));
    draw = (void *)(wire + d.list_offset + sizeof(D9WGCommandHeader));
    draw->vertex_count = 65535;
    assert(!d3d7_append_triangle_list(&d, 0x144, data, 3, 1));
    draw->vertex_count = 3;
    capacity = g_batch_bytes;
    assert(!d3d7_append_triangle_list(&d, 0x144, data, 3, 1));
    capacity = sizeof(wire);
    g_transport_generation++;
    assert(!d3d7_append_triangle_list(&d, 0x144, data, 3, 1));
    g_command_count = 0; g_batch_bytes = 32;
    assert(!d3d7_append_triangle_list(&d, 0x144, data, 3, 1));
    assert(d3d7_emit_draw_up_raw(&d, 4, 0x144, data, 3) && !lock_depth);
    return 0;
}`;
    fs.writeFileSync(path.join(directory, "test.c"), code);
    execFileSync("cc", ["-std=c99", "-Wall", "-Wextra", "-Werror", "-I", root, "test.c", "-o", "test"], { cwd: directory });
    execFileSync(path.join(directory, "test"));
} finally {
    fs.rmSync(directory, { recursive: true, force: true });
}
