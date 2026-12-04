/*
 * Direct3D 7 immediate-mode frontend.
 *
 * This file is included by ddraw_proxy.c after the DirectDraw surface
 * implementation.  It therefore uses the same object graph, resource handles
 * and D9WG transport; a D3D texture/render target is literally the DDSurface
 * the application supplied rather than a wrapper around a second resource.
 */

#define D3D7_MAX_RENDER_STATES 256u
#define D3D7_MAX_TEXTURE_STAGES 8u
#define D3D7_MAX_TEXTURE_STAGE_STATES 33u
#define D3D7_MAX_TRANSFORMS 24u
#define D3D7_MAX_LIGHTS 8u
#define D3D7_MAX_CLIP_PLANES 6u
#define D3D7_MAX_VERTEX_ELEMENTS 24u

/* Logical input binding, including a deferred empty strided declaration. */
#define D3D7_INPUT_PACKED 0u
#define D3D7_INPUT_STRIDED 1u
#define D3D7_INPUT_EMPTY_INDEXED_STRIDED 2u
#define D3D7_INPUT_VERTEX_BUFFER 3u

typedef struct D3D7VertexBuffer D3D7VertexBuffer;
typedef struct D3D7StateBlock D3D7StateBlock;

typedef D9WGFVFLayout D3D7FVFLayout;

struct D3D7StateBlock {
    D3D7StateBlock *next;
    DWORD handle;
    D3DSTATEBLOCKTYPE type;
    BOOL all_lights_scope;
    BYTE render_mask[D3D7_MAX_RENDER_STATES];
    BYTE texture_stage_mask[D3D7_MAX_TEXTURE_STAGES]
            [D3D7_MAX_TEXTURE_STAGE_STATES];
    BYTE texture_mask[D3D7_MAX_TEXTURE_STAGES];
    BYTE transform_mask[D3D7_MAX_TRANSFORMS];
    BYTE light_mask[D3D7_MAX_LIGHTS];
    BYTE light_enable_mask[D3D7_MAX_LIGHTS];
    BYTE clip_plane_mask[D3D7_MAX_CLIP_PLANES];
    BOOL viewport_mask;
    BOOL material_mask;
    DWORD render_states[D3D7_MAX_RENDER_STATES];
    DWORD texture_stage_states[D3D7_MAX_TEXTURE_STAGES]
            [D3D7_MAX_TEXTURE_STAGE_STATES];
    DDSurface *textures[D3D7_MAX_TEXTURE_STAGES];
    D3DMATRIX transforms[D3D7_MAX_TRANSFORMS];
    D3DLIGHT7 lights[D3D7_MAX_LIGHTS];
    BOOL light_set[D3D7_MAX_LIGHTS];
    BOOL light_enabled[D3D7_MAX_LIGHTS];
    D9WGLightState *extra_lights;
    float clip_planes[D3D7_MAX_CLIP_PLANES][4];
    D3DVIEWPORT7 viewport;
    D3DMATERIAL7 material;
};

struct D3D7Device {
    const IDirect3DDevice7Vtbl *vtbl;
    const IDirect3DDevice3Vtbl *device3_vtbl;
    const IDirect3DDevice2Vtbl *device2_vtbl;
    const IDirect3DDeviceVtbl *device1_vtbl;
    LONG ref;
    DDrawObject *owner;
    D3D7Device *next_in_owner;
    DWORD wire_handle;
    BOOL wire_created;
    DDSurface *render_target;
    BOOL render_target_invalid;
    BOOL render_target_pending;
    BOOL legacy_failed_rt;
    DDSurface *aggregate_surface; /* Device1's public IUnknown is Surface1 */
    /* Which of the three device GUIDs CreateDevice was given. GetCaps has to
     * answer for that device, not for the best one this DLL can offer: an app
     * that asked for the non-T&L HAL and is told it has hardware T&L will
     * measure the wrong thing and believe the wrong caps. */
    GUID device_guid;
    UINT creation_version;
    UINT draw_input_kind;
    DWORD draw_input_fvf;
    /* A draw can grow only while it is the last command in the open batch. */
    DWORD list_sequence, list_generation, list_offset, list_fvf, list_stride;
    BOOL legacy_texture_blending;
    BOOL in_scene;
    D3DVIEWPORT7 viewport;
    D3DMATERIAL7 material;
    /* D3D7's CPU processor retains its last processed positive shininess.
     * SetMaterial/GetMaterial and GPU draws keep the actual material value. */
    float process_specular_power;
    float process_normal_inverse[16];
    D3DMATRIX transforms[D3D7_MAX_TRANSFORMS];
    D3DMATRIX legacy_projection, legacy_clipspace;
    DWORD render_states[D3D7_MAX_RENDER_STATES];
    DWORD rejected_render_values[D3D7_MAX_RENDER_STATES];
    BYTE rejected_render_set[D3D7_MAX_RENDER_STATES];
    DWORD texture_stage_states[D3D7_MAX_TEXTURE_STAGES]
            [D3D7_MAX_TEXTURE_STAGE_STATES];
    DDSurface *textures[D3D7_MAX_TEXTURE_STAGES];
    D3DLIGHT7 lights[D3D7_MAX_LIGHTS];
    BOOL light_set[D3D7_MAX_LIGHTS];
    BOOL light_enabled[D3D7_MAX_LIGHTS];
    D9WGLightState *extra_lights;
    float clip_planes[D3D7_MAX_CLIP_PLANES][4];
    D9WGClipLegacyStatus clip_status;
    D9WGScreenClipCache screen_clip_cache;
    D3D7StateBlock *state_blocks;
    D3D7StateBlock *recording_state_block;
    DWORD next_state_block_handle;
    D3DLegacyViewport *legacy_viewports;
    D3DLegacyViewport *legacy_current_viewport;
    D3DLegacyMatrix *legacy_matrices;
    D3DMATRIXHANDLE legacy_transform_handles[D3D7_MAX_TRANSFORMS];
    BYTE *legacy_vertices;
    WORD *legacy_indices;
    DWORD legacy_vertex_count;
    DWORD legacy_vertex_capacity;
    DWORD legacy_index_count;
    DWORD legacy_index_capacity;
    DWORD legacy_fvf;
    DWORD legacy_draw_flags;
    D3DPRIMITIVETYPE legacy_primitive_type;
    BOOL legacy_in_begin;
    D3DSTATS legacy_stats;
    D3DMATERIALHANDLE legacy_material_handle;
    D3DLegacyMaterial *legacy_material;
    UINT legacy_vertex_stride;
    D3DPICKRECORD *legacy_pick_records;
    DWORD legacy_pick_record_count;
    DWORD legacy_pick_record_capacity;
};

struct D3D7VertexBuffer {
    const IDirect3DVertexBuffer7Vtbl *vtbl;
    const IDirect3DVertexBufferVtbl *legacy_vtbl;
    LONG ref;
    DDrawObject *owner;
    unsigned creation_version;
    BOOL owner_public_ref;
    uint32_t handle;
    D3DVERTEXBUFFERDESC desc;
    UINT stride;
    UINT byte_count;
    BYTE *shadow;
    D9WGClipBuffer clips;
    BOOL locked;
    DWORD lock_flags;
};

static IDirect3DDevice7Vtbl g_d3d7_device_vtbl;
static IDirect3DVertexBuffer7Vtbl g_d3d7_vb_vtbl;
static IDirect3DDevice3Vtbl g_d3d3_device_vtbl;
static IDirect3DDevice2Vtbl g_d3d2_device_vtbl;
static IDirect3DDeviceVtbl g_d3d1_device_vtbl;
static IDirect3DVertexBufferVtbl g_d3d_vb_vtbl;
static BOOL d3d7_sync_initial_state(D3D7Device *device);
static BOOL d3d7_emit_sampler_state(D3D7Device *device, DWORD stage,
        DWORD state, DWORD value);
static float d3d7_sqrt(float value);
static void d3d_legacy_device_cleanup(D3D7Device *device);

static DDrawObject *d3d7_object_from_iface(IDirect3D7 *iface)
{
    return (DDrawObject *)((BYTE *)iface - offsetof(DDrawObject, d3d7_vtbl));
}

static D3D7Device *d3d7_device_from_iface(IDirect3DDevice7 *iface)
{
    return (D3D7Device *)iface;
}

static D3D7VertexBuffer *d3d7_vb_from_iface(IDirect3DVertexBuffer7 *iface)
{
    return (D3D7VertexBuffer *)iface;
}

static BOOL d3d7_multiply_u32(UINT left, UINT right, UINT *out)
{
    if (left && right > 0xffffffffu / left) return FALSE;
    *out = left * right;
    return TRUE;
}

static BOOL d3d7_primitive_counts(D3DPRIMITIVETYPE type, UINT element_count,
        UINT *primitive_count)
{
    switch (type) {
    case D3DPT_POINTLIST:
        *primitive_count = element_count;
        return element_count != 0;
    case D3DPT_LINELIST:
        *primitive_count = element_count / 2u;
        return *primitive_count != 0;
    case D3DPT_LINESTRIP:
        if (element_count < 2u) return FALSE;
        *primitive_count = element_count - 1u;
        return TRUE;
    case D3DPT_TRIANGLELIST:
        *primitive_count = element_count / 3u;
        return *primitive_count != 0;
    case D3DPT_TRIANGLESTRIP:
    case D3DPT_TRIANGLEFAN:
        if (element_count < 3u) return FALSE;
        *primitive_count = element_count - 2u;
        return TRUE;
    default:
        return FALSE;
    }
}

static BOOL d3d7_decode_fvf(DWORD fvf, D3D7FVFLayout *layout,
        D9WGVertexElement *elements, UINT *element_count)
{
    return d9wg_fvf_decode(D9WG_FVF_D3D7, fvf, elements,
            D3D7_MAX_VERTEX_ELEMENTS, element_count, layout);
}

/*
 * D3DRS_WRAPn is not a sampler address mode.  It changes interpolation for
 * one texture-coordinate set so that 0 and 1 are coincident and every
 * primitive crosses their seam by the shortest route.  WebGPU has no
 * primitive-wide shader stage, but the D3D7 frontend still owns the source
 * vertices here.  Give each line/triangle private copies and add an integral
 * offset to the wrapped components before the normal linear interpolation.
 * A repeat sampler maps those private -1..2 coordinates back to the same
 * texels after interpolation.
 */
#define D3D7_WRAP_PREPARE_ERROR (-1)
#define D3D7_WRAP_PREPARE_NONE 0
#define D3D7_WRAP_PREPARE_READY 1

typedef struct D3D7WrapSamplerOverride {
    DWORD address_u_stages;
    DWORD address_v_stages;
} D3D7WrapSamplerOverride;

static DWORD d3d7_wrap_mask(const D3D7Device *device, UINT coordinate_set)
{
    DWORD mask;
    if (coordinate_set >= D3D7_MAX_TEXTURE_STAGES) return 0;
    mask = device->render_states[D3D9RS_WRAP0 + coordinate_set] & 0x0fu;
    /* WRAPU/WRAPV are the pre-multitexture spellings of WRAP0's first two
     * bits.  Keep accepting them even if an old state block predates the
     * alias synchronisation in SetRenderState below. */
    if (!coordinate_set) {
        if (device->render_states[D3DRENDERSTATE_WRAPU]) mask |= 1u;
        if (device->render_states[D3DRENDERSTATE_WRAPV]) mask |= 2u;
    }
    return mask;
}

static BOOL d3d7_fvf_uses_wrap(D3D7Device *device, DWORD fvf)
{
    D3D7FVFLayout layout;
    D9WGVertexElement elements[D3D7_MAX_VERTEX_ELEMENTS];
    UINT element_count = 0;
    UINT coordinate_set;
    if (!d3d7_decode_fvf(fvf, &layout, elements, &element_count))
        return FALSE;
    for (coordinate_set = 0; coordinate_set < layout.texcoord_count;
            ++coordinate_set) {
        UINT components = layout.texcoord_bytes[coordinate_set] / sizeof(float);
        DWORD available = components >= 4u ? 0x0fu : ((1u << components) - 1u);
        if (d3d7_wrap_mask(device, coordinate_set) & available) return TRUE;
    }
    return FALSE;
}

static float d3d7_wrap_distance(float left, float right)
{
    float distance = left - right;
    return distance < 0.0f ? -distance : distance;
}

static void d3d7_unwrap_primitive_coordinate(BYTE *vertices, UINT stride,
        UINT vertex_count, UINT offset)
{
    float value[3];
    float best_score;
    int best_shift1 = 0, best_shift2 = 0;
    int shift1, shift2;
    UINT vertex;

    for (vertex = 0; vertex < vertex_count; ++vertex) {
        CopyMemory(&value[vertex], vertices + vertex * stride + offset,
                sizeof(value[vertex]));
        /* Direct3D defines wrapped interpolation only for [0,1].  Preserve
         * the application's bytes for the explicitly undefined case. */
        if (!(value[vertex] >= 0.0f && value[vertex] <= 1.0f)) return;
    }
    best_score = d3d7_wrap_distance(value[0], value[1]);
    if (vertex_count == 3u)
        best_score += d3d7_wrap_distance(value[1], value[2]) +
                d3d7_wrap_distance(value[2], value[0]);

    for (shift1 = -1; shift1 <= 1; ++shift1) {
        int first_shift = vertex_count == 3u ? -1 : 0;
        int last_shift = vertex_count == 3u ? 1 : 0;
        for (shift2 = first_shift; shift2 <= last_shift; ++shift2) {
            float adjusted1 = value[1] + (float)shift1;
            float adjusted2 = vertex_count == 3u
                    ? value[2] + (float)shift2 : value[0];
            float score = d3d7_wrap_distance(value[0], adjusted1);
            if (vertex_count == 3u)
                score += d3d7_wrap_distance(adjusted1, adjusted2) +
                        d3d7_wrap_distance(adjusted2, value[0]);
            /* Strict comparison deliberately preserves the original values
             * when two seam placements have the same minimum perimeter. */
            if (score < best_score) {
                best_score = score;
                best_shift1 = shift1;
                best_shift2 = shift2;
            }
        }
    }
    value[1] += (float)best_shift1;
    CopyMemory(vertices + stride + offset, &value[1], sizeof(value[1]));
    if (vertex_count == 3u) {
        value[2] += (float)best_shift2;
        CopyMemory(vertices + 2u * stride + offset, &value[2],
                sizeof(value[2]));
    }
}

static BOOL d3d7_primitive_element(D3DPRIMITIVETYPE type, UINT primitive,
        UINT corner, UINT *element, UINT *corners)
{
    switch (type) {
    case D3DPT_LINELIST:
        *corners = 2u;
        *element = primitive * 2u + corner;
        return corner < 2u;
    case D3DPT_LINESTRIP:
        *corners = 2u;
        *element = primitive + corner;
        return corner < 2u;
    case D3DPT_TRIANGLELIST:
        *corners = 3u;
        *element = primitive * 3u + corner;
        return corner < 3u;
    case D3DPT_TRIANGLESTRIP:
        *corners = 3u;
        if ((primitive & 1u) && corner < 2u)
            *element = primitive + 1u - corner;
        else
            *element = primitive + corner;
        return corner < 3u;
    case D3DPT_TRIANGLEFAN:
        *corners = 3u;
        *element = corner ? primitive + corner : 0u;
        return corner < 3u;
    default:
        return FALSE;
    }
}

static int d3d7_prepare_wrapped_primitives(D3D7Device *device,
        D3DPRIMITIVETYPE primitive_type, DWORD fvf, const void *vertices,
        DWORD vertex_count, const WORD *indices, DWORD element_count,
        D3DPRIMITIVETYPE *prepared_type, BYTE **prepared_vertices,
        DWORD *prepared_vertex_count)
{
    D3D7FVFLayout layout;
    D9WGVertexElement elements[D3D7_MAX_VERTEX_ELEMENTS];
    UINT declaration_count = 0;
    UINT primitive_count, corners = 0, primitive, corner, coordinate_set;
    UINT expanded_count, expanded_bytes, source_bytes, ignored_element;
    BYTE *expanded;

    *prepared_vertices = NULL;
    *prepared_vertex_count = 0;
    /* The raw emitter validates the FVF. Avoid building two declarations per
     * call when none of the supplied texture coordinates use wrap state. */
    UINT sets = (fvf & D3DFVF_TEXCOUNT_MASK) >> D3DFVF_TEXCOUNT_SHIFT;
    for (coordinate_set = 0; coordinate_set < sets; ++coordinate_set)
        if (d3d7_wrap_mask(device, coordinate_set)) break;
    if (coordinate_set == sets) return D3D7_WRAP_PREPARE_NONE;
    if (!vertices || !d3d7_decode_fvf(fvf, &layout, elements,
            &declaration_count))
        return D3D7_WRAP_PREPARE_ERROR;
    if (!d3d7_fvf_uses_wrap(device, fvf)) return D3D7_WRAP_PREPARE_NONE;
    if (!d3d7_primitive_counts(primitive_type, element_count,
            &primitive_count))
        return D3D7_WRAP_PREPARE_ERROR;
    if (!d3d7_primitive_element(primitive_type, 0, 0, &ignored_element,
            &corners))
        return D3D7_WRAP_PREPARE_NONE;
    if (!d3d7_multiply_u32(vertex_count, layout.stride, &source_bytes) ||
            !d3d7_multiply_u32(primitive_count, corners, &expanded_count) ||
            !d3d7_multiply_u32(expanded_count, layout.stride,
                    &expanded_bytes))
        return D3D7_WRAP_PREPARE_ERROR;
    (void)source_bytes;
    expanded = (BYTE *)heap_alloc_zero(expanded_bytes);
    if (!expanded) return D3D7_WRAP_PREPARE_ERROR;

    for (primitive = 0; primitive < primitive_count; ++primitive) {
        BYTE *primitive_vertices = expanded + primitive * corners * layout.stride;
        for (corner = 0; corner < corners; ++corner) {
            UINT element, source_vertex;
            if (!d3d7_primitive_element(primitive_type, primitive, corner,
                    &element, &corners) || element >= element_count) {
                heap_free(expanded);
                return D3D7_WRAP_PREPARE_ERROR;
            }
            source_vertex = indices ? indices[element] : element;
            if (source_vertex >= vertex_count) {
                heap_free(expanded);
                return D3D7_WRAP_PREPARE_ERROR;
            }
            CopyMemory(primitive_vertices + corner * layout.stride,
                    (const BYTE *)vertices + source_vertex * layout.stride,
                    layout.stride);
        }
        for (coordinate_set = 0;
                coordinate_set < layout.texcoord_count; ++coordinate_set) {
            DWORD mask = d3d7_wrap_mask(device, coordinate_set);
            UINT component_count =
                    layout.texcoord_bytes[coordinate_set] / sizeof(float);
            UINT component;
            for (component = 0; component < component_count; ++component) {
                if (mask & (1u << component))
                    d3d7_unwrap_primitive_coordinate(primitive_vertices,
                            layout.stride, corners,
                            layout.texcoord_offset[coordinate_set] +
                                component * sizeof(float));
            }
        }
    }
    *prepared_type = corners == 2u ? D3DPT_LINELIST : D3DPT_TRIANGLELIST;
    *prepared_vertices = expanded;
    *prepared_vertex_count = expanded_count;
    return D3D7_WRAP_PREPARE_READY;
}

static BOOL d3d7_begin_wrap_sampler_override(D3D7Device *device,
        D3D7WrapSamplerOverride *override)
{
    UINT stage;
    ZeroMemory(override, sizeof(*override));
    for (stage = 0; stage < D3D7_MAX_TEXTURE_STAGES; ++stage) {
        UINT coordinate_set =
                device->texture_stage_states[stage][D3DTSS_TEXCOORDINDEX] &
                0xffffu;
        DWORD mask = d3d7_wrap_mask(device, coordinate_set);
        DWORD desired_u =
                device->texture_stage_states[stage][D3DTSS_ADDRESSU];
        DWORD desired_v =
                device->texture_stage_states[stage][D3DTSS_ADDRESSV];
        if ((mask & 1u) && desired_u != D3DTADDRESS_WRAP) {
            if (!d3d7_emit_sampler_state(device, stage,
                    D3D9SAMP_ADDRESSU, D3DTADDRESS_WRAP))
                return FALSE;
            override->address_u_stages |= 1u << stage;
        }
        if ((mask & 2u) && desired_v != D3DTADDRESS_WRAP) {
            if (!d3d7_emit_sampler_state(device, stage,
                    D3D9SAMP_ADDRESSV, D3DTADDRESS_WRAP))
                return FALSE;
            override->address_v_stages |= 1u << stage;
        }
    }
    return TRUE;
}

static BOOL d3d7_end_wrap_sampler_override(D3D7Device *device,
        const D3D7WrapSamplerOverride *override)
{
    BOOL result = TRUE;
    UINT stage;
    for (stage = 0; stage < D3D7_MAX_TEXTURE_STAGES; ++stage) {
        if ((override->address_u_stages & (1u << stage)) &&
                !d3d7_emit_sampler_state(device, stage, D3D9SAMP_ADDRESSU,
                    device->texture_stage_states[stage][D3DTSS_ADDRESSU]))
            result = FALSE;
        if ((override->address_v_stages & (1u << stage)) &&
                !d3d7_emit_sampler_state(device, stage, D3D9SAMP_ADDRESSV,
                    device->texture_stage_states[stage][D3DTSS_ADDRESSV]))
            result = FALSE;
    }
    return result;
}

static BOOL d3d7_emit_fvf(D3D7Device *device, DWORD fvf, UINT *stride_out)
{
    D3D7FVFLayout layout;
    D9WGVertexElement elements[D3D7_MAX_VERTEX_ELEMENTS];
    D9WGSetFVF command;
    UINT count = 0;
    UINT bytes;
    uint8_t *payload;
    uint8_t *blob;
    BOOL result;

    if (!d3d7_decode_fvf(fvf, &layout, elements, &count)) return FALSE;
    bytes = count * sizeof(elements[0]);
    ZeroMemory(&command, sizeof(command));
    EnterCriticalSection(&g_transport_lock);
    result = reserve_command_locked(D9WG_OP_SET_FVF, sizeof(command), bytes,
            &payload, &blob);
    if (result) {
        command.device_handle = device->wire_handle;
        command.fvf = ddraw_fvf_to_d3d9(fvf);
        command.element_count = count;
        CopyMemory(payload, &command, sizeof(command));
        CopyMemory(blob, elements, bytes);
    }
    LeaveCriticalSection(&g_transport_lock);
    if (stride_out) *stride_out = layout.stride;
    return result;
}

/* Only extend the unsubmitted tail. The shared command sequence changes on
 * any intervening reservation, including state changes from another frontend.
 * Flushes empty the batch and remaps change the transport generation. */
static BOOL d3d7_append_triangle_list(D3D7Device *device, DWORD fvf,
        const void *vertices, UINT vertex_count, UINT primitive_count)
{
    if (!g_dma_buffer || !g_command_count || !device->list_stride ||
            device->list_sequence != g_sequence || device->list_fvf != fvf ||
            device->list_generation != g_transport_generation ||
            device->list_offset >= g_batch_bytes) return FALSE;
    uint8_t *base = batch_base();
    D9WGCommandHeader *header = (D9WGCommandHeader *)(base + device->list_offset);
    D9WGDrawPrimitiveUP *draw = (D9WGDrawPrimitiveUP *)(header + 1);
    UINT extra;
    if (header->opcode != D9WG_OP_DRAW_PRIMITIVE_UP ||
            header->size != g_batch_bytes - device->list_offset ||
            draw->device_handle != device->wire_handle ||
            draw->vertex_count > 65535u || vertex_count > 65535u - draw->vertex_count ||
            !d3d7_multiply_u32(vertex_count, device->list_stride, &extra) ||
            D9WG_ALIGN8(extra) > batch_capacity() - g_batch_bytes) return FALSE;
    /* Replace the old end padding with vertices, then align the new tail. */
    uint8_t *end = base + draw->vertex_data_offset + draw->vertex_bytes;
    CopyMemory(end, vertices, extra);
    draw->vertex_count += vertex_count;
    draw->primitive_count += primitive_count;
    draw->vertex_bytes += extra;
    header->size = D9WG_ALIGN8(sizeof(*header) + sizeof(*draw) + draw->vertex_bytes);
    g_batch_bytes = device->list_offset + header->size;
    ZeroMemory(end + extra, base + g_batch_bytes - (end + extra));
    return TRUE;
}

/* For a previously validated XYZRHW layout, points in a zero-origin viewport
 * with depth in [0,1] and bounded positive reciprocal W are inside all six
 * planes. Unsigned IEEE-754 word comparisons also reject negative and NaN
 * components. Other inputs retain the full screen-to-clip conversion. */
static BOOL d3d7_list_inside_viewport(const D3D7Device *device, DWORD fvf,
        const BYTE *vertices, UINT count, D9WGClipLegacyStatus *status)
{
    if (!device->list_stride || device->list_fvf != fvf ||
            (fvf & D3DFVF_POSITION_MASK) != D3DFVF_XYZRHW ||
            count > UINT32_MAX / device->list_stride) return FALSE;
    if (!device->render_states[D3DRENDERSTATE_CLIPPING]) return TRUE;
    const D3DVIEWPORT7 *vp = &device->viewport;
    if (vp->dwX || vp->dwY || !vp->dwWidth || !vp->dwHeight ||
            vp->dwWidth > 65535u || vp->dwHeight > 65535u) return FALSE;
    float width = (float)vp->dwWidth, height = (float)vp->dwHeight;
    DWORD xmax, ymax;
    CopyMemory(&xmax, &width, sizeof(xmax));
    CopyMemory(&ymax, &height, sizeof(ymax));
    for (UINT i = 0; i < count; ++i, vertices += device->list_stride) {
        DWORD w = d9wg_screen_clip_word(vertices, 12);
        if (d9wg_screen_clip_word(vertices, 0) > xmax ||
                d9wg_screen_clip_word(vertices, 4) > ymax ||
                d9wg_screen_clip_word(vertices, 8) > 0x3f800000u ||
                w < 0x1f800000u || w > 0x5f800000u) return FALSE;
    }
    status->status &= 0xff000fffu;
    return TRUE;
}

/* A submitted draw may update either attachment. Invalidate the shared
 * memory so a later legacy Lock sees actual depth/stencil as well as color. */
static void d3d7_mark_draw_surfaces_dirty(D3D7Device *device)
{
    if (!device->render_target) return;
    device->render_target->memory->gpu_dirty = TRUE;
    surface_memory_changed(device->render_target->memory);
    if (device->render_target->attached_depth &&
            ((device->render_states[D3DRENDERSTATE_ZENABLE] &&
              device->render_states[D3DRENDERSTATE_ZWRITEENABLE]) ||
             device->render_states[D3DRENDERSTATE_STENCILENABLE]))
    {
        device->render_target->attached_depth->memory->gpu_dirty = TRUE;
        surface_memory_changed(device->render_target->attached_depth->memory);
    }
}

static BOOL d3d7_draw_clip_status_locked(D3D7Device *device, DWORD fvf,
        const void *vertices, uint32_t vertex_count, const WORD *indices, uint32_t index_count,
        BOOL screen, D9WGClipLegacyStatus *status)
{
    D9WGProcessLayout layout;
    if (!d9wg_process_fvf(D9WG_FVF_D3D7, fvf, &layout)) return FALSE;
    if (layout.position_transformed && (!screen || !device->render_states[D3DRENDERSTATE_CLIPPING])) return TRUE;
    if (!device->render_states[D3DRENDERSTATE_CLIPPING]) {
        status->status &= 0xff000000u;return TRUE;
    }
    if (vertex_count > 0xffffffffu/layout.stride || index_count > 0x7fffffffu) return FALSE;
    D9WGClipDrawSource source;ZeroMemory(&source, sizeof(source));
    source.vertices = vertices;source.length = vertex_count*layout.stride;source.stride = layout.stride;
    source.layout = &layout;source.vertex_count = vertex_count;source.count = indices ? index_count : vertex_count;
    source.indices = (const uint8_t *)indices;source.index_stride = 2;source.index_bytes = index_count*2u;
    source.status_screen = screen;
    source.viewport = (D9WGProcessViewport){(float)device->viewport.dwX,(float)device->viewport.dwY,
            (float)device->viewport.dwWidth,(float)device->viewport.dwHeight,device->viewport.dvMinZ,device->viewport.dvMaxZ};
    BOOL cacheable = layout.position_transformed && layout.position_type == 3 && layout.position == 0 &&
        vertex_count && vertex_count <= 65536u && (!indices || index_count);
    D9WGScreenClipCache *cache = &device->screen_clip_cache;
    if (cacheable) {
        /* A cache hit must still reject new, invalid indices. Unreferenced
         * vertices remain part of the exact position comparison. */
        if (indices) for (uint32_t i = 0; i < index_count; ++i)
            if (indices[i] >= vertex_count) return FALSE;
        if (d9wg_screen_clip_matches(cache, vertices, layout.stride, vertex_count, &source.viewport)) {
            status->status = (status->status & 0xff000000u) |
                ((status->status & 0xfffu) | cache->status.clip_union) |
                (((status->status >> 12 & 0xfffu) & cache->status.clip_intersection) << 12);
            return TRUE;
        }
    }
    D9WGClipStatus combined = {0, 0xffffffffu};
    BOOL result = d9wg_vertex_windows_clip_status(&source, device->render_states,
            &device->transforms[D3DTRANSFORMSTATE_WORLD], 4, 2,
            &device->transforms[D3DTRANSFORMSTATE_VIEW], &device->transforms[D3DTRANSFORMSTATE_PROJECTION],
            device->clip_planes, &combined) == 0;
    if (result) {
        status->status = (status->status & 0xff000000u) |
            ((status->status & 0xfffu) | combined.clip_union) |
            (((status->status >> 12 & 0xfffu) & combined.clip_intersection) << 12);
        if (cacheable) {
            uint32_t bytes = vertex_count*16u;
            if (cache->capacity < bytes) {
                uint8_t *replacement = HeapAlloc(GetProcessHeap(), 0, bytes);
                if (replacement) {
                    heap_free(cache->positions);cache->positions = replacement;
                    cache->capacity = bytes;cache->valid = 0;
                }
            }
            d9wg_screen_clip_store(cache, vertices, layout.stride, vertex_count, &source.viewport, &combined);
        }
    }
    return result;
}

static BOOL d3d7_draw_clip_status(D3D7Device *device, DWORD fvf,
        const void *vertices, uint32_t vertex_count, const WORD *indices, uint32_t index_count,
        BOOL screen, D9WGClipLegacyStatus *status)
{
    /* The position snapshot is mutable device state; concurrent draws must
     * not replace or read its allocation while another draw updates it. */
    EnterCriticalSection(&g_transport_lock);
    BOOL result = d3d7_draw_clip_status_locked(device, fvf, vertices, vertex_count,
            indices, index_count, screen, status);
    LeaveCriticalSection(&g_transport_lock);
    return result;
}

static BOOL d3d7_emit_draw_up_raw(D3D7Device *device,
        D3DPRIMITIVETYPE primitive_type, DWORD fvf, const void *vertices,
        DWORD vertex_count)
{
    D9WGDrawPrimitiveUP command;
    UINT primitive_count;
    UINT stride;
    uint8_t *payload;
    uint8_t *blob;
    BOOL result;

    if (!vertices || !d3d7_primitive_counts(primitive_type, vertex_count,
            &primitive_count)) return FALSE;
    D9WGClipLegacyStatus next_status;
    EnterCriticalSection(&g_transport_lock);
    next_status = device->clip_status;
    if (!d3d7_list_inside_viewport(device, fvf, vertices, vertex_count, &next_status) &&
            !d3d7_draw_clip_status_locked(device, fvf, vertices, vertex_count,
                    NULL, 0, TRUE, &next_status)) {
        LeaveCriticalSection(&g_transport_lock);
        return FALSE;
    }
    BOOL complete_list = primitive_type == D3DPT_TRIANGLELIST &&
            vertex_count == 3u * primitive_count;
    if (complete_list && d3d7_append_triangle_list(device, fvf, vertices,
            vertex_count, primitive_count)) {
        result = TRUE;
        goto done;
    }
    result = d3d7_emit_fvf(device, fvf, &stride);
    if (!result) goto done;
    ZeroMemory(&command, sizeof(command));
    result = d3d7_multiply_u32(vertex_count, stride, &command.vertex_bytes);
    if (!result) goto done;
    command.device_handle = device->wire_handle;
    command.primitive_type = primitive_type;
    command.primitive_count = primitive_count;
    command.stride = stride;
    command.vertex_count = vertex_count;
    result = reserve_command_locked(D9WG_OP_DRAW_PRIMITIVE_UP,
            sizeof(command), command.vertex_bytes, &payload, &blob);
    if (result) {
        command.vertex_data_offset = (uint32_t)(blob - batch_base());
        CopyMemory(payload, &command, sizeof(command));
        CopyMemory(blob, vertices, command.vertex_bytes);
        device->list_stride = complete_list ? stride : 0;
        device->list_offset = (uint32_t)(payload - batch_base() - sizeof(D9WGCommandHeader));
        device->list_sequence = g_sequence;
        device->list_generation = g_transport_generation;
        device->list_fvf = fvf;
    }
done:
    if (result) {
        device->clip_status = next_status;
        d3d7_mark_draw_surfaces_dirty(device);
    }
    LeaveCriticalSection(&g_transport_lock);
    return result;
}

static BOOL d3d7_emit_draw_indexed_up_raw(D3D7Device *device,
        D3DPRIMITIVETYPE primitive_type, DWORD fvf, const void *vertices,
        DWORD vertex_count, const WORD *indices, DWORD index_count)
{
    D9WGDrawIndexedPrimitiveUP command;
    UINT primitive_count;
    UINT stride;
    UINT extra_bytes;
    UINT first_vertex, last_vertex;
    uint8_t *payload;
    uint8_t *blob;
    BOOL result;

    if (!vertices || !indices || !vertex_count ||
            !d3d7_primitive_counts(primitive_type, index_count,
                    &primitive_count) ||
            !d3d7_emit_fvf(device, fvf, &stride))
        return FALSE;
    ZeroMemory(&command, sizeof(command));
    if (!d3d7_multiply_u32(index_count, sizeof(WORD), &command.index_bytes) ||
            !d3d7_multiply_u32(vertex_count, stride, &command.vertex_bytes) ||
            command.index_bytes > 0xffffffffu - command.vertex_bytes)
        return FALSE;
    first_vertex = last_vertex = indices[0];
    for (UINT i = 0; i < index_count; ++i) {
        UINT index = indices[i];
        if (index >= vertex_count) return FALSE;
        if (index < first_vertex) first_vertex = index;
        if (index > last_vertex) last_vertex = index;
    }
    /* Rasterization consumes only indexed vertices. ClipStatus below still
     * processes the complete caller-declared range, including unused data. */
    command.vertex_bytes = (last_vertex - first_vertex + 1u)*stride;
    extra_bytes = command.index_bytes + command.vertex_bytes;
    command.device_handle = device->wire_handle;
    command.primitive_type = primitive_type;
    command.vertex_count = last_vertex - first_vertex + 1u;
    command.primitive_count = primitive_count;
    command.index_format = 101u; /* D3DFMT_INDEX16 */
    command.stride = stride;
    command.index_count = index_count;
    D9WGClipLegacyStatus next_status = device->clip_status;
    if (!d3d7_draw_clip_status(device, fvf, vertices, vertex_count, indices, index_count, TRUE, &next_status)) return FALSE;
    EnterCriticalSection(&g_transport_lock);
    result = reserve_command_locked(D9WG_OP_DRAW_INDEXED_PRIMITIVE_UP,
            sizeof(command), extra_bytes, &payload, &blob);
    if (result) {
        command.index_data_offset = (uint32_t)(blob - batch_base());
        command.vertex_data_offset = command.index_data_offset +
                command.index_bytes;
        CopyMemory(payload, &command, sizeof(command));
        if (!first_vertex) CopyMemory(blob, indices, command.index_bytes);
        else for (UINT i = 0; i < index_count; ++i) {
            WORD relative = (WORD)(indices[i] - first_vertex);
            CopyMemory(blob + i*sizeof(WORD), &relative, sizeof(relative));
        }
        CopyMemory(blob + command.index_bytes, (const BYTE *)vertices + first_vertex*stride, command.vertex_bytes);
    }
    LeaveCriticalSection(&g_transport_lock);
    if (result) device->clip_status = next_status;
    if (result) d3d7_mark_draw_surfaces_dirty(device);
    return result;
}

static BOOL d3d7_emit_draw_up(D3D7Device *device,
        D3DPRIMITIVETYPE primitive_type, DWORD fvf, const void *vertices,
        DWORD vertex_count)
{
    D3DPRIMITIVETYPE prepared_type = primitive_type;
    BYTE *prepared = NULL;
    DWORD prepared_count = 0;
    D3D7WrapSamplerOverride sampler_override;
    int status = d3d7_prepare_wrapped_primitives(device, primitive_type, fvf,
            vertices, vertex_count, NULL, vertex_count, &prepared_type,
            &prepared, &prepared_count);
    BOOL result, restored;
    if (status == D3D7_WRAP_PREPARE_ERROR) return FALSE;
    if (status == D3D7_WRAP_PREPARE_NONE)
        return d3d7_emit_draw_up_raw(device, primitive_type, fvf, vertices,
                vertex_count);
    if (!d3d7_begin_wrap_sampler_override(device, &sampler_override)) {
        d3d7_end_wrap_sampler_override(device, &sampler_override);
        heap_free(prepared);
        return FALSE;
    }
    result = d3d7_emit_draw_up_raw(device, prepared_type, fvf, prepared,
            prepared_count);
    restored = d3d7_end_wrap_sampler_override(device, &sampler_override);
    heap_free(prepared);
    return result && restored;
}

static BOOL d3d7_emit_draw_indexed_up(D3D7Device *device,
        D3DPRIMITIVETYPE primitive_type, DWORD fvf, const void *vertices,
        DWORD vertex_count, const WORD *indices, DWORD index_count)
{
    D3DPRIMITIVETYPE prepared_type = primitive_type;
    BYTE *prepared = NULL;
    DWORD prepared_count = 0;
    D3D7WrapSamplerOverride sampler_override;
    int status = d3d7_prepare_wrapped_primitives(device, primitive_type, fvf,
            vertices, vertex_count, indices, index_count, &prepared_type,
            &prepared, &prepared_count);
    BOOL result, restored;
    if (status == D3D7_WRAP_PREPARE_ERROR) return FALSE;
    if (status == D3D7_WRAP_PREPARE_NONE)
        return d3d7_emit_draw_indexed_up_raw(device, primitive_type, fvf,
                vertices, vertex_count, indices, index_count);
    if (!d3d7_begin_wrap_sampler_override(device, &sampler_override)) {
        d3d7_end_wrap_sampler_override(device, &sampler_override);
        heap_free(prepared);
        return FALSE;
    }
    result = d3d7_emit_draw_up_raw(device, prepared_type, fvf, prepared,
            prepared_count);
    restored = d3d7_end_wrap_sampler_override(device, &sampler_override);
    heap_free(prepared);
    return result && restored;
}

static void d3d7_identity_matrix(D3DMATRIX *matrix)
{
    ZeroMemory(matrix, sizeof(*matrix));
    matrix->_11 = matrix->_22 = 1.0f;
    matrix->_33 = matrix->_44 = 1.0f;
}

static void d3d7_multiply_matrix(const D3DMATRIX *left,
        const D3DMATRIX *right, D3DMATRIX *out)
{
    D3DMATRIX result;
    d9wg_multiply_matrix(left, right, &result);
    *out = result;
}

static void d3d7_fill_prim_caps(D3DPRIMCAPS *caps)
{
    ZeroMemory(caps, sizeof(*caps));
    caps->dwSize = sizeof(*caps);
    caps->dwMiscCaps = D3DPMISCCAPS_MASKZ | D3DPMISCCAPS_CULLNONE |
            D3DPMISCCAPS_CULLCW | D3DPMISCCAPS_CULLCCW;
    caps->dwRasterCaps = D3DPRASTERCAPS_ZTEST | D3DPRASTERCAPS_FOGVERTEX |
            D3DPRASTERCAPS_FOGTABLE | D3DPRASTERCAPS_MIPMAPLODBIAS |
            D3DPRASTERCAPS_ZBIAS | D3DPRASTERCAPS_FOGRANGE |
            D3DPRASTERCAPS_ANISOTROPY | D3DPRASTERCAPS_WFOG;
    caps->dwZCmpCaps = caps->dwAlphaCmpCaps = 0xffu;
    caps->dwSrcBlendCaps = caps->dwDestBlendCaps = 0x1fffu;
    caps->dwShadeCaps = D3DPSHADECAPS_COLORFLATRGB |
            D3DPSHADECAPS_COLORGOURAUDRGB |
            D3DPSHADECAPS_SPECULARGOURAUDRGB |
            D3DPSHADECAPS_ALPHAFLATBLEND |
            D3DPSHADECAPS_ALPHAGOURAUDBLEND | D3DPSHADECAPS_FOGGOURAUD;
    caps->dwTextureCaps = D3DPTEXTURECAPS_PERSPECTIVE |
            D3DPTEXTURECAPS_ALPHA | D3DPTEXTURECAPS_ALPHAPALETTE |
            D3DPTEXTURECAPS_TRANSPARENCY | D3DPTEXTURECAPS_PROJECTED |
            D3DPTEXTURECAPS_CUBEMAP | D3DPTEXTURECAPS_COLORKEYBLEND;
    caps->dwTextureFilterCaps = D3DPTFILTERCAPS_NEAREST |
            D3DPTFILTERCAPS_LINEAR | D3DPTFILTERCAPS_MIPNEAREST |
            D3DPTFILTERCAPS_MIPLINEAR |
            D3DPTFILTERCAPS_LINEARMIPNEAREST |
            D3DPTFILTERCAPS_LINEARMIPLINEAR |
            D3DPTFILTERCAPS_MINFPOINT |
            D3DPTFILTERCAPS_MINFLINEAR | D3DPTFILTERCAPS_MAGFPOINT |
            D3DPTFILTERCAPS_MAGFLINEAR | D3DPTFILTERCAPS_MINFANISOTROPIC |
            D3DPTFILTERCAPS_MAGFANISOTROPIC |
            D3DPTFILTERCAPS_MIPFPOINT | D3DPTFILTERCAPS_MIPFLINEAR;
    caps->dwTextureBlendCaps = D3DPTBLENDCAPS_DECAL |
            D3DPTBLENDCAPS_MODULATE | D3DPTBLENDCAPS_DECALALPHA |
            D3DPTBLENDCAPS_MODULATEALPHA | D3DPTBLENDCAPS_COPY |
            D3DPTBLENDCAPS_ADD;
    caps->dwTextureAddressCaps = D3DPTADDRESSCAPS_WRAP |
            D3DPTADDRESSCAPS_MIRROR | D3DPTADDRESSCAPS_CLAMP |
            D3DPTADDRESSCAPS_BORDER | D3DPTADDRESSCAPS_INDEPENDENTUV;
}

/*
 * `device` selects which of the three enumerated devices this describes.
 * The T&L HAL is the full set; the plain HAL is the same rasteriser without
 * hardware transform and lighting, which is how a D3D7 app asks for software
 * T&L; the RGB device is the software rasteriser. All three run on the same
 * backend here, so the difference is what is claimed, not what is done -- but
 * claiming hardware T&L to an app that deliberately chose software T&L makes
 * its own reporting wrong, which for a benchmark is the whole point.
 */
static void d3d7_fill_caps_for(const GUID *device, D3DDEVICEDESC7 *caps)
{
    ZeroMemory(caps, sizeof(*caps));
    caps->dwDevCaps = D3DDEVCAPS_HWRASTERIZATION |
            D3DDEVCAPS_HWTRANSFORMANDLIGHT | D3DDEVCAPS_DRAWPRIMTLVERTEX |
            D3DDEVCAPS_TEXTURESYSTEMMEMORY | D3DDEVCAPS_TEXTUREVIDEOMEMORY |
            D3DDEVCAPS_TLVERTEXSYSTEMMEMORY | D3DDEVCAPS_TLVERTEXVIDEOMEMORY |
            D3DDEVCAPS_CANRENDERAFTERFLIP | D3DDEVCAPS_DRAWPRIMITIVES2 |
            D3DDEVCAPS_DRAWPRIMITIVES2EX;
    d3d7_fill_prim_caps(&caps->dpcLineCaps);
    d3d7_fill_prim_caps(&caps->dpcTriCaps);
    caps->dwDeviceRenderBitDepth = DDBD_16 | DDBD_24 | DDBD_32;
    caps->dwDeviceZBufferBitDepth = DDBD_16 | DDBD_24 | DDBD_32;
    caps->dwMinTextureWidth = caps->dwMinTextureHeight = 1u;
    caps->dwMaxTextureWidth = caps->dwMaxTextureHeight = 8192u;
    caps->dwMaxTextureRepeat = caps->dwMaxTextureAspectRatio = 8192u;
    caps->dwMaxAnisotropy = 16u;
    caps->dvGuardBandLeft = caps->dvGuardBandTop = -32768.0f;
    caps->dvGuardBandRight = caps->dvGuardBandBottom = 32768.0f;
    caps->dwStencilCaps = D3DSTENCILCAPS_KEEP | D3DSTENCILCAPS_ZERO |
            D3DSTENCILCAPS_REPLACE | D3DSTENCILCAPS_INCRSAT |
            D3DSTENCILCAPS_DECRSAT | D3DSTENCILCAPS_INVERT |
            D3DSTENCILCAPS_INCR | D3DSTENCILCAPS_DECR;
    caps->dwFVFCaps = 8u | D3DFVFCAPS_DONOTSTRIPELEMENTS;
    caps->dwTextureOpCaps = D3DTEXOPCAPS_DISABLE |
            D3DTEXOPCAPS_SELECTARG1 | D3DTEXOPCAPS_SELECTARG2 |
            D3DTEXOPCAPS_MODULATE | D3DTEXOPCAPS_MODULATE2X |
            D3DTEXOPCAPS_MODULATE4X | D3DTEXOPCAPS_ADD |
            D3DTEXOPCAPS_ADDSIGNED | D3DTEXOPCAPS_ADDSIGNED2X |
            D3DTEXOPCAPS_SUBTRACT | D3DTEXOPCAPS_ADDSMOOTH |
            D3DTEXOPCAPS_BLENDDIFFUSEALPHA |
            D3DTEXOPCAPS_BLENDTEXTUREALPHA |
            D3DTEXOPCAPS_BLENDFACTORALPHA |
            D3DTEXOPCAPS_BLENDTEXTUREALPHAPM |
            D3DTEXOPCAPS_BLENDCURRENTALPHA | D3DTEXOPCAPS_DOTPRODUCT3 |
            /* The WebGPU fixed-function cascade samples signed Du/Dv from
             * V8U8 and perturbs the following stage through BUMPENVMAT00..11.
             * Keep this promise in lockstep with the V8U8 format below. */
            D3DTEXOPCAPS_BUMPENVMAP |
            D3DTEXOPCAPS_BUMPENVMAPLUMINANCE;
    caps->wMaxTextureBlendStages = D3D7_MAX_TEXTURE_STAGES;
    caps->wMaxSimultaneousTextures = D3D7_MAX_TEXTURE_STAGES;
    caps->dwMaxActiveLights = D3D7_MAX_LIGHTS;
    caps->dvMaxVertexW = 1.0e10f;
    caps->deviceGUID = device ? *device : IID_IDirect3DTnLHalDevice;
    caps->wMaxUserClipPlanes = D3D7_MAX_CLIP_PLANES;
    caps->wMaxVertexBlendMatrices = 4u;
    caps->dwVertexProcessingCaps = D3DVTXPCAPS_TEXGEN |
            D3DVTXPCAPS_MATERIALSOURCE7 | D3DVTXPCAPS_VERTEXFOG |
            D3DVTXPCAPS_DIRECTIONALLIGHTS | D3DVTXPCAPS_POSITIONALLIGHTS |
            D3DVTXPCAPS_LOCALVIEWER;
    if (device && !guid_equal(device, &IID_IDirect3DTnLHalDevice))
        caps->dwDevCaps &= ~(DWORD)D3DDEVCAPS_HWTRANSFORMANDLIGHT;
    if (device && guid_equal(device, &IID_IDirect3DRGBDevice)) {
        caps->dwDevCaps &= ~(DWORD)(D3DDEVCAPS_HWRASTERIZATION |
            D3DDEVCAPS_DRAWPRIMITIVES2 | D3DDEVCAPS_DRAWPRIMITIVES2EX);
        caps->dvGuardBandLeft = caps->dvGuardBandTop = -4096.0f;
        caps->dvGuardBandRight = caps->dvGuardBandBottom = 4095.0f;
    }
}

static void d3d7_make_rgb_format(DDPIXELFORMAT *format, DWORD bits,
        DWORD red, DWORD green, DWORD blue, DWORD alpha)
{
    ZeroMemory(format, sizeof(*format));
    format->dwSize = sizeof(*format);
    format->dwFlags = DDPF_RGB | (alpha ? DDPF_ALPHAPIXELS : 0u);
    format->dwRGBBitCount = bits;
    format->dwRBitMask = red;
    format->dwGBitMask = green;
    format->dwBBitMask = blue;
    format->dwRGBAlphaBitMask = alpha;
}

static HRESULT d3d7_enum_texture_formats(LPD3DENUMPIXELFORMATSCALLBACK callback,
        void *context, BOOL depth_only)
{
    DDPIXELFORMAT format;
    UINT index;
    static const struct {
        DWORD bits, red, green, blue, alpha;
    } colors[] = {
        { 16u, 0xf800u, 0x07e0u, 0x001fu, 0u },
        { 16u, 0x7c00u, 0x03e0u, 0x001fu, 0u },
        { 16u, 0x7c00u, 0x03e0u, 0x001fu, 0x8000u },
        { 16u, 0x0f00u, 0x00f0u, 0x000fu, 0xf000u },
        { 24u, 0xff0000u, 0x00ff00u, 0x0000ffu, 0u },
        { 32u, 0xff0000u, 0x00ff00u, 0x0000ffu, 0u },
        { 32u, 0xff0000u, 0x00ff00u, 0x0000ffu, 0xff000000u },
    };

    if (!callback) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (depth_only) {
        /*
         * The bit masks are not decoration. A depth format is identified by
         * where its bits sit, not only by how many there are, and an app that
         * validates what it is offered -- 3DMark 2000 does -- rejects a
         * format whose mask is zero, keeps the zeroed DDPIXELFORMAT it
         * started with, and hands that back to CreateSurface. What arrives
         * then is DDPF_ZBUFFER with a bit depth of zero, refused as an
         * invalid pixel format, and the app reports that it "could not
         * initialize your 3D Accelerator" -- with no sign that the real
         * mistake was three fields earlier, in the enumeration.
         */
        static const struct {
            DWORD depth, stencil, z_mask, stencil_mask;
        } depths[] = {
            { 16u, 0u, 0x0000ffffu, 0u },
            { 24u, 0u, 0x00ffffffu, 0u },
            { 24u, 8u, 0xffffff00u, 0x000000ffu },
            { 32u, 0u, 0xffffffffu, 0u },
        };
        for (index = 0; index < sizeof(depths) / sizeof(depths[0]); ++index) {
            ZeroMemory(&format, sizeof(format));
            format.dwSize = sizeof(format);
            format.dwFlags = DDPF_ZBUFFER |
                    (depths[index].stencil ? DDPF_STENCILBUFFER : 0u);
            format.dwZBufferBitDepth = depths[index].depth;
            format.dwStencilBitDepth = depths[index].stencil;
            format.dwZBitMask = depths[index].z_mask;
            format.dwStencilBitMask = depths[index].stencil_mask;
            if (callback(&format, context) == D3DENUMRET_CANCEL) break;
        }
        /* `index` is the count offered, or where the caller cancelled. */
        DDWG_TRACE("ZBUFFER FORMATS offered=%u first_depth=%lu", index,
                depths[0].depth);
        return D3D_OK;
    }
    for (index = 0; index < sizeof(colors) / sizeof(colors[0]); ++index) {
        d3d7_make_rgb_format(&format, colors[index].bits, colors[index].red,
                colors[index].green, colors[index].blue, colors[index].alpha);
        if (callback(&format, context) == D3DENUMRET_CANCEL) return D3D_OK;
    }
    ZeroMemory(&format, sizeof(format));
    format.dwSize = sizeof(format);
    format.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
    format.dwRGBBitCount = 8u;
    if (callback(&format, context) == D3DENUMRET_CANCEL) return D3D_OK;
    {
        /* V8U8 (format 60), plus the two luminance-bearing forms consumed by
         * BUMPENVMAPLUMINANCE. 3DMark 2000 creates the first exact entry for
         * its environment bump-mapping test. */
        static const struct {
            DWORD flags, bits, du, dv, luminance;
        } bumps[] = {
            { DDPF_BUMPDUDV, 16u, 0x000000ffu, 0x0000ff00u, 0u },
            { DDPF_BUMPDUDV | DDPF_BUMPLUMINANCE,
              16u, 0x0000001fu, 0x000003e0u, 0x0000fc00u },
            { DDPF_BUMPDUDV | DDPF_BUMPLUMINANCE,
              32u, 0x000000ffu, 0x0000ff00u, 0x00ff0000u },
        };
        for (index = 0; index < sizeof(bumps) / sizeof(bumps[0]); ++index) {
            ZeroMemory(&format, sizeof(format));
            format.dwSize = sizeof(format);
            format.dwFlags = bumps[index].flags;
            format.dwBumpBitCount = bumps[index].bits;
            format.dwBumpDuBitMask = bumps[index].du;
            format.dwBumpDvBitMask = bumps[index].dv;
            format.dwBumpLuminanceBitMask = bumps[index].luminance;
            if (callback(&format, context) == D3DENUMRET_CANCEL)
                return D3D_OK;
        }
    }
    {
        static const DWORD compressed[] = {
            DDWG_FMT_DXT1, DDWG_FMT_DXT2, DDWG_FMT_DXT3,
            DDWG_FMT_DXT4, DDWG_FMT_DXT5,
        };
        for (index = 0; index < sizeof(compressed) / sizeof(compressed[0]);
                ++index) {
            ZeroMemory(&format, sizeof(format));
            format.dwSize = sizeof(format);
            format.dwFlags = DDPF_FOURCC;
            format.dwFourCC = compressed[index];
            if (callback(&format, context) == D3DENUMRET_CANCEL) break;
        }
    }
    return D3D_OK;
}

/* ------------------------------------------------------------------ *
 * IDirect3D7 factory
 * ------------------------------------------------------------------ */

static HRESULT WINAPI d3d7_QueryInterface(IDirect3D7 *iface, REFIID iid,
        void **out)
{
    DDrawObject *object = d3d7_object_from_iface(iface);
    /* IDirect3D7 is another interface on the DirectDraw object. Delegating
     * preserves COM's symmetric QI set and canonical IUnknown identity. */
    return ddraw_QueryInterface((IDirectDraw7 *)&object->vtbl7, iid, out);
}

static ULONG WINAPI d3d7_AddRef(IDirect3D7 *iface)
{
    return ddraw_AddRef((IDirectDraw7 *)&d3d7_object_from_iface(iface)->vtbl7);
}

static ULONG WINAPI d3d7_Release(IDirect3D7 *iface)
{
    return ddraw_Release((IDirectDraw7 *)&d3d7_object_from_iface(iface)->vtbl7);
}

static HRESULT WINAPI d3d7_EnumDevices(IDirect3D7 *iface,
        LPD3DENUMDEVICESCALLBACK7 callback, void *context)
{
    /* Preserve the runtime's device order and logical class names. Games
     * inspect the capabilities to select hardware or software processing. */
    static const struct {
        const GUID *guid;
        const char *description;
        const char *name;
    } devices[] = {
        { &IID_IDirect3DRGBDevice, "v86 WebGPU RGB Emulation", "RGB Emulation" },
        { &IID_IDirect3DHALDevice, "v86 WebGPU HAL", "Direct3D HAL" },
        { &IID_IDirect3DTnLHalDevice, "v86 WebGPU T&L HAL", "Direct3D T&L HAL" },
    };
    D3DDEVICEDESC7 caps;
    UINT index;
    (void)iface;
    if (!callback) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    for (index = 0; index < sizeof(devices) / sizeof(devices[0]); ++index) {
        d3d7_fill_caps_for(devices[index].guid, &caps);
        /* D3DENUMRET_CANCEL is zero, so the return value cannot be ignored
         * the way it could when there was only ever one callback. */
        if (callback((char *)devices[index].description,
                (char *)devices[index].name, &caps, context)
                == D3DENUMRET_CANCEL)
            break;
    }
    return D3D_OK;
}

static void d3d7_device_init_state(D3D7Device *device)
{
    d9wg_clip_legacy_init(&device->clip_status);
    UINT index, stage;
    D9WGLegacyDeviceDefaults defaults =
        d9wg_legacy_device_defaults(device->creation_version);
    device->creation_version = defaults.version;
    device->legacy_texture_blending = defaults.legacy_texture_blending;
    device->render_states[D3DRENDERSTATE_COLORKEYENABLE] = defaults.color_key;
    device->render_states[D3DRENDERSTATE_SPECULARENABLE] = defaults.specular;
    device->render_states[D3DRENDERSTATE_NORMALIZENORMALS] = defaults.normalize_normals;
    for (index = 0; index < D3D7_MAX_TRANSFORMS; ++index)
        d3d7_identity_matrix(&device->transforms[index]);
    d3d7_identity_matrix(&device->legacy_projection);
    d3d7_identity_matrix(&device->legacy_clipspace);
    device->viewport.dwX = device->viewport.dwY = 0;
    device->viewport.dwWidth = device->render_target->width;
    device->viewport.dwHeight = device->render_target->height;
    device->viewport.dvMinZ = 0.0f;
    device->viewport.dvMaxZ = 1.0f;
    d9wg_object_defaults(7, &device->material, device->clip_planes, D3D7_MAX_CLIP_PLANES);
    device->render_states[D3DRENDERSTATE_ANTIALIAS] = D3DANTIALIAS_NONE;
    device->render_states[D3DRENDERSTATE_TEXTUREADDRESS] = D3DTADDRESS_WRAP;
    device->render_states[D3DRENDERSTATE_TEXTUREPERSPECTIVE] = TRUE;
    device->render_states[D3DRENDERSTATE_ZENABLE] =
            device->render_target->attached_depth ? D3DZB_TRUE : D3DZB_FALSE;
    device->render_states[D3DRENDERSTATE_FILLMODE] = D3DFILL_SOLID;
    device->render_states[D3DRENDERSTATE_ZWRITEENABLE] = TRUE;
    device->render_states[D3DRENDERSTATE_ZFUNC] = D3DCMP_LESSEQUAL;
    device->render_states[D3DRENDERSTATE_CULLMODE] = D3DCULL_CCW;
    device->render_states[D3DRENDERSTATE_SHADEMODE] = D3DSHADE_GOURAUD;
    device->render_states[D3DRENDERSTATE_LASTPIXEL] = TRUE;
    device->render_states[D3DRENDERSTATE_TEXTUREMAG] = D3D7FILTER_NEAREST;
    device->render_states[D3DRENDERSTATE_TEXTUREMIN] = D3D7FILTER_NEAREST;
    device->render_states[D3DRENDERSTATE_TEXTUREMAPBLEND] =
            defaults.texture_map_blend;
    device->render_states[D3DRENDERSTATE_ALPHAFUNC] = D3DCMP_ALWAYS;
    device->render_states[D3DRENDERSTATE_SRCBLEND] = D3DBLEND_ONE;
    device->render_states[D3DRENDERSTATE_DESTBLEND] = D3DBLEND_ZERO;
    device->render_states[D3DRENDERSTATE_TEXTUREFACTOR] = 0xffffffffu;
    device->render_states[D3DRENDERSTATE_FOGEND] = 0x3f800000u;
    device->render_states[D3DRENDERSTATE_FOGDENSITY] = 0x3f800000u;
    device->render_states[D3DRENDERSTATE_STENCILFAIL] = D3DSTENCILOP_KEEP;
    device->render_states[D3DRENDERSTATE_STENCILZFAIL] = D3DSTENCILOP_KEEP;
    device->render_states[D3DRENDERSTATE_STENCILPASS] = D3DSTENCILOP_KEEP;
    device->render_states[D3DRENDERSTATE_STENCILFUNC] = D3DCMP_ALWAYS;
    device->render_states[D3DRENDERSTATE_STENCILMASK] = 0xffffffffu;
    device->render_states[D3DRENDERSTATE_STENCILWRITEMASK] = 0xffffffffu;
    device->render_states[D3DRENDERSTATE_CLIPPING] = TRUE;
    device->render_states[D3DRENDERSTATE_LIGHTING] = TRUE;
    device->render_states[D3DRENDERSTATE_COLORVERTEX] = TRUE;
    device->render_states[D3DRENDERSTATE_LOCALVIEWER] = TRUE;
    device->render_states[D3DRENDERSTATE_DIFFUSEMATERIALSOURCE] = D3DMCS_COLOR1;
    device->render_states[D3DRENDERSTATE_SPECULARMATERIALSOURCE] = D3DMCS_COLOR2;
    device->render_states[D3DRENDERSTATE_AMBIENTMATERIALSOURCE] = D3DMCS_MATERIAL;
    device->render_states[D3DRENDERSTATE_EMISSIVEMATERIALSOURCE] = D3DMCS_MATERIAL;
    for (stage = 0; stage < D3D7_MAX_TEXTURE_STAGES; ++stage) {
        device->texture_stage_states[stage][D3DTSS_COLOROP] =
                stage ? D3DTOP_DISABLE : D3DTOP_MODULATE;
        device->texture_stage_states[stage][D3DTSS_COLORARG1] = D3DTA_TEXTURE;
        device->texture_stage_states[stage][D3DTSS_COLORARG2] = D3DTA_CURRENT;
        device->texture_stage_states[stage][D3DTSS_ALPHAOP] =
                stage ? D3DTOP_DISABLE : D3DTOP_SELECTARG1;
        device->texture_stage_states[stage][D3DTSS_ALPHAARG1] = D3DTA_TEXTURE;
        device->texture_stage_states[stage][D3DTSS_ALPHAARG2] = D3DTA_CURRENT;
        device->texture_stage_states[stage][D3DTSS_TEXCOORDINDEX] = stage;
        device->texture_stage_states[stage][D3DTSS_ADDRESS] = D3DTADDRESS_WRAP;
        device->texture_stage_states[stage][D3DTSS_ADDRESSU] = D3DTADDRESS_WRAP;
        device->texture_stage_states[stage][D3DTSS_ADDRESSV] = D3DTADDRESS_WRAP;
        device->texture_stage_states[stage][D3DTSS_MAGFILTER] = D3DTFG_POINT;
        device->texture_stage_states[stage][D3DTSS_MINFILTER] = D3DTFN_POINT;
        device->texture_stage_states[stage][D3DTSS_MIPFILTER] = D3DTFP_NONE;
        device->texture_stage_states[stage][D3DTSS_MAXANISOTROPY] = 1u;
    }
    device->next_state_block_handle = 1u;
    device->legacy_stats.dwSize = sizeof(device->legacy_stats);
}

/* Native D3D7 RGB measurements: 61 predefined states, four shared by
 * PIXEL/VERTEX, plus two queryable states omitted even by ALL. The legacy
 * interfaces use the broader DX2/3 state namespace below. */
static BOOL d3d7_render_state_is_vertex(DWORD state)
{
    switch (state) {
    case 9: case 22: case 28: case 29: case 34: case 35: case 36:
    case 37: case 38: case 48: case 136: case 137: case 138: case 139:
    case 140: case 141: case 142: case 143: case 145: case 146:
    case 147: case 148: case 151: case 152:
        return TRUE;
    default:
        return FALSE;
    }
}

static BOOL d3d7_render_state_is_pixel(DWORD state)
{
    switch (state) {
    case 2: case 4: case 7: case 8: case 9: case 10: case 14: case 15:
    case 16: case 19: case 20: case 23: case 24: case 25: case 26:
    case 27: case 33: case 36: case 37: case 38: case 40: case 41:
    case 47: case 52: case 53: case 54: case 55: case 56: case 57:
    case 58: case 59: case 60: case 128: case 129: case 130: case 131:
    case 132: case 133: case 134: case 135: case 144:
        return TRUE;
    default:
        return FALSE;
    }
}

static BOOL d3d7_render_state_valid(DWORD state)
{
    return d3d7_render_state_is_pixel(state) ||
            d3d7_render_state_is_vertex(state) || state == 30u || state == 50u;
}

static BOOL d3d_legacy_render_state_valid(DWORD state)
{
    return (state >= 1u && state <= 41u) ||
            (state >= 43u && state <= 60u) ||
            (state >= 64u && state <= 95u) ||
            (state >= 128u && state <= 148u) || state == 151u || state == 152u;
}

static BOOL d3d7_transform_state_valid(DWORD state)
{
    return (state >= D3DTRANSFORMSTATE_WORLD &&
            state <= D3DTRANSFORMSTATE_WORLD3) ||
            (state >= D3DTRANSFORMSTATE_TEXTURE0 &&
             state <= D3DTRANSFORMSTATE_TEXTURE7);
}

static BOOL d3d7_texture_stage_state_valid(DWORD state)
{
    return state >= D3DTSS_COLOROP &&
            state <= D3DTSS_TEXTURETRANSFORMFLAGS;
}

static void d3d7_state_block_mark_type(D3D7StateBlock *block,
        D3DSTATEBLOCKTYPE type)
{
    UINT state, stage;
    if (type == D3DSBT_ALL || type == D3DSBT_PIXELSTATE) {
        for (state = 0; state < D3D7_MAX_RENDER_STATES; ++state) {
            if (d3d7_render_state_is_pixel(state) ||
                    (type == D3DSBT_ALL && d3d7_render_state_is_vertex(state)))
                block->render_mask[state] = 1;
        }
        for (stage = 0; stage < D3D7_MAX_TEXTURE_STAGES; ++stage) {
            if (type == D3DSBT_ALL) block->texture_mask[stage] = 1;
            for (state = D3DTSS_COLOROP;
                    state <= D3DTSS_TEXTURETRANSFORMFLAGS; ++state)
                block->texture_stage_mask[stage][state] = 1;
        }
    }
    if (type == D3DSBT_ALL || type == D3DSBT_VERTEXSTATE) {
        for (state = 0; state < D3D7_MAX_RENDER_STATES; ++state) {
            if (d3d7_render_state_is_vertex(state) ||
                    (type == D3DSBT_ALL && d3d7_render_state_is_pixel(state)))
                block->render_mask[state] = 1;
        }
        for (stage = 0; stage < D3D7_MAX_TEXTURE_STAGES; ++stage) {
            block->texture_stage_mask[stage][D3DTSS_TEXCOORDINDEX] = 1;
            block->texture_stage_mask[stage][D3DTSS_TEXTURETRANSFORMFLAGS] = 1;
        }
        for (state = 0; state < D3D7_MAX_LIGHTS; ++state) {
            block->light_mask[state] = type == D3DSBT_ALL;
            block->light_enable_mask[state] = 1;
        }
        block->all_lights_scope = TRUE;

    }
    if (type == D3DSBT_ALL) {
        for (state = 0; state < D3D7_MAX_TRANSFORMS; ++state)
            if (d3d7_transform_state_valid(state)) block->transform_mask[state] = 1;
        for (state = 0; state < D3D7_MAX_CLIP_PLANES; ++state) block->clip_plane_mask[state] = 1;
        block->viewport_mask = block->material_mask = TRUE;
    }

}

static BOOL d3d7_state_block_capture(D3D7Device *device,
        D3D7StateBlock *block)
{
    UINT state, stage;
    for (state = 0; state < D3D7_MAX_RENDER_STATES; ++state) {
        if (block->render_mask[state])
            block->render_states[state] = device->render_states[state];
    }
    for (stage = 0; stage < D3D7_MAX_TEXTURE_STAGES; ++stage) {
        if (block->texture_mask[stage]) {
            DDSurface *old = block->textures[stage];
            DDSurface *surface = device->textures[stage];
            if (surface) surface_AddRef((IDirectDrawSurface7 *)&surface->vtbl7);
            block->textures[stage] = surface;
            if (old) surface_Release((IDirectDrawSurface7 *)&old->vtbl7);
        }
        for (state = 0; state < D3D7_MAX_TEXTURE_STAGE_STATES; ++state) {
            if (block->texture_stage_mask[stage][state])
                block->texture_stage_states[stage][state] =
                        device->texture_stage_states[stage][state];
        }
    }
    for (state = 0; state < D3D7_MAX_TRANSFORMS; ++state) {
        if (block->transform_mask[state])
            block->transforms[state] = device->transforms[state];
    }
    if (block->all_lights_scope) {
        for (D9WGLightState *entry = device->extra_lights; entry; entry = entry->next) {
            if (!entry->set) continue;
            D9WGLightState *saved = d9wg_light_get(&block->extra_lights, entry->index, TRUE);
            if (!saved) return FALSE;
            saved->light_mask = block->type == D3DSBT_ALL;saved->enable_mask = TRUE;
        }
    }
    for (state = 0; state < D3D7_MAX_LIGHTS; ++state) {
        if (block->all_lights_scope && !device->light_set[state]) block->light_mask[state] = block->light_enable_mask[state] = 0;
        if (block->light_mask[state]) {block->lights[state] = device->lights[state];block->light_set[state] = device->light_set[state];}
        if (block->light_enable_mask[state]) block->light_enabled[state] = device->light_enabled[state];
    }
    for (D9WGLightState *entry = block->extra_lights; entry; entry = entry->next) {
        D9WGLightState *current = d9wg_light_find(device->extra_lights, entry->index);
        if (entry->light_mask) {entry->set = current && current->set;if (entry->set) entry->light = current->light;}
        if (entry->enable_mask) entry->enabled = current ? current->enabled : FALSE;
    }
    block->all_lights_scope = FALSE;
    for (state = 0; state < D3D7_MAX_CLIP_PLANES; ++state) {
        if (block->clip_plane_mask[state])
            CopyMemory(block->clip_planes[state], device->clip_planes[state],
                    sizeof(block->clip_planes[state]));
    }
    if (block->viewport_mask) block->viewport = device->viewport;
    if (block->material_mask) block->material = device->material;
    return TRUE;
}

static void d3d7_state_block_destroy(D3D7StateBlock *block)
{
    UINT stage;
    if (!block) return;
    for (stage = 0; stage < D3D7_MAX_TEXTURE_STAGES; ++stage) {
        if (block->textures[stage])
            surface_Release((IDirectDrawSurface7 *)&block->textures[stage]->vtbl7);
    }
    d9wg_light_free(&block->extra_lights);
    heap_free(block);
}

static D3D7StateBlock *d3d7_find_state_block(D3D7Device *device,
        DWORD handle)
{
    D3D7StateBlock *block;
    for (block = device->state_blocks; block; block = block->next) {
        if (block->handle == handle) return block;
    }
    return NULL;
}

static BOOL d3d7_emit_render_target(D3D7Device *device)
{
    D9WGSetRenderTarget color;
    D9WGSetDepthStencilSurfaceLevel depth;
    DDSurface *target = device->render_target;

    if (device->render_target_invalid) return FALSE;
    device->render_target_pending = TRUE;
    if (target && !prepare_surface_for_host(target))
        return FALSE;
    if (target && target->attached_depth &&
            !ensure_surface_storage(target->attached_depth))
        return FALSE;
    ZeroMemory(&color, sizeof(color));
    color.device_handle = device->wire_handle;
    color.color_texture_handle = target ? target->handle : 0u;
    color.color_level = target ? surface_wire_mip_level(target) : 0u;
    color.color_face = target ? surface_wire_cube_face(target) : 0u;
    if (!emit_command(D9WG_OP_SET_RENDER_TARGET, &color, sizeof(color)))
        return FALSE;
    ZeroMemory(&depth, sizeof(depth));
    depth.device_handle = device->wire_handle;
    if (target && target->attached_depth) {
        depth.depth_texture_handle = target->attached_depth->handle;
        depth.depth_level = surface_wire_mip_level(target->attached_depth);
        depth.width = target->attached_depth->width;
        depth.height = target->attached_depth->height;
    }
    if (!emit_command(D9WG_OP_SET_DEPTH_STENCIL_SURFACE_LEVEL, &depth,
            sizeof(depth))) return FALSE;
    device->render_target_pending = FALSE;
    return TRUE;
}

static void d3d7_destroy_host_context(D3D7Device *device)
{
    if (device->wire_created) {
        D9WGDestroyResource destroy;
        ZeroMemory(&destroy, sizeof(destroy));
        destroy.resource_handle = device->wire_handle;
        destroy.resource_kind = 0;
        emit_command(D9WG_OP_DESTROY_RESOURCE, &destroy, sizeof(destroy));
    }
    device->wire_created = FALSE;
    device->wire_handle = 0;
}

static BOOL d3d7_create_host_context(D3D7Device *device)
{
    D9WGCreateDevice create;
    D9WGWindowState hidden;
    ZeroMemory(&create, sizeof(create));
    device->wire_handle = allocate_handle();
    create.device_handle = device->wire_handle;
    create.width = device->render_target->width;
    create.height = device->render_target->height;
    create.backbuffer_format = DDWG_FMT_X8R8G8B8;
    create.windowed = TRUE;
    if (device->creation_version < 7u)
        create.behavior_flags = D9WG_DEVICE_LEGACY_LIGHTING;
    if (!emit_command(D9WG_OP_CREATE_DEVICE, &create, sizeof(create))) return FALSE;
    device->wire_created = TRUE;
    ZeroMemory(&hidden, sizeof(hidden));
    hidden.device_handle = device->wire_handle;
    hidden.flags = D9WG_WINDOW_NO_SURFACE;
    return emit_command(D9WG_OP_WINDOW_STATE, &hidden, sizeof(hidden));
}

static HRESULT d3d7_validate_device_target(DDSurface *surface, REFCLSID clsid,
        UINT version)
{
    DWORD caps = surface->desc.ddsCaps.dwCaps;
    BOOL software = guid_equal(clsid, &IID_IDirect3DRGBDevice);
    if (!(caps & DDSCAPS_3DDEVICE) || (caps & DDSCAPS_ZBUFFER))
        return DDWG_TRACE_ERROR(DDERR_INVALIDCAPS);
    if (surface->indexed && !surface->palette)
        return DDWG_TRACE_ERROR(DDERR_NOPALETTEATTACHED);
    if (!software && !(caps & DDSCAPS_VIDEOMEMORY))
        return DDWG_TRACE_ERROR(D3DERR_SURFACENOTINVIDMEM);
    if (format_is_depth(surface->format) || format_is_yuv(surface->format) ||
            format_is_compressed(surface->format))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPIXELFORMAT);
    /* Legacy RGB devices can draw into palettised memory. D3D7 removed that
     * render-target format, even though P8 remains a valid texture format. */
    if (surface->indexed && (!software || version >= 7u))
        return software && !(caps & DDSCAPS_VIDEOMEMORY)
            ? E_FAIL : DDERR_INVALIDPIXELFORMAT;
    return D3D_OK;
}

static HRESULT d3d7_create_device_for_version(IDirect3D7 *iface, REFCLSID clsid,
        IDirectDrawSurface7 *surface_iface, IDirect3DDevice7 **out,
        UINT version)
{
    DDrawObject *owner = d3d7_object_from_iface(iface);
    DDSurface *surface;
    D3D7Device *device;
    HRESULT hr;

    if (!out) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    *out = NULL;
    /* Wine and existing games can pass an older surface view to Device7.
     * Accept only our known vtables before resolving the interface offset. */
    if (!surface_iface || !clsid ||
            ((const void *)surface_iface->lpVtbl != &g_surface_vtbl &&
             (const void *)surface_iface->lpVtbl != &g_surface_vtbl1 &&
             (const void *)surface_iface->lpVtbl != &g_surface_vtbl2 &&
             (const void *)surface_iface->lpVtbl != &g_surface_vtbl3 &&
             (const void *)surface_iface->lpVtbl != &g_surface_vtbl4))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (!guid_equal(clsid, &IID_IDirect3DHALDevice) &&
            !guid_equal(clsid, &IID_IDirect3DTnLHalDevice) &&
            !guid_equal(clsid, &IID_IDirect3DRGBDevice))
        return DDWG_TRACE_ERROR(D3DERR_INVALID_DEVICE);
    surface = surface_from_any(surface_iface, NULL);
    if (!surface || surface->owner != owner)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    hr = d3d7_validate_device_target(surface, clsid, version);
    if (FAILED(hr)) return DDWG_TRACE_ERROR(hr);
    if (!ensure_device(owner)) return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    device = (D3D7Device *)heap_alloc_zero(sizeof(*device));
    if (!device) return DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY);
    device->vtbl = &g_d3d7_device_vtbl;
    device->device3_vtbl = &g_d3d3_device_vtbl;
    device->device2_vtbl = &g_d3d2_device_vtbl;
    device->device1_vtbl = &g_d3d1_device_vtbl;
    device->ref = 1;
    device->owner = owner;
    device->render_target = surface;
    device->device_guid = *clsid;
    device->creation_version = version;
    ddraw_AddRef((IDirectDraw7 *)&owner->vtbl7);
    surface_AddRef((IDirectDrawSurface7 *)&surface->vtbl7);
    d3d7_device_init_state(device);
    if (!d3d7_create_host_context(device) || !d3d7_emit_render_target(device) ||
            !d3d7_sync_initial_state(device)) {
        d3d7_destroy_host_context(device);
        surface_Release((IDirectDrawSurface7 *)&surface->vtbl7);
        ddraw_Release((IDirectDraw7 *)&owner->vtbl7);
        heap_free(device);
        return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    }
    device->next_in_owner = owner->d3d7_device;
    owner->d3d7_device = device;
    *out = (IDirect3DDevice7 *)device;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_CreateDevice(IDirect3D7 *iface, REFCLSID clsid,
        IDirectDrawSurface7 *surface_iface, IDirect3DDevice7 **out)
{
    return d3d7_create_device_for_version(iface, clsid, surface_iface, out, 7u);
}

static HRESULT d3d7_CreateVertexBufferForVersion(IDirect3D7 *iface,
        D3DVERTEXBUFFERDESC *description, IDirect3DVertexBuffer7 **out,
        DWORD flags, unsigned version)
{
    DDrawObject *owner = d3d7_object_from_iface(iface);
    D3D7VertexBuffer *buffer;
    D3D7FVFLayout layout;
    D9WGVertexElement elements[D3D7_MAX_VERTEX_ELEMENTS];
    D9WGCreateBuffer create;
    UINT count = 0;
    UINT byte_count;

    (void)flags;
    if (!out) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    *out = NULL;
    if (!description || description->dwSize != sizeof(*description) ||
            !description->dwNumVertices ||
            !d3d7_decode_fvf(description->dwFVF, &layout, elements, &count))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (!d3d7_multiply_u32(description->dwNumVertices, layout.stride,
            &byte_count))
        return DDWG_TRACE_ERROR(D3DERR_TOOMANYVERTICES);
    buffer = (D3D7VertexBuffer *)heap_alloc_zero(sizeof(*buffer));
    if (!buffer) return DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY);
    buffer->byte_count = byte_count;
    buffer->shadow = (BYTE *)heap_alloc_zero(buffer->byte_count);
    if (!buffer->shadow) { heap_free(buffer); return DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY); }
    buffer->vtbl = &g_d3d7_vb_vtbl;
    buffer->legacy_vtbl = &g_d3d_vb_vtbl;
    buffer->ref = 1;
    buffer->owner = owner;
    buffer->creation_version = version;
    buffer->owner_public_ref = version == DD_VERSION_7;
    buffer->handle = allocate_handle();
    buffer->desc = *description;
    buffer->stride = layout.stride;
    ddraw_child_attach(owner, buffer->owner_public_ref);
    if (!ensure_device(owner)) {
        ddraw_child_detach(owner, buffer->owner_public_ref);
        heap_free(buffer->shadow);
        heap_free(buffer);
        return DDWG_TRACE_ERROR(D3DERR_VBUF_CREATE_FAILED);
    }
    ZeroMemory(&create, sizeof(create));
    create.device_handle = owner->device_handle;
    create.resource_handle = buffer->handle;
    create.resource_kind = D9WG_RESOURCE_BUFFER_VERTEX;
    create.byte_count = buffer->byte_count;
    create.fvf = ddraw_fvf_to_d3d9(description->dwFVF);
    create.pool = (description->dwCaps & D3DVBCAPS_SYSTEMMEMORY)
            ? DDWG_POOL_SYSTEMMEM : DDWG_POOL_DEFAULT;
    if (!emit_command(D9WG_OP_CREATE_BUFFER, &create, sizeof(create))) {
        ddraw_child_detach(owner, buffer->owner_public_ref);
        heap_free(buffer->shadow);
        heap_free(buffer);
        return DDWG_TRACE_ERROR(D3DERR_VBUF_CREATE_FAILED);
    }
    *out = (IDirect3DVertexBuffer7 *)buffer;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_CreateVertexBuffer(IDirect3D7 *iface,
        D3DVERTEXBUFFERDESC *description, IDirect3DVertexBuffer7 **out,
        DWORD flags)
{
    return d3d7_CreateVertexBufferForVersion(iface, description, out, flags,
            DD_VERSION_7);
}

static HRESULT WINAPI d3d7_EnumZBufferFormats(IDirect3D7 *iface,
        REFCLSID device_iid, LPD3DENUMPIXELFORMATSCALLBACK callback,
        void *context)
{
    (void)iface;
    /* Traced on the way in, not only when it fails: an app that never gets a
     * depth format here falls back to building one itself, and the format it
     * invents arrives at CreateSurface with a zero bit depth and no hint of
     * where it came from. Knowing which device GUID was asked about, and
     * whether this returned anything, is the difference between reading that
     * refusal and guessing at it. */
    DDWG_TRACE_CHECKPOINT("CALL d3d7_EnumZBufferFormats device_iid=%08lX "
            "callback=%08lX", device_iid ? device_iid->Data1 : 0u,
            (DWORD)(uintptr_t)callback);
    if (!device_iid || (!guid_equal(device_iid, &IID_IDirect3DHALDevice) &&
            !guid_equal(device_iid, &IID_IDirect3DTnLHalDevice) &&
            !guid_equal(device_iid, &IID_IDirect3DRGBDevice)))
        return DDWG_TRACE_ERROR(D3DERR_INVALID_DEVICE);
    return d3d7_enum_texture_formats(callback, context, TRUE);
}

static HRESULT WINAPI d3d7_EvictManagedTextures(IDirect3D7 *iface)
{
    (void)iface;
    /* All managed resources already have a canonical guest shadow. */
    return D3D_OK;
}

/* ------------------------------------------------------------------ *
 * IDirect3DDevice7 fixed-function state
 * ------------------------------------------------------------------ */

static HRESULT WINAPI d3d7_device_QueryInterface(IDirect3DDevice7 *iface,
        REFIID iid, void **out)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    if (!out) return DDWG_TRACE_ERROR(E_POINTER);
    *out = NULL;
    if (!iid) return DDWG_TRACE_ERROR(E_NOINTERFACE);
    if (iid_is_unknown(iid)) {
        if (device->creation_version == 7u) *out = &device->vtbl;
        else if (device->creation_version == 3u) *out = &device->device3_vtbl;
        else if (device->creation_version == 2u) *out = &device->device2_vtbl;
        else *out = &device->device1_vtbl;
    } else if (device->creation_version == 7u) {
        if (guid_equal(iid, &IID_IDirect3DDevice7)) *out = &device->vtbl;
    } else {
        if (device->creation_version >= 3u && guid_equal(iid, &IID_IDirect3DDevice3))
            *out = &device->device3_vtbl;
        else if (device->creation_version >= 2u && guid_equal(iid, &IID_IDirect3DDevice2))
            *out = &device->device2_vtbl;
        else if (guid_equal(iid, &IID_IDirect3DDevice))
            *out = &device->device1_vtbl;
    }
    if (!*out) return DDWG_TRACE_ERROR(E_NOINTERFACE);
    IDirect3DDevice7_AddRef(iface);
    return S_OK;
}

static ULONG WINAPI d3d7_device_AddRef(IDirect3DDevice7 *iface)
{
    return (ULONG)InterlockedIncrement(&d3d7_device_from_iface(iface)->ref);
}

static void d3d7_release_target(DDSurface *surface, BOOL legacy_failed)
{
    if (!surface) return;
    /* Device2 installs an invalid-format target without taking a public
     * Surface1 reference, then consumes one on replacement/destruction. Retain
     * an implementation-view pin while it is installed, so the native
     * public-count quirk never leaves our internal pointer dangling. */
    if (legacy_failed && surface->public_refs[DD_VERSION_1] > 0)
        surface_public_release(surface, DD_VERSION_1);
    surface_Release((IDirectDrawSurface7 *)&surface->vtbl7);
}

static ULONG WINAPI d3d7_device_Release(IDirect3DDevice7 *iface)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    LONG remaining = InterlockedDecrement(&device->ref);
    if (remaining == 0) {
        DDrawObject *owner = device->owner;
        BOOL legacy_parent = device->creation_version == 1u;
        D3D7StateBlock *block;
        UINT stage;
        D3D7Device **link = &owner->d3d7_device;
        while (*link && *link != device) link = &(*link)->next_in_owner;
        if (*link) *link = device->next_in_owner;
        d3d7_destroy_host_context(device);
        for (stage = 0; stage < D3D7_MAX_TEXTURE_STAGES; ++stage) {
            if (device->textures[stage])
                surface_Release((IDirectDrawSurface7 *)
                        &device->textures[stage]->vtbl7);
        }
        d3d7_release_target(device->render_target, device->legacy_failed_rt);
        block = device->state_blocks;
        while (block) {
            D3D7StateBlock *next = block->next;
            d3d7_state_block_destroy(block);
            block = next;
        }
        d3d7_state_block_destroy(device->recording_state_block);
        d3d_legacy_device_cleanup(device);
        heap_free(device->screen_clip_cache.positions);
        d9wg_light_free(&device->extra_lights);
        heap_free(device);
        if (legacy_parent) ddraw_child_detach(owner, FALSE);
        else ddraw_Release((IDirectDraw7 *)&owner->vtbl7);
    }
    return (ULONG)(remaining < 0 ? 0 : remaining);
}

static HRESULT WINAPI d3d7_device_GetCaps(IDirect3DDevice7 *iface,
        D3DDEVICEDESC7 *caps)
{
    if (!caps) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    d3d7_fill_caps_for(&d3d7_device_from_iface(iface)->device_guid, caps);
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_EnumTextureFormats(
        IDirect3DDevice7 *iface, LPD3DENUMPIXELFORMATSCALLBACK callback,
        void *context)
{
    (void)iface;
    return d3d7_enum_texture_formats(callback, context, FALSE);
}

static HRESULT WINAPI d3d7_device_BeginScene(IDirect3DDevice7 *iface)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D9WGDeviceOnly command;
    if (device->in_scene) return DDWG_TRACE_ERROR(D3DERR_SCENE_IN_SCENE);
    device->in_scene = TRUE;
    command.device_handle = device->wire_handle;
    command.reserved = 0;
    if (!emit_command(D9WG_OP_BEGIN_SCENE, &command, sizeof(command))) {
        device->in_scene = FALSE;
        return DDWG_TRACE_ERROR(D3DERR_SCENE_BEGIN_FAILED);
    }
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_EndScene(IDirect3DDevice7 *iface)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D9WGDeviceOnly command;
    if (!device->in_scene) return DDWG_TRACE_ERROR(D3DERR_SCENE_NOT_IN_SCENE);
    device->in_scene = FALSE;
    command.device_handle = device->wire_handle;
    command.reserved = 0;
    return emit_command(D9WG_OP_END_SCENE, &command, sizeof(command))
            ? D3D_OK : D3DERR_SCENE_END_FAILED;
}

static HRESULT WINAPI d3d7_device_GetDirect3D(IDirect3DDevice7 *iface,
        IDirect3D7 **out)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    if (!out) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    *out = (IDirect3D7 *)&device->owner->d3d7_vtbl;
    d3d7_AddRef(*out);
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_SetRenderTarget(IDirect3DDevice7 *iface,
        IDirectDrawSurface7 *surface_iface, DWORD flags)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    DDSurface *surface;
    DDSurface *old;
    DWORD caps;
    BOOL invalid_format, old_invalid, old_failed;
    (void)flags;
    if (!surface_iface || surface_iface->lpVtbl != &g_surface_vtbl)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    surface = surface_from_any(surface_iface, NULL);
    if (!surface || surface->owner != device->owner)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    caps = surface->desc.ddsCaps.dwCaps;
    if (!(caps & DDSCAPS_3DDEVICE) || surface->indexed)
        return DDWG_TRACE_ERROR(DDERR_INVALIDCAPS);
    if (device->creation_version >= 7u && (caps & DDSCAPS_SYSTEMMEMORY))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    invalid_format = format_is_depth(surface->format) ||
        format_is_yuv(surface->format) || format_is_compressed(surface->format);
    if (surface == device->render_target) {
        if (invalid_format) return DDWG_TRACE_ERROR(DDERR_INVALIDPIXELFORMAT);
        if (device->render_target_pending && !d3d7_emit_render_target(device))
            return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
        return D3D_OK;
    }
    surface_AddRef((IDirectDrawSurface7 *)&surface->vtbl7);
    old = device->render_target;
    old_invalid = device->render_target_invalid;
    old_failed = device->legacy_failed_rt;
    device->render_target = surface;
    device->render_target_invalid = invalid_format;
    device->render_target_pending = TRUE;
    device->legacy_failed_rt = invalid_format && device->creation_version == 2u;
    /* Windows exposes the invalid-format target through GetRenderTarget even
     * though SetRenderTarget fails. It cannot become a GPU color attachment. */
    if (!invalid_format && !d3d7_emit_render_target(device)) {
        device->render_target = old;
        device->render_target_invalid = old_invalid;
        device->legacy_failed_rt = old_failed;
        /* A successful color command may precede the failed depth command.
         * Repair the old binding now; retain debt if the transport still fails.
         * Every subsequent Clear/draw retries that debt before emitting work. */
        if (!old_invalid) (void)d3d7_emit_render_target(device);
        surface_Release((IDirectDrawSurface7 *)&surface->vtbl7);
        return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    }
    d3d7_release_target(old, old_failed);
    return DDWG_TRACE_ERROR(invalid_format ? DDERR_INVALIDPIXELFORMAT : D3D_OK);
}

static HRESULT WINAPI d3d7_device_GetRenderTarget(IDirect3DDevice7 *iface,
        IDirectDrawSurface7 **out)
{
    DDSurface *surface = d3d7_device_from_iface(iface)->render_target;
    if (!out) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    *out = surface ? (IDirectDrawSurface7 *)&surface->vtbl7 : NULL;
    if (surface) surface_AddRef(*out);
    return DDWG_TRACE_ERROR(surface ? D3D_OK : DDERR_NOTFOUND);
}

static HRESULT d3d7_device_clear_bounds(IDirect3DDevice7 *iface,
        DWORD rect_count, D3DRECT *rects, DWORD flags, D3DCOLOR color,
        D3DVALUE depth_value, DWORD stencil, const D3DVIEWPORT7 *clear_viewport)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D9WGClear command;
    UINT rect_bytes, extra_bytes;
    uint8_t *payload;
    uint8_t *blob;
    BOOL result;
    if (!(flags & (D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER |
                    D3DCLEAR_STENCIL)) ||
            !d3d7_multiply_u32(rect_count, sizeof(*rects), &rect_bytes))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (device->render_target_invalid) return DDWG_TRACE_ERROR(DDERR_INVALIDPIXELFORMAT);
    if ((flags & D3DCLEAR_ZBUFFER) &&
            !device->render_target->attached_depth)
        return DDWG_TRACE_ERROR(D3DERR_ZBUFFER_NOTPRESENT);
    if ((flags & D3DCLEAR_STENCIL) &&
            (!device->render_target->attached_depth ||
             device->render_target->attached_depth->format != DDWG_FMT_D24S8))
        return DDWG_TRACE_ERROR(D3DERR_STENCILBUFFER_NOTPRESENT);
    /* The pointer selects rectangle mode. Keep the count overflow check
     * above: unlike D3D8/9, native D3D7 still rejects an oversized null list. */
    if (rects && !rect_count) return D3D_OK;
    if (!rects) rect_count = rect_bytes = 0;
    if (clear_viewport && rect_bytes > 0xffffffffu - sizeof(D9WGClearBounds))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    extra_bytes = rect_bytes + (clear_viewport ? sizeof(D9WGClearBounds) : 0u);
    if (device->render_target_pending && !d3d7_emit_render_target(device))
        return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    ZeroMemory(&command, sizeof(command));
    command.device_handle = device->wire_handle;
    command.clear_flags = flags;
    command.color = color;
    command.depth = depth_value;
    command.stencil = stencil;
    command.rect_count = rect_count;
    EnterCriticalSection(&g_transport_lock);
    result = clear_viewport
        ? reserve_command_with_flags_locked(D9WG_OP_CLEAR,
            D9WG_COMMAND_CLEAR_BOUNDS, sizeof(command), extra_bytes, &payload, &blob)
        : reserve_command_locked(D9WG_OP_CLEAR, sizeof(command), rect_bytes,
            &payload, &blob);
    if (result) {
        CopyMemory(payload, &command, sizeof(command));
        if (rect_bytes) CopyMemory(blob, rects, rect_bytes);
        if (clear_viewport) {
            D9WGClearBounds bounds = {clear_viewport->dwX, clear_viewport->dwY,
                clear_viewport->dwWidth, clear_viewport->dwHeight};
            CopyMemory(blob + rect_bytes, &bounds, sizeof(bounds));
        }
    }
    LeaveCriticalSection(&g_transport_lock);
    if (result && (flags & D3DCLEAR_TARGET))
    {
        device->render_target->memory->gpu_dirty = TRUE;
        surface_memory_changed(device->render_target->memory);
    }
    if (result && (flags & (D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL)))
    {
        device->render_target->attached_depth->memory->gpu_dirty = TRUE;
        surface_memory_changed(device->render_target->attached_depth->memory);
    }
    return DDWG_TRACE_ERROR(result ? D3D_OK : D3DERR_INITFAILED);
}

static HRESULT WINAPI d3d7_device_Clear(IDirect3DDevice7 *iface,
        DWORD rect_count, D3DRECT *rects, DWORD flags, D3DCOLOR color,
        D3DVALUE depth_value, DWORD stencil)
{
    return d3d7_device_clear_bounds(iface, rect_count, rects, flags, color,
            depth_value, stencil, NULL);
}

static HRESULT WINAPI d3d7_device_SetTransform(IDirect3DDevice7 *iface,
        D3DTRANSFORMSTATETYPE state, D3DMATRIX *matrix)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D9WGSetTransform command;
    if (!matrix || !d3d7_transform_state_valid(state))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (device->recording_state_block) {
        D3D7StateBlock *block = device->recording_state_block;
        block->transform_mask[state] = 1;block->transforms[state] = *matrix;
        return D3D_OK;
    }
    ZeroMemory(&command, sizeof(command));
    command.device_handle = device->wire_handle;
    command.state = ddraw_transform_state_to_d3d9(state);
    CopyMemory(command.matrix, matrix, sizeof(command.matrix));
    if (!emit_command(D9WG_OP_SET_TRANSFORM, &command, sizeof(command)))
        return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    device->transforms[state] = *matrix;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_GetTransform(IDirect3DDevice7 *iface,
        D3DTRANSFORMSTATETYPE state, D3DMATRIX *matrix)
{
    if (!matrix || !d3d7_transform_state_valid(state))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    *matrix = d3d7_device_from_iface(iface)->transforms[state];
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_SetViewport(IDirect3DDevice7 *iface,
        D3DVIEWPORT7 *viewport)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D9WGSetViewport command;
    D3DVIEWPORT7 effective;
    if (!viewport ||
            viewport->dwX > device->render_target->width ||
            viewport->dwY > device->render_target->height ||
            viewport->dwWidth > device->render_target->width - viewport->dwX ||
            viewport->dwHeight > device->render_target->height - viewport->dwY)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    effective = *viewport;
    if (effective.dvMaxZ < effective.dvMinZ + 0.001f)
        effective.dvMaxZ = effective.dvMinZ + 0.001f;
    if (device->recording_state_block) {
        D3D7StateBlock *block = device->recording_state_block;
        block->viewport_mask = TRUE;block->viewport = effective;
        return D3D_OK;
    }
    ZeroMemory(&command, sizeof(command));
    command.device_handle = device->wire_handle;
    command.x = viewport->dwX;
    command.y = viewport->dwY;
    command.width = viewport->dwWidth;
    command.height = viewport->dwHeight;
    command.min_z = effective.dvMinZ;
    command.max_z = effective.dvMaxZ;
    if (!emit_command(D9WG_OP_SET_VIEWPORT, &command, sizeof(command)))
        return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    device->viewport = effective;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_MultiplyTransform(IDirect3DDevice7 *iface,
        D3DTRANSFORMSTATETYPE state, D3DMATRIX *matrix)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D3DMATRIX result;
    if (!matrix || !d3d7_transform_state_valid(state))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    /* Multiply targets the primary state even while SetTransform records. */
    D3D7StateBlock *recording = device->recording_state_block;
    d3d7_multiply_matrix(matrix, &device->transforms[state], &result);
    device->recording_state_block = NULL;
    HRESULT hr = d3d7_device_SetTransform(iface, state, &result);
    device->recording_state_block = recording;
    return hr;
}

static HRESULT WINAPI d3d7_device_GetViewport(IDirect3DDevice7 *iface,
        D3DVIEWPORT7 *viewport)
{
    if (!viewport) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    *viewport = d3d7_device_from_iface(iface)->viewport;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_SetMaterial(IDirect3DDevice7 *iface,
        D3DMATERIAL7 *material)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D9WGSetMaterial command;
    if (!material) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (device->recording_state_block) {
        D3D7StateBlock *block = device->recording_state_block;
        block->material_mask = TRUE;block->material = *material;
        return D3D_OK;
    }
    ZeroMemory(&command, sizeof(command));
    command.device_handle = device->wire_handle;
    CopyMemory(command.diffuse, &material->diffuse, sizeof(command.diffuse));
    CopyMemory(command.ambient, &material->ambient, sizeof(command.ambient));
    CopyMemory(command.specular, &material->specular, sizeof(command.specular));
    CopyMemory(command.emissive, &material->emissive, sizeof(command.emissive));
    command.power = material->power;
    /* Pre-D3D7 zero shininess disables material specular lighting. Keep the
     * public material and prelit vertex colours unchanged. */
    if (device->creation_version < 7u && material->power == 0.0f)
        command.specular[0] = command.specular[1] = command.specular[2] = 0.0f;
    if (!emit_command(D9WG_OP_SET_MATERIAL, &command, sizeof(command)))
        return DDWG_TRACE_ERROR(D3DERR_MATERIAL_SETDATA_FAILED);
    device->material = *material;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_GetMaterial(IDirect3DDevice7 *iface,
        D3DMATERIAL7 *material)
{
    if (!material) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    *material = d3d7_device_from_iface(iface)->material;
    return D3D_OK;
}

static BOOL d3d7_emit_light(D3D7Device *device, DWORD index, const D3DLIGHT7 *light)
{
    D9WGSetLight command;
    ZeroMemory(&command, sizeof(command));
    command.device_handle = device->wire_handle;
    command.index = index;
    command.type = ddraw_light_type_to_d3d9(light->dltType);
    CopyMemory(command.diffuse, &light->dcvDiffuse, sizeof(command.diffuse));
    CopyMemory(command.specular, &light->dcvSpecular, sizeof(command.specular));
    CopyMemory(command.ambient, &light->dcvAmbient, sizeof(command.ambient));
    CopyMemory(command.position, &light->dvPosition, sizeof(command.position));
    CopyMemory(command.direction, &light->dvDirection, sizeof(command.direction));
    command.range = light->dvRange;
    command.falloff = light->dvFalloff;
    command.attenuation[0] = light->dvAttenuation0;
    command.attenuation[1] = light->dvAttenuation1;
    command.attenuation[2] = light->dvAttenuation2;
    command.theta = light->dvTheta;
    command.phi = light->dvPhi;
    return emit_command(D9WG_OP_SET_LIGHT, &command, sizeof(command));
}

static HRESULT WINAPI d3d7_device_SetLight(IDirect3DDevice7 *iface,
        DWORD index, D3DLIGHT7 *light)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D9WGLightState *entry;
    if (!light) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (light->dltType < D3DLIGHT_POINT || light->dltType > D3DLIGHT_GLSPOT)
        return DDWG_TRACE_ERROR(D3DERR_LIGHT_SET_FAILED);
    if (device->recording_state_block) {
        D3D7StateBlock *block = device->recording_state_block;
        if (index < D3D7_MAX_LIGHTS) {block->light_mask[index] = 1;block->lights[index] = *light;block->light_set[index] = TRUE;}
        else {
            entry = d9wg_light_get(&block->extra_lights, index, TRUE);
            if (!entry) return DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY);
            entry->light_mask = TRUE;entry->light = *light;entry->set = TRUE;
        }
        return D3D_OK;
    }
    entry = index < D3D7_MAX_LIGHTS ? NULL : d9wg_light_get(&device->extra_lights, index, TRUE);
    if (index >= D3D7_MAX_LIGHTS && !entry) return DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY);
    if (!d3d7_emit_light(device, index, light)) return DDWG_TRACE_ERROR(D3DERR_LIGHT_SET_FAILED);
    if (entry) {entry->light = *light;entry->set = TRUE;}
    else {device->lights[index] = *light;device->light_set[index] = TRUE;}
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_GetLight(IDirect3DDevice7 *iface,
        DWORD index, D3DLIGHT7 *light)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    if (!light) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (index < D3D7_MAX_LIGHTS) {
        if (!device->light_set[index]) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
        *light = device->lights[index];
    } else {
        D9WGLightState *entry = d9wg_light_find(device->extra_lights, index);
        if (!entry || !entry->set) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
        *light = entry->light;
    }
    return D3D_OK;
}

static BOOL d3d7_emit_sampler_state(D3D7Device *device, DWORD stage,
        DWORD state, DWORD value)
{
    D9WGSetSamplerState command;
    command.device_handle = device->wire_handle;
    command.sampler = stage;
    command.state = state;
    command.value = value;
    return emit_command(D9WG_OP_SET_SAMPLER_STATE, &command, sizeof(command));
}

static BOOL d3d7_emit_texture_stage_state(D3D7Device *device, DWORD stage,
        DWORD state, DWORD value)
{
    D9WGSetTextureStageState command;
    command.device_handle = device->wire_handle;
    command.stage = stage;
    command.state = state;
    command.value = value;
    return emit_command(D9WG_OP_SET_TEXTURE_STAGE_STATE, &command,
            sizeof(command));
}

/* Legacy HAL keeps the API texture reference even when its caps make it
 * unsampleable. Device7 instead exposes a null binding for that surface. */
static DDSurface *d3d7_sampled_texture(D3D7Device *device, DDSurface *surface)
{
    if (surface && !(surface->desc.ddsCaps.dwCaps & DDSCAPS_TEXTURE) &&
            !guid_equal(&device->device_guid, &IID_IDirect3DRGBDevice))
        return NULL;
    return surface;
}

static DWORD d3d7_legacy_texture_alpha_op(const DDSurface *texture)
{
    return d9wg_legacy_modulate_alpha_op(texture != NULL,
            texture && texture->desc.ddpfPixelFormat.dwRGBAlphaBitMask != 0);
}

static void d3d7_texture_map_blend_cascade(D3D7Device *device, DWORD value,
        DDrawBlendCascade *cascade)
{
    DDSurface *texture = device->textures[0];
    if (device->recording_state_block && device->recording_state_block->texture_mask[0])
        texture = device->recording_state_block->textures[0];
    ddraw_texture_map_blend_cascade(value, cascade);
    if (value == D3D7TBLEND_MODULATE)
        cascade->alpha_op = d3d7_legacy_texture_alpha_op(d3d7_sampled_texture(device, texture));
}

static BOOL d3d7_fixup_legacy_texture_alpha(D3D7Device *device)
{
    DWORD op;
    if (!device->legacy_texture_blending ||
            device->render_states[D3DRENDERSTATE_TEXTUREMAPBLEND] != D3D7TBLEND_MODULATE)
        return TRUE;
    op = d3d7_legacy_texture_alpha_op(d3d7_sampled_texture(device, device->textures[0]));
    if (op == device->texture_stage_states[0][D3DTSS_ALPHAOP])
        return TRUE;
    if (!d3d7_emit_texture_stage_state(device, 0, D3DTSS_ALPHAOP, op))
        return FALSE;
    device->texture_stage_states[0][D3DTSS_ALPHAOP] = op;
    return TRUE;
}

static BOOL d3d7_emit_render_state(D3D7Device *device, DWORD state,
        DWORD value)
{
    D9WGSetRenderState command;
    unsigned sampler_state;
    unsigned action = ddraw_render_state_action(state, &sampler_state);
    ZeroMemory(&command, sizeof(command));
    command.device_handle = device->wire_handle;

    if (action == DDRAW_STATE_SHADOW_ONLY) return TRUE;
    if (action == DDRAW_STATE_SAMPLER) {
        if (!d3d7_emit_sampler_state(device, 0, sampler_state, value))
            return FALSE;
        if (state == D3DRENDERSTATE_TEXTUREADDRESS)
            return d3d7_emit_sampler_state(device, 0, D3D9SAMP_ADDRESSV,
                    value);
        return TRUE;
    }
    if (action == DDRAW_STATE_PASS_THROUGH) {
        command.state = state;
        command.value = value;
        return emit_command(D9WG_OP_SET_RENDER_STATE, &command,
                sizeof(command));
    }

    switch (state) {
    case D3DRENDERSTATE_TEXTUREMAG: {
        unsigned base, mip;
        ddraw_filter_to_sampler(value, &base, &mip);
        return d3d7_emit_sampler_state(device, 0, D3D9SAMP_MAGFILTER, base);
    }
    case D3DRENDERSTATE_TEXTUREMIN: {
        unsigned base, mip;
        ddraw_filter_to_sampler(value, &base, &mip);
        return d3d7_emit_sampler_state(device, 0, D3D9SAMP_MINFILTER, base) &&
                d3d7_emit_sampler_state(device, 0, D3D9SAMP_MIPFILTER, mip);
    }
    case D3DRENDERSTATE_TEXTUREMAPBLEND: {
        DDrawBlendCascade cascade;
        d3d7_texture_map_blend_cascade(device, value, &cascade);
        if (!cascade.supported) return FALSE;
        device->texture_stage_states[0][D3DTSS_COLOROP] = cascade.color_op;
        device->texture_stage_states[0][D3DTSS_COLORARG1] = cascade.color_arg1;
        device->texture_stage_states[0][D3DTSS_COLORARG2] = cascade.color_arg2;
        device->texture_stage_states[0][D3DTSS_ALPHAOP] = cascade.alpha_op;
        device->texture_stage_states[0][D3DTSS_ALPHAARG1] = cascade.alpha_arg1;
        device->texture_stage_states[0][D3DTSS_ALPHAARG2] = cascade.alpha_arg2;
        return d3d7_emit_texture_stage_state(device, 0, D3DTSS_COLOROP,
                    cascade.color_op) &&
                d3d7_emit_texture_stage_state(device, 0, D3DTSS_COLORARG1,
                    cascade.color_arg1) &&
                d3d7_emit_texture_stage_state(device, 0, D3DTSS_COLORARG2,
                    cascade.color_arg2) &&
                d3d7_emit_texture_stage_state(device, 0, D3DTSS_ALPHAOP,
                    cascade.alpha_op) &&
                d3d7_emit_texture_stage_state(device, 0, D3DTSS_ALPHAARG1,
                    cascade.alpha_arg1) &&
                d3d7_emit_texture_stage_state(device, 0, D3DTSS_ALPHAARG2,
                    cascade.alpha_arg2);
    }
    case D3DRENDERSTATE_ZBIAS: {
        float bias = (float)(value > 16u ? 16u : value) *
                D3D8_ZBIAS_TO_DEPTHBIAS_STEP;
        command.state = D3D9RS_DEPTHBIAS;
        CopyMemory(&command.value, &bias, sizeof(command.value));
        return emit_command(D9WG_OP_SET_RENDER_STATE, &command,
                sizeof(command));
    }
    case D3DRENDERSTATE_WRAPU:
    case D3DRENDERSTATE_WRAPV:
        /* SetRenderState keeps the legacy aliases in D3DRS_WRAP0.  The draw
         * path consumes them while it has primitive-wide vertex access; do
         * not forward an unimplementable WRAP0 request to the host. */
        return TRUE;
    case D3DRENDERSTATE_ANTIALIAS:
        command.state = D3D9RS_MULTISAMPLEANTIALIAS;
        command.value = value != D3DANTIALIAS_NONE;
        return emit_command(D9WG_OP_SET_RENDER_STATE, &command,
                sizeof(command));
    case D3DRENDERSTATE_TEXTUREHANDLE:
        /* Texture handles belong to IDirect3DTexture2 and are handled by the
         * D3D3 adapter. Device7 binds surfaces directly through SetTexture. */
        return value == 0;
    case D3DRENDERSTATE_COLORKEYENABLE:
    case D3DRENDERSTATE_COLORKEYBLENDENABLE:
        /* These legacy values do not exist in D3D9, but the shared executor
         * deliberately keeps unknown render-state ids.  The fixed-function
         * pixel signature consumes 41/144 together with each bound
         * DirectDraw surface's SRCBLT key. */
        command.state = state;
        command.value = value;
        return emit_command(D9WG_OP_SET_RENDER_STATE, &command,
                sizeof(command));
    default:
        return TRUE;
    }
}

static HRESULT WINAPI d3d7_set_render_state(IDirect3DDevice7 *iface,
        D3DRENDERSTATETYPE state, DWORD value)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    DWORD previous;
    if (!d3d_legacy_render_state_valid(state)) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);

    if (state == D3DRENDERSTATE_TEXTUREHANDLE && value)
        return DDWG_TRACE_ERROR(D3DERR_UNSUPPORTEDTEXTUREFILTER);
    DDrawBlendCascade cascade = {0};
    if (state == D3DRENDERSTATE_TEXTUREMAPBLEND) {
        d3d7_texture_map_blend_cascade(device, value, &cascade);
        if (!cascade.supported) return DDWG_TRACE_ERROR(D3DERR_UNSUPPORTEDTEXTUREFILTER);
    }
    if (!device->recording_state_block && state == D3DRENDERSTATE_TEXTUREMAPBLEND &&
            device->render_states[state] == value)
        return D3D_OK;
    if (device->recording_state_block) {
        D3D7StateBlock *block = device->recording_state_block;
        block->render_mask[state] = 1;block->render_states[state] = value;
        if (state == D3DRENDERSTATE_WRAPU && block->render_mask[D3D9RS_WRAP0]) {
            if (value) block->render_states[D3D9RS_WRAP0] |= 1u;else block->render_states[D3D9RS_WRAP0] &= ~1u;
        } else if (state == D3DRENDERSTATE_WRAPV && block->render_mask[D3D9RS_WRAP0]) {
            if (value) block->render_states[D3D9RS_WRAP0] |= 2u;else block->render_states[D3D9RS_WRAP0] &= ~2u;
        } else if ((DWORD)state == D3D9RS_WRAP0) {
            if (block->render_mask[D3DRENDERSTATE_WRAPU]) block->render_states[D3DRENDERSTATE_WRAPU] = !!(value & 1u);
            if (block->render_mask[D3DRENDERSTATE_WRAPV]) block->render_states[D3DRENDERSTATE_WRAPV] = !!(value & 2u);
        }
        if (state == D3DRENDERSTATE_TEXTUREADDRESS || state == D3DRENDERSTATE_TEXTUREADDRESSU || state == D3DRENDERSTATE_TEXTUREADDRESSV) {
            UINT first = state == D3DRENDERSTATE_TEXTUREADDRESSV ? D3DTSS_ADDRESSV : D3DTSS_ADDRESSU;
            UINT last = state == D3DRENDERSTATE_TEXTUREADDRESS ? D3DTSS_ADDRESSV : first;
            for (UINT slot = first; slot <= last; ++slot) {block->texture_stage_mask[0][slot] = 1;block->texture_stage_states[0][slot] = value;}
            if (state == D3DRENDERSTATE_TEXTUREADDRESS) {block->texture_stage_mask[0][D3D7TSS_ADDRESS] = 1;block->texture_stage_states[0][D3D7TSS_ADDRESS] = value;}
        }
        if (state == D3DRENDERSTATE_TEXTUREMAPBLEND) {
            const UINT slots[6] = {D3DTSS_COLOROP,D3DTSS_COLORARG1,D3DTSS_COLORARG2,D3DTSS_ALPHAOP,D3DTSS_ALPHAARG1,D3DTSS_ALPHAARG2};
            const DWORD values[6] = {cascade.color_op,cascade.color_arg1,cascade.color_arg2,cascade.alpha_op,cascade.alpha_arg1,cascade.alpha_arg2};
            for (UINT slot = 0; slot < 6; ++slot) {block->texture_stage_mask[0][slots[slot]] = 1;block->texture_stage_states[0][slots[slot]] = values[slot];}
        }
        return D3D_OK;
    }

    /* D3DRENDERSTATE_WRAPU/V and D3DRS_WRAP0's U/V bits are aliases.  WRAP1
     * through WRAP7 name the other FVF coordinate sets.  None goes on the
     * wire: d3d7_prepare_wrapped_primitives implements them before each draw. */
    if (state == D3DRENDERSTATE_WRAPU ||
            state == D3DRENDERSTATE_WRAPV ||
            ((DWORD)state >= D3D9RS_WRAP0 &&
             (DWORD)state < D3D9RS_WRAP0 + D3D7_MAX_TEXTURE_STAGES)) {
        if (state == D3DRENDERSTATE_WRAPU) {
            device->render_states[state] = value;
            if (value) device->render_states[D3D9RS_WRAP0] |= 1u;
            else device->render_states[D3D9RS_WRAP0] &= ~1u;
        } else if (state == D3DRENDERSTATE_WRAPV) {
            device->render_states[state] = value;
            if (value) device->render_states[D3D9RS_WRAP0] |= 2u;
            else device->render_states[D3D9RS_WRAP0] &= ~2u;
        } else {
            device->render_states[state] = value;
            if ((DWORD)state == D3D9RS_WRAP0) {
                device->render_states[D3DRENDERSTATE_WRAPU] =
                        (value & 1u) != 0;
                device->render_states[D3DRENDERSTATE_WRAPV] =
                        (value & 2u) != 0;
            }
        }
        return D3D_OK;
    }

    previous = device->render_states[state];
    device->render_states[state] = value;
    if (!d3d7_emit_render_state(device, state, value)) {
        device->render_states[state] = previous;
        return DDWG_TRACE_ERROR(D3DERR_UNSUPPORTEDTEXTUREFILTER);
    }
    if (state == D3DRENDERSTATE_TEXTUREMAPBLEND)
        device->legacy_texture_blending = TRUE;
    /* The old render-state spellings address sampler 0 and are aliases of
     * D3DTSS_ADDRESS/U/V.  Keep one authoritative shadow for restoring a
     * sampler temporarily forced to repeat by wrapped interpolation. */
    if (state == D3DRENDERSTATE_TEXTUREADDRESS) {
        device->texture_stage_states[0][D3D7TSS_ADDRESS] = value;
        device->texture_stage_states[0][D3DTSS_ADDRESSU] = value;
        device->texture_stage_states[0][D3DTSS_ADDRESSV] = value;
    } else if (state == D3DRENDERSTATE_TEXTUREADDRESSU) {
        device->texture_stage_states[0][D3DTSS_ADDRESSU] = value;
    } else if (state == D3DRENDERSTATE_TEXTUREADDRESSV) {
        device->texture_stage_states[0][D3DTSS_ADDRESSV] = value;
    }
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_SetRenderState(IDirect3DDevice7 *iface,
        D3DRENDERSTATETYPE state, DWORD value)
{
    if (!d3d7_render_state_valid(state)) {
        D3D7Device *device = d3d7_device_from_iface(iface);
        /* The retail runtime caches a rejected legacy value outside Begin.
         * Repeating it succeeds without changing queryable/device state;
         * recording neither consults nor updates that redundant-call cache. */
        if (!device->recording_state_block && d3d_legacy_render_state_valid(state)) {
            if (device->rejected_render_set[state] && device->rejected_render_values[state] == value) return D3D_OK;
            device->rejected_render_set[state] = TRUE;
            device->rejected_render_values[state] = value;
        }
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    }
    return d3d7_set_render_state(iface, state, value);
}

static HRESULT WINAPI d3d7_device_GetRenderState(IDirect3DDevice7 *iface,
        D3DRENDERSTATETYPE state, DWORD *value)
{
    if (!value || !d3d7_render_state_valid(state))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    *value = d3d7_device_from_iface(iface)->render_states[state];
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_BeginStateBlock(IDirect3DDevice7 *iface)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    if (device->recording_state_block) return DDWG_TRACE_ERROR(D3DERR_INBEGINSTATEBLOCK);
    device->recording_state_block = (D3D7StateBlock *)
            heap_alloc_zero(sizeof(D3D7StateBlock));
    if (!device->recording_state_block) return DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY);
    device->recording_state_block->type = D3DSBT_ALL;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_EndStateBlock(IDirect3DDevice7 *iface,
        DWORD *handle)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D3D7StateBlock *block = device->recording_state_block;
    if (!handle) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (!block) return DDWG_TRACE_ERROR(D3DERR_NOTINBEGINSTATEBLOCK);
    device->recording_state_block = NULL;
    block->handle = device->next_state_block_handle++;
    if (!block->handle) block->handle = device->next_state_block_handle++;
    /* Recorded values and references are complete; End only publishes. */
    block->next = device->state_blocks;
    device->state_blocks = block;
    *handle = block->handle;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_PreLoad(IDirect3DDevice7 *iface,
        IDirectDrawSurface7 *surface_iface)
{
    DDSurface *surface;
    (void)iface;
    if (!surface_iface || surface_iface->lpVtbl != &g_surface_vtbl)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    surface = surface_from_any(surface_iface, NULL);
    if (surface->owner != d3d7_device_from_iface(iface)->owner)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (surface->lock_depth) return DDWG_TRACE_ERROR(DDERR_SURFACEBUSY);
    if (surface->memory->gpu_dirty) return D3D_OK;
    return DDWG_TRACE_ERROR(emit_surface_upload(surface, NULL)
            ? D3D_OK : D3DERR_INITFAILED);
}

/* Before D3D7, the vertex format and draw flags select lighting; the
 * LIGHTING render state itself is ignored by the public legacy interface. */
static HRESULT d3d7_prepare_legacy_draw(D3D7Device *device, DWORD fvf, DWORD flags)
{
    if (device->render_target_invalid) return DDWG_TRACE_ERROR(DDERR_INVALIDPIXELFORMAT);
    if (device->render_target_pending && !d3d7_emit_render_target(device))
        return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    if (device->creation_version >= 7u) return D3D_OK;
    return d3d7_device_SetRenderState((IDirect3DDevice7 *)device,
            D3DRENDERSTATE_LIGHTING,
            device->legacy_material && !!(fvf & D3DFVF_NORMAL) &&
                    !(flags & D3DDP_DONOTLIGHT));
}

/* Empty streams have no declaration to upload or vertices to classify.
 * Retain the runtime's format checks that precede this no-op: texture sizes
 * must name existing coordinate sets, and strided data cannot supply RHW. */
static HRESULT d3d7_empty_draw_result(DWORD fvf, BOOL strided)
{
    UINT texture_count = (fvf >> 8u) & 15u;
    DWORD texture_sizes = texture_count >= 8u ? 0xffffu :
        (1u << (2u * texture_count)) - 1u;
    if (texture_count > 8u || ((fvf >> 16u) & ~texture_sizes))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (strided && (fvf & 0x000eu) == 0x0004u)
        return DDWG_TRACE_ERROR(D3DERR_INVALIDVERTEXTYPE);
    return D3D_OK;
}

/* Empty draws still select the logical input declaration on native T&L.
 * NVIDIA93.71/D3DIM700: an empty indexed strided XYZ input followed by an
 * empty indexed VB bind returns E_FAIL while consuming that transition; the
 * next VB call succeeds. Cold VB, RGB/HAL and ordinary packed inputs succeed.
 * This records the binding transition, never a call count or GPU draw. */
static void d3d7_commit_draw_input(D3D7Device *device, UINT kind, DWORD fvf)
{
    device->draw_input_kind = kind;
    device->draw_input_fvf = fvf;
}

static HRESULT d3d7_empty_stream_input_result(D3D7Device *device, DWORD fvf,
        BOOL strided, BOOL indexed, DWORD vertex_count, DWORD index_count)
{
    HRESULT result = d3d7_empty_draw_result(fvf, strided);
    if (SUCCEEDED(result))
        d3d7_commit_draw_input(device, strided
                ? (indexed && !vertex_count && !index_count
                    ? D3D7_INPUT_EMPTY_INDEXED_STRIDED : D3D7_INPUT_STRIDED)
                : D3D7_INPUT_PACKED, fvf);
    return result;
}

static HRESULT d3d7_empty_vb_input_result(D3D7Device *device, DWORD fvf,
        BOOL indexed, DWORD vertex_count, DWORD index_count)
{
    BOOL deferred_tnl_binding = indexed && !vertex_count && !index_count &&
        device->creation_version >= 7u &&
        guid_equal(&device->device_guid, &IID_IDirect3DTnLHalDevice) &&
        device->draw_input_kind == D3D7_INPUT_EMPTY_INDEXED_STRIDED &&
        device->draw_input_fvf == fvf && (fvf & 0x000eu) != 0x0004u;
    d3d7_commit_draw_input(device, D3D7_INPUT_VERTEX_BUFFER, fvf);
    return DDWG_TRACE_ERROR(deferred_tnl_binding ? E_FAIL : D3D_OK);
}

static HRESULT WINAPI d3d7_device_DrawPrimitive(IDirect3DDevice7 *iface,
        D3DPRIMITIVETYPE primitive_type, DWORD fvf, void *vertices,
        DWORD vertex_count, DWORD flags)
{
    HRESULT prepare = d3d7_prepare_legacy_draw(d3d7_device_from_iface(iface), fvf, flags);
    if (FAILED(prepare)) return DDWG_TRACE_ERROR(prepare);
    if (!vertex_count) return d3d7_empty_stream_input_result(d3d7_device_from_iface(iface), fvf, FALSE, FALSE, vertex_count, 0u);
    BOOL emitted = d3d7_emit_draw_up(d3d7_device_from_iface(iface), primitive_type,
            fvf, vertices, vertex_count) ;
    if (emitted) d3d7_commit_draw_input(d3d7_device_from_iface(iface), D3D7_INPUT_PACKED, fvf);
    return emitted ? D3D_OK : D3DERR_INVALIDVERTEXFORMAT;
}

static HRESULT WINAPI d3d7_device_DrawIndexedPrimitive(
        IDirect3DDevice7 *iface, D3DPRIMITIVETYPE primitive_type, DWORD fvf,
        void *vertices, DWORD vertex_count, WORD *indices, DWORD index_count,
        DWORD flags)
{
    HRESULT prepare = d3d7_prepare_legacy_draw(d3d7_device_from_iface(iface), fvf, flags);
    if (FAILED(prepare)) return DDWG_TRACE_ERROR(prepare);
    if (!vertex_count || !index_count) return d3d7_empty_stream_input_result(d3d7_device_from_iface(iface), fvf, FALSE, TRUE, vertex_count, index_count);
    BOOL emitted = d3d7_emit_draw_indexed_up(d3d7_device_from_iface(iface),
            primitive_type, fvf, vertices, vertex_count, indices, index_count)
            ;
    if (emitted) d3d7_commit_draw_input(d3d7_device_from_iface(iface), D3D7_INPUT_PACKED, fvf);
    return emitted ? D3D_OK : D3DERR_INVALIDVERTEXFORMAT;
}

static HRESULT WINAPI d3d7_device_SetClipStatus(IDirect3DDevice7 *iface,
        D3DCLIPSTATUS *status)
{
    if (!status) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    return DDWG_TRACE_ERROR(d9wg_clip_legacy_set(&d3d7_device_from_iface(iface)->clip_status, status)
            ? D3D_OK : DDERR_INVALIDPARAMS);
}

static HRESULT WINAPI d3d7_device_GetClipStatus(IDirect3DDevice7 *iface,
        D3DCLIPSTATUS *status)
{
    if (!status) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    d9wg_clip_legacy_get(&d3d7_device_from_iface(iface)->clip_status, status);
    return D3D_OK;
}

static BYTE *d3d7_pack_strided(DWORD fvf,
        D3DDRAWPRIMITIVESTRIDEDDATA *data, DWORD vertex_count,
        UINT *byte_count_out)
{
    D3D7FVFLayout layout;
    D9WGVertexElement elements[D3D7_MAX_VERTEX_ELEMENTS];
    BYTE *packed;
    UINT element_count = 0;
    UINT bytes;
    UINT vertex, stage;
    if (!data || !vertex_count ||
            !d3d7_decode_fvf(fvf, &layout, elements, &element_count) ||
            !data->position.lpvData ||
            !d3d7_multiply_u32(vertex_count, layout.stride, &bytes))
        return NULL;
    if ((layout.has_normal && !data->normal.lpvData) ||
            (layout.has_diffuse && !data->diffuse.lpvData) ||
            (layout.has_specular && !data->specular.lpvData))
        return NULL;
    for (stage = 0; stage < layout.texcoord_count; ++stage) {
        if (!data->textureCoords[stage].lpvData) return NULL;
    }
    packed = (BYTE *)heap_alloc_zero(bytes);
    if (!packed) return NULL;
    for (vertex = 0; vertex < vertex_count; ++vertex) {
        BYTE *destination = packed + vertex * layout.stride;
#define D3D7_COPY_STRIDED(field, destination_offset, amount) \
        CopyMemory(destination + (destination_offset), \
                (BYTE *)data->field.lpvData + vertex * data->field.dwStride, \
                (amount))
        D3D7_COPY_STRIDED(position, layout.position_offset,
                layout.position_bytes);
        if (layout.has_normal)
            D3D7_COPY_STRIDED(normal, layout.normal_offset, 12u);
        if (layout.has_diffuse)
            D3D7_COPY_STRIDED(diffuse, layout.diffuse_offset, 4u);
        if (layout.has_specular)
            D3D7_COPY_STRIDED(specular, layout.specular_offset, 4u);
#undef D3D7_COPY_STRIDED
        for (stage = 0; stage < layout.texcoord_count; ++stage) {
            CopyMemory(destination + layout.texcoord_offset[stage],
                    (BYTE *)data->textureCoords[stage].lpvData +
                        vertex * data->textureCoords[stage].dwStride,
                    layout.texcoord_bytes[stage]);
        }
    }
    *byte_count_out = bytes;
    return packed;
}

static HRESULT WINAPI d3d7_device_DrawPrimitiveStrided(
        IDirect3DDevice7 *iface, D3DPRIMITIVETYPE primitive_type, DWORD fvf,
        D3DDRAWPRIMITIVESTRIDEDDATA *data, DWORD vertex_count, DWORD flags)
{
    BYTE *packed;
    UINT bytes;
    HRESULT result;
    HRESULT prepare = d3d7_prepare_legacy_draw(d3d7_device_from_iface(iface), fvf, flags);
    if (FAILED(prepare)) return DDWG_TRACE_ERROR(prepare);
    if (!vertex_count) return d3d7_empty_stream_input_result(d3d7_device_from_iface(iface), fvf, TRUE, FALSE, vertex_count, 0u);
    packed = d3d7_pack_strided(fvf, data, vertex_count, &bytes);
    (void)bytes;
    if (!packed) return DDWG_TRACE_ERROR(D3DERR_INVALIDVERTEXFORMAT);
    result = d3d7_emit_draw_up(d3d7_device_from_iface(iface), primitive_type,
            fvf, packed, vertex_count) ? D3D_OK : D3DERR_INVALIDVERTEXFORMAT;
    heap_free(packed);
    if (SUCCEEDED(result)) d3d7_commit_draw_input(d3d7_device_from_iface(iface), D3D7_INPUT_STRIDED, fvf);
    return DDWG_TRACE_ERROR(result);
}

static HRESULT WINAPI d3d7_device_DrawIndexedPrimitiveStrided(
        IDirect3DDevice7 *iface, D3DPRIMITIVETYPE primitive_type, DWORD fvf,
        D3DDRAWPRIMITIVESTRIDEDDATA *data, DWORD vertex_count, WORD *indices,
        DWORD index_count, DWORD flags)
{
    BYTE *packed;
    UINT bytes;
    HRESULT result;
    HRESULT prepare = d3d7_prepare_legacy_draw(d3d7_device_from_iface(iface), fvf, flags);
    if (FAILED(prepare)) return DDWG_TRACE_ERROR(prepare);
    if (!vertex_count || !index_count) return d3d7_empty_stream_input_result(d3d7_device_from_iface(iface), fvf, TRUE, TRUE, vertex_count, index_count);
    packed = d3d7_pack_strided(fvf, data, vertex_count, &bytes);
    (void)bytes;
    if (!packed) return DDWG_TRACE_ERROR(D3DERR_INVALIDVERTEXFORMAT);
    result = d3d7_emit_draw_indexed_up(d3d7_device_from_iface(iface),
            primitive_type, fvf, packed, vertex_count, indices, index_count)
            ? D3D_OK : D3DERR_INVALIDVERTEXFORMAT;
    heap_free(packed);
    if (SUCCEEDED(result)) d3d7_commit_draw_input(d3d7_device_from_iface(iface), D3D7_INPUT_STRIDED, fvf);
    return DDWG_TRACE_ERROR(result);
}

typedef struct D3D7ClipEmitContext { D3D7Device *device;DWORD fvf; } D3D7ClipEmitContext;
static int d3d7_clip_emit(void *context, uint32_t primitive_type,
        const void *vertices, uint32_t count, uint32_t stride)
{
    D3D7ClipEmitContext *emit = context;(void)stride;
    return d3d7_emit_draw_up(emit->device, (D3DPRIMITIVETYPE)primitive_type,
            emit->fvf, vertices, count);
}
static int d3d7_clip_mask(void *context, uint32_t mask)
{
    D3D7ClipEmitContext *emit = context;
    D9WGSetRenderState command = { emit->device->wire_handle, D3DRENDERSTATE_CLIPPLANEENABLE, mask, 0 };
    return emit_command(D9WG_OP_SET_RENDER_STATE, &command, sizeof(command));
}
static HRESULT d3d7_clip_vb_draw(D3D7Device *device, D3D7VertexBuffer *buffer,
        D3DPRIMITIVETYPE primitive_type, uint32_t first, uint32_t vertex_count,
        const WORD *indices, uint32_t index_count, BOOL *handled)
{
    D9WGProcessLayout layout;*handled = FALSE;
    d9wg_clip_buffer_commit(&buffer->clips, NULL, 0, 0, d9wg_vertex_windows_clip_release, NULL);
    if (!buffer->clips.head) return D3D_OK;
    *handled = TRUE;
    if (!d9wg_process_fvf(D9WG_FVF_D3D7, buffer->desc.dwFVF, &layout) ||
            index_count > 0x7fffffffu) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    D9WGClipDrawSource source;ZeroMemory(&source, sizeof(source));
    source.clips = &buffer->clips;source.vertices = buffer->shadow;
    source.length = buffer->byte_count;source.stride = buffer->stride;
    source.first_vertex = first;source.vertex_count = vertex_count;
    source.count = indices ? index_count : vertex_count;source.indices = (const uint8_t *)indices;
    source.index_bytes = index_count*2u;source.index_stride = 2;
    source.primitive_type = primitive_type;source.layout = &layout;
    source.flat_shading = device->render_states[D3DRENDERSTATE_SHADEMODE] == D3DSHADE_FLAT;
    source.viewport = (D9WGProcessViewport){ (float)device->viewport.dwX, (float)device->viewport.dwY,
            (float)device->viewport.dwWidth, (float)device->viewport.dwHeight,
            device->viewport.dvMinZ, device->viewport.dvMaxZ };
    D3D7ClipEmitContext emit = { device, buffer->desc.dwFVF };
    int result = d9wg_vertex_windows_clip_draw_planes(&source, d3d7_clip_emit, d3d7_clip_mask,
            device->render_states[D3DRENDERSTATE_CLIPPLANEENABLE], &emit);
    *handled = result != 0;
    return DDWG_TRACE_ERROR(result >= 0 ? D3D_OK : result == -2 ? D3DERR_INITFAILED :
            result == -3 ? DDERR_OUTOFMEMORY : DDERR_INVALIDPARAMS);
}

static HRESULT WINAPI d3d7_device_DrawPrimitiveVB(IDirect3DDevice7 *iface,
        D3DPRIMITIVETYPE primitive_type, IDirect3DVertexBuffer7 *buffer_iface,
        DWORD start_vertex, DWORD vertex_count, DWORD flags)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D3D7VertexBuffer *buffer;
    D9WGSetStreamSource stream;
    D9WGDrawPrimitive draw;
    UINT primitive_count;
    if (!buffer_iface || buffer_iface->lpVtbl != &g_d3d7_vb_vtbl)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    buffer = d3d7_vb_from_iface(buffer_iface);
    if (buffer->owner != device->owner || buffer->locked ||
            start_vertex > buffer->desc.dwNumVertices ||
            vertex_count > buffer->desc.dwNumVertices - start_vertex)
        return DDWG_TRACE_ERROR(D3DERR_INVALIDVERTEXFORMAT);
    if (!vertex_count) return d3d7_empty_vb_input_result(device, buffer->desc.dwFVF, FALSE, vertex_count, 0u);
    if (!d3d7_primitive_counts(primitive_type, vertex_count, &primitive_count))
        return DDWG_TRACE_ERROR(D3DERR_INVALIDVERTEXFORMAT);
    HRESULT prepare = d3d7_prepare_legacy_draw(device, buffer->desc.dwFVF, flags);
    if (FAILED(prepare)) return DDWG_TRACE_ERROR(prepare);
    D9WGClipLegacyStatus next_status = device->clip_status;
    if (!d3d7_draw_clip_status(device, buffer->desc.dwFVF,
            buffer->shadow + start_vertex*buffer->stride, vertex_count, NULL, 0, FALSE, &next_status))
        return DDWG_TRACE_ERROR(D3DERR_INVALIDVERTEXFORMAT);
    BOOL clipped;HRESULT clip_result = d3d7_clip_vb_draw(device, buffer,
            primitive_type, start_vertex, vertex_count, NULL, 0, &clipped);
    if (clipped) {
        if (SUCCEEDED(clip_result)) {
            d3d7_commit_draw_input(device, D3D7_INPUT_VERTEX_BUFFER, buffer->desc.dwFVF);
            d3d7_mark_draw_surfaces_dirty(device);device->clip_status = next_status;
        }
        return DDWG_TRACE_ERROR(clip_result);
    }
    if (d3d7_fvf_uses_wrap(device, buffer->desc.dwFVF)) {
        BOOL emitted = d3d7_emit_draw_up(device, primitive_type, buffer->desc.dwFVF,
                buffer->shadow + start_vertex*buffer->stride, vertex_count);
        if (emitted) {
        d3d7_commit_draw_input(device, D3D7_INPUT_VERTEX_BUFFER, buffer->desc.dwFVF);
        device->clip_status = next_status;
    }
        return emitted ? D3D_OK : D3DERR_INVALIDVERTEXFORMAT;
    }
    if (!d3d7_emit_fvf(device, buffer->desc.dwFVF, NULL))
        return DDWG_TRACE_ERROR(D3DERR_INVALIDVERTEXFORMAT);
    ZeroMemory(&stream, sizeof(stream));
    stream.device_handle = device->wire_handle;
    stream.buffer_handle = buffer->handle;
    stream.stride = buffer->stride;
    if (!emit_command(D9WG_OP_SET_STREAM_SOURCE, &stream, sizeof(stream)))
        return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    draw.device_handle = device->wire_handle;
    draw.primitive_type = primitive_type;
    draw.start_vertex = start_vertex;
    draw.primitive_count = primitive_count;
    if (!emit_command(D9WG_OP_DRAW_PRIMITIVE, &draw, sizeof(draw)))
        return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    d3d7_commit_draw_input(device, D3D7_INPUT_VERTEX_BUFFER, buffer->desc.dwFVF);
    device->clip_status = next_status;
    d3d7_mark_draw_surfaces_dirty(device);
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_DrawIndexedPrimitiveVB(
        IDirect3DDevice7 *iface, D3DPRIMITIVETYPE primitive_type,
        IDirect3DVertexBuffer7 *buffer_iface, DWORD start_vertex,
        DWORD vertex_count, WORD *indices, DWORD index_count, DWORD flags)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D3D7VertexBuffer *buffer;
    UINT primitive_count;
    if (!buffer_iface || buffer_iface->lpVtbl != &g_d3d7_vb_vtbl || (index_count && !indices))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    buffer = d3d7_vb_from_iface(buffer_iface);
    if (buffer->owner != device->owner || buffer->locked ||
            start_vertex > buffer->desc.dwNumVertices ||
            vertex_count > buffer->desc.dwNumVertices - start_vertex)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (!vertex_count || !index_count) return d3d7_empty_vb_input_result(device, buffer->desc.dwFVF, TRUE, vertex_count, index_count);
    if (!d3d7_primitive_counts(primitive_type, index_count, &primitive_count))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    (void)primitive_count;
    HRESULT prepare = d3d7_prepare_legacy_draw(device, buffer->desc.dwFVF, flags);
    if (FAILED(prepare)) return DDWG_TRACE_ERROR(prepare);
    D9WGClipLegacyStatus next_status = device->clip_status;
    if (!d3d7_draw_clip_status(device, buffer->desc.dwFVF,
            buffer->shadow + start_vertex*buffer->stride, vertex_count, indices, index_count, FALSE, &next_status))
        return DDWG_TRACE_ERROR(D3DERR_INVALIDVERTEXFORMAT);
    BOOL clipped;HRESULT clip_result = d3d7_clip_vb_draw(device, buffer,
            primitive_type, start_vertex, vertex_count, indices, index_count, &clipped);
    if (clipped) {
        if (SUCCEEDED(clip_result)) {
            d3d7_commit_draw_input(device, D3D7_INPUT_VERTEX_BUFFER, buffer->desc.dwFVF);
            d3d7_mark_draw_surfaces_dirty(device);device->clip_status = next_status;
        }
        return DDWG_TRACE_ERROR(clip_result);
    }
    BOOL emitted = d3d7_emit_draw_indexed_up(device, primitive_type,
            buffer->desc.dwFVF, buffer->shadow + start_vertex * buffer->stride,
            vertex_count, indices, index_count)
;
    if (emitted) {
        d3d7_commit_draw_input(device, D3D7_INPUT_VERTEX_BUFFER, buffer->desc.dwFVF);
        device->clip_status = next_status;
    }
    return emitted ? D3D_OK : D3DERR_INVALIDVERTEXFORMAT;
}

static HRESULT WINAPI d3d7_device_ComputeSphereVisibility(
        IDirect3DDevice7 *iface, D3DVECTOR *centers, D3DVALUE *radii,
        DWORD sphere_count, DWORD flags, DWORD *results)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D3DMATRIX world_view;
    D3DMATRIX world_view_projection;
    float planes[12][4];
    DWORD enabled_planes;
    DWORD index, plane;
    (void)flags;
    if ((sphere_count && (!centers || !radii || !results)))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);

    d3d7_multiply_matrix(&device->transforms[D3DTRANSFORMSTATE_WORLD],
            &device->transforms[D3DTRANSFORMSTATE_VIEW], &world_view);
    d3d7_multiply_matrix(&world_view,
            &device->transforms[D3DTRANSFORMSTATE_PROJECTION],
            &world_view_projection);

    /* Direct3D uses row vectors.  The clip inequalities are therefore the
     * fourth matrix column +/- the X/Y/Z column.  Z is [0,w], unlike the
     * OpenGL [-w,w] convention.  Plane order matches the D3DVIS bit pairs. */
#define D3D7_SET_PLANE(dst, sign, column) do { \
    planes[(dst)][0] = world_view_projection._14 sign \
            world_view_projection._1##column; \
    planes[(dst)][1] = world_view_projection._24 sign \
            world_view_projection._2##column; \
    planes[(dst)][2] = world_view_projection._34 sign \
            world_view_projection._3##column; \
    planes[(dst)][3] = world_view_projection._44 sign \
            world_view_projection._4##column; \
} while (0)
    D3D7_SET_PLANE(0, +, 1); /* left:   w + x */
    D3D7_SET_PLANE(1, -, 1); /* right:  w - x */
    D3D7_SET_PLANE(2, -, 2); /* top:    w - y */
    D3D7_SET_PLANE(3, +, 2); /* bottom: w + y */
#undef D3D7_SET_PLANE
    planes[4][0] = world_view_projection._13; /* near: z */
    planes[4][1] = world_view_projection._23;
    planes[4][2] = world_view_projection._33;
    planes[4][3] = world_view_projection._43;
    planes[5][0] = world_view_projection._14 -
            world_view_projection._13; /* far: w - z */
    planes[5][1] = world_view_projection._24 - world_view_projection._23;
    planes[5][2] = world_view_projection._34 - world_view_projection._33;
    planes[5][3] = world_view_projection._44 - world_view_projection._43;

    /* D3D7 returns D3DSTATUS_CLIPUNION* / CLIPINTERSECTION* bits, not the
     * two-bit D3DVIS_* fields used by IDirect3DDevice3. Enabled user clip
     * planes occupy the six GEN bits after the six frustum planes. */
    enabled_planes = 0x3fu |
        ((device->render_states[D3DRENDERSTATE_CLIPPLANEENABLE] & 0x3fu) << 6);
    for (plane = 6u; plane < 12u; ++plane)
        CopyMemory(planes[plane], device->clip_planes[plane - 6u],
                sizeof(planes[plane]));

    for (index = 0; index < sphere_count; ++index) {
        DWORD visibility = 0;
        for (plane = 0; plane < 12u; ++plane) {
            float normal_length = d3d7_sqrt(planes[plane][0] *
                    planes[plane][0] + planes[plane][1] * planes[plane][1] +
                    planes[plane][2] * planes[plane][2]);
            float distance;
            DWORD union_bit;
            if (!(enabled_planes & (1u << plane)) ||
                    !(normal_length > 0.0f))
                continue;
            distance = (planes[plane][0] * centers[index].x +
                    planes[plane][1] * centers[index].y +
                    planes[plane][2] * centers[index].z +
                    planes[plane][3]) / normal_length;
            union_bit = D3DSTATUS_CLIPUNIONLEFT << plane;
            if (distance > -radii[index] && distance < radii[index])
                visibility |= union_bit;
            else if (distance < -radii[index])
                visibility |= union_bit |
                    (D3DSTATUS_CLIPINTERSECTIONLEFT << plane);
        }
        results[index] = visibility;
    }
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_GetTexture(IDirect3DDevice7 *iface,
        DWORD stage, IDirectDrawSurface7 **out)
{
    DDSurface *surface;
    if (!out || stage >= D3D7_MAX_TEXTURE_STAGES) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    surface = d3d7_device_from_iface(iface)->textures[stage];
    *out = surface ? (IDirectDrawSurface7 *)&surface->vtbl7 : NULL;
    if (surface) surface_AddRef(*out);
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_SetTexture(IDirect3DDevice7 *iface,
        DWORD stage, IDirectDrawSurface7 *surface_iface)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    DDSurface *surface;
    DDSurface *old;
    D9WGSetTexture command;
    const void *view = surface_iface ? surface_iface->lpVtbl : NULL;
    if (surface_iface && view != &g_surface_vtbl && view != &g_surface_vtbl1 &&
            view != &g_surface_vtbl2 && view != &g_surface_vtbl3 &&
            view != &g_surface_vtbl4)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    surface = surface_iface ? surface_from_any(surface_iface, NULL) : NULL;
    if (stage >= D3D7_MAX_TEXTURE_STAGES ||
            (surface && ((device->creation_version >= 7u && surface->owner != device->owner) ||
                    format_is_depth(surface->format))))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    /* Device7 discards ordinary surfaces from both query and draw state.
     * Older interfaces retain the reference; only RGB can sample it. */
    if (surface && !(surface->desc.ddsCaps.dwCaps & DDSCAPS_TEXTURE) &&
            device->creation_version >= 7u)
        surface = NULL;
    if (device->recording_state_block) {
        D3D7StateBlock *block = device->recording_state_block;
        if (surface) surface_AddRef((IDirectDrawSurface7 *)&surface->vtbl7);
        if (block->textures[stage]) surface_Release((IDirectDrawSurface7 *)&block->textures[stage]->vtbl7);
        block->textures[stage] = surface;block->texture_mask[stage] = 1;return D3D_OK;
    }
    DDSurface *sampled = d3d7_sampled_texture(device, surface);
    if (sampled) {
        if (!sync_external_surface_for_read(surface)) return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
        if (!prepare_surface_for_host(surface)) return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
        rebind_host_surface_state(surface);
    }
    if (device->textures[stage] == surface) {
        return stage != 0u || d3d7_fixup_legacy_texture_alpha(device)
            ? D3D_OK : DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    }
    if (surface) surface_AddRef((IDirectDrawSurface7 *)&surface->vtbl7);
    old = device->textures[stage];
    device->textures[stage] = surface;
    ZeroMemory(&command, sizeof(command));
    command.device_handle = device->wire_handle;
    command.stage = stage;
    command.texture_handle = sampled ? sampled->handle : 0u;
    if (!emit_command(D9WG_OP_SET_TEXTURE, &command, sizeof(command))) {
        device->textures[stage] = old;
        if (surface) surface_Release((IDirectDrawSurface7 *)&surface->vtbl7);
        return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    }
    if (sampled) sampled->memory->texture_bound = TRUE;
    BOOL alpha_ready = stage != 0u || d3d7_fixup_legacy_texture_alpha(device);
    if (old) surface_Release((IDirectDrawSurface7 *)&old->vtbl7);
    return alpha_ready ? D3D_OK : DDWG_TRACE_ERROR(D3DERR_INITFAILED);
}

static HRESULT WINAPI d3d7_device_GetTextureStageState(
        IDirect3DDevice7 *iface, DWORD stage, D3DTEXTURESTAGESTATETYPE state,
        DWORD *value)
{
    if (!value || stage >= D3D7_MAX_TEXTURE_STAGES ||
            !d3d7_texture_stage_state_valid(state))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    *value = d3d7_device_from_iface(iface)->texture_stage_states[stage][state];
    return D3D_OK;
}

static BOOL d3d7_sampler_value(D3DTEXTURESTAGESTATETYPE state, DWORD value,
        DWORD *translated)
{
    *translated = value;
    switch (state) {
    case D3DTSS_MAGFILTER:
        if (value == D3DTFG_POINT || value == D3DTFG_LINEAR) return TRUE;
        if (value == D3DTFG_ANISOTROPIC) {
            *translated = D3D9TEXF_ANISOTROPIC;
            return TRUE;
        }
        return FALSE;
    case D3DTSS_MINFILTER:
        return value == D3DTFN_POINT || value == D3DTFN_LINEAR ||
                value == D3DTFN_ANISOTROPIC;
    case D3DTSS_MIPFILTER:
        if (value < D3DTFP_NONE || value > D3DTFP_LINEAR) return FALSE;
        *translated = value - D3DTFP_NONE;
        return TRUE;
    default:
        return TRUE;
    }
}

static HRESULT WINAPI d3d7_device_SetTextureStageState(
        IDirect3DDevice7 *iface, DWORD stage, D3DTEXTURESTAGESTATETYPE state,
        DWORD value)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    unsigned sampler_state;
    DWORD previous;
    DWORD translated_value;
    BOOL result;
    if (stage >= D3D7_MAX_TEXTURE_STAGES ||
            !d3d7_texture_stage_state_valid(state))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    sampler_state = ddraw_stage_state_to_sampler_state(state);
    if (sampler_state && !d3d7_sampler_value(state, value, &translated_value))
        return DDWG_TRACE_ERROR(D3DERR_UNSUPPORTEDTEXTUREFILTER);
    if (device->recording_state_block) {
        D3D7StateBlock *block = device->recording_state_block;
        block->texture_stage_mask[stage][state] = 1;block->texture_stage_states[stage][state] = value;
        if ((UINT)state == D3D7TSS_ADDRESS) {
            block->texture_stage_mask[stage][D3DTSS_ADDRESSU] = block->texture_stage_mask[stage][D3DTSS_ADDRESSV] = 1;
            block->texture_stage_states[stage][D3DTSS_ADDRESSU] = block->texture_stage_states[stage][D3DTSS_ADDRESSV] = value;
        }
        return D3D_OK;
    }
    previous = device->texture_stage_states[stage][state];
    device->texture_stage_states[stage][state] = value;
    sampler_state = ddraw_stage_state_to_sampler_state(state);
    if (sampler_state) {
        if (!d3d7_sampler_value(state, value, &translated_value)) {
            device->texture_stage_states[stage][state] = previous;
            return DDWG_TRACE_ERROR(D3DERR_UNSUPPORTEDTEXTUREFILTER);
        }
        result = d3d7_emit_sampler_state(device, stage, sampler_state,
                translated_value);
        if (result && (UINT)state == D3D7TSS_ADDRESS)
            result = d3d7_emit_sampler_state(device, stage,
                    D3D9SAMP_ADDRESSV, translated_value);
    } else {
        result = d3d7_emit_texture_stage_state(device, stage, state, value);
    }
    if (!result) {
        device->texture_stage_states[stage][state] = previous;
        return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    }
    if ((UINT)state == D3D7TSS_ADDRESS) {
        device->texture_stage_states[stage][D3DTSS_ADDRESSU] = value;
        device->texture_stage_states[stage][D3DTSS_ADDRESSV] = value;
    }
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_ValidateDevice(IDirect3DDevice7 *iface,
        DWORD *passes)
{
    (void)iface;
    if (!passes) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    *passes = 1u;
    return D3D_OK;
}

static BOOL d3d7_sync_initial_state(D3D7Device *device)
{
    static const DWORD texture_states[] = {
        D3DTSS_COLOROP, D3DTSS_COLORARG1, D3DTSS_COLORARG2,
        D3DTSS_ALPHAOP, D3DTSS_ALPHAARG1, D3DTSS_ALPHAARG2,
        D3DTSS_TEXCOORDINDEX, D3DTSS_ADDRESS, D3DTSS_ADDRESSU,
        D3DTSS_ADDRESSV, D3DTSS_MAGFILTER, D3DTSS_MINFILTER,
        D3DTSS_MIPFILTER, D3DTSS_MAXANISOTROPY,
    };
    IDirect3DDevice7 *iface = (IDirect3DDevice7 *)device;
    UINT index, stage;
    if (FAILED(d3d7_device_SetViewport(iface, &device->viewport)) ||
            FAILED(d3d7_device_SetMaterial(iface, &device->material)))
        return FALSE;
    for (index = 0; index < D3D7_MAX_TRANSFORMS; ++index) {
        if (d3d7_transform_state_valid(index) &&
                FAILED(d3d7_device_SetTransform(iface,
                        (D3DTRANSFORMSTATETYPE)index,
                        &device->transforms[index])))
            return FALSE;
    }
    /* Reusing an owner's host device must also clear zero defaults left by
     * the previous public device. Legacy TEXTUREMAPBLEND is not a Device7
     * state and must not overwrite the initialized texture-stage cascade. */
    for (index = 0; index < D3D7_MAX_RENDER_STATES; ++index) {
        if (d3d7_render_state_valid(index) &&
                FAILED(d3d7_set_render_state(iface,
                    (D3DRENDERSTATETYPE)index, device->render_states[index])))
            return FALSE;
    }
    for (stage = 0; stage < D3D7_MAX_TEXTURE_STAGES; ++stage) {
        for (index = 0;
                index < sizeof(texture_states) / sizeof(texture_states[0]);
                ++index) {
            DWORD state = texture_states[index];
            if (FAILED(d3d7_device_SetTextureStageState(iface, stage,
                    (D3DTEXTURESTAGESTATETYPE)state,
                    device->texture_stage_states[stage][state])))
                return FALSE;
        }
    }
    return TRUE;
}

static HRESULT WINAPI d3d7_device_LightEnable(IDirect3DDevice7 *iface,
        DWORD index, WINBOOL enable);
static HRESULT WINAPI d3d7_device_SetClipPlane(IDirect3DDevice7 *iface,
        DWORD index, D3DVALUE *plane);

static HRESULT WINAPI d3d7_device_ApplyStateBlock(IDirect3DDevice7 *iface,
        DWORD handle)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D3D7StateBlock *block = d3d7_find_state_block(device, handle);
    UINT state, stage;
    HRESULT result;
    if (!block) return DDWG_TRACE_ERROR(D3DERR_INVALIDSTATEBLOCK);
    if (device->recording_state_block) return DDWG_TRACE_ERROR(D3DERR_INBEGINSTATEBLOCK);
#define D3D7_APPLY(call) do { result = (call); if (FAILED(result)) return DDWG_TRACE_ERROR(result); } while (0)
    for (state = 0; state < D3D7_MAX_RENDER_STATES; ++state) {
        if (block->render_mask[state])
            D3D7_APPLY(d3d7_device_SetRenderState(iface,
                    (D3DRENDERSTATETYPE)state, block->render_states[state]));
    }
    for (stage = 0; stage < D3D7_MAX_TEXTURE_STAGES; ++stage) {
        if (block->texture_mask[stage])
            D3D7_APPLY(d3d7_device_SetTexture(iface, stage,
                    block->textures[stage] ? (IDirectDrawSurface7 *)
                        &block->textures[stage]->vtbl7 : NULL));
        for (state = 0; state < D3D7_MAX_TEXTURE_STAGE_STATES; ++state) {
            if (block->texture_stage_mask[stage][state])
                D3D7_APPLY(d3d7_device_SetTextureStageState(iface, stage,
                        (D3DTEXTURESTAGESTATETYPE)state,
                        block->texture_stage_states[stage][state]));
        }
    }
    for (state = 0; state < D3D7_MAX_TRANSFORMS; ++state) {
        if (block->transform_mask[state])
            D3D7_APPLY(d3d7_device_SetTransform(iface,
                    (D3DTRANSFORMSTATETYPE)state, &block->transforms[state]));
    }
    if (block->viewport_mask)
        D3D7_APPLY(d3d7_device_SetViewport(iface, &block->viewport));
    if (block->material_mask)
        D3D7_APPLY(d3d7_device_SetMaterial(iface, &block->material));
    for (state = 0; state < D3D7_MAX_LIGHTS; ++state) {
        if (block->light_mask[state] && block->light_set[state])
            D3D7_APPLY(d3d7_device_SetLight(iface, state,
                    &block->lights[state]));
        if (block->light_enable_mask[state])
            D3D7_APPLY(d3d7_device_LightEnable(iface, state,
                    block->light_enabled[state]));
    }
    for (D9WGLightState *entry = block->extra_lights; entry; entry = entry->next) {
        if (entry->light_mask && entry->set) D3D7_APPLY(d3d7_device_SetLight(iface, entry->index, &entry->light));
        if (entry->enable_mask) D3D7_APPLY(d3d7_device_LightEnable(iface, entry->index, entry->enabled));
    }
    for (state = 0; state < D3D7_MAX_CLIP_PLANES; ++state) {
        if (block->clip_plane_mask[state])
            D3D7_APPLY(d3d7_device_SetClipPlane(iface, state,
                    block->clip_planes[state]));
    }
#undef D3D7_APPLY
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_CaptureStateBlock(IDirect3DDevice7 *iface,
        DWORD handle)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D3D7StateBlock *block = d3d7_find_state_block(device, handle);
    if (!block) return DDWG_TRACE_ERROR(D3DERR_INVALIDSTATEBLOCK);
    if (device->recording_state_block) return DDWG_TRACE_ERROR(D3DERR_INBEGINSTATEBLOCK);
    return d3d7_state_block_capture(device, block) ? D3D_OK : DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY);
}

static HRESULT WINAPI d3d7_device_DeleteStateBlock(IDirect3DDevice7 *iface,
        DWORD handle)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D3D7StateBlock **link = &device->state_blocks;
    while (*link && (*link)->handle != handle) link = &(*link)->next;
    if (!*link) return DDWG_TRACE_ERROR(D3DERR_INVALIDSTATEBLOCK);
    {
        D3D7StateBlock *block = *link;
        *link = block->next;
        d3d7_state_block_destroy(block);
    }
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_CreateStateBlock(IDirect3DDevice7 *iface,
        D3DSTATEBLOCKTYPE type, DWORD *handle)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D3D7StateBlock *block;
    if (!handle) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    *handle = 0;
    if (device->recording_state_block) return DDWG_TRACE_ERROR(D3DERR_INBEGINSTATEBLOCK);
    if (type != D3DSBT_ALL && type != D3DSBT_PIXELSTATE &&
            type != D3DSBT_VERTEXSTATE)
        return DDWG_TRACE_ERROR(D3DERR_INVALIDSTATEBLOCK);
    block = (D3D7StateBlock *)heap_alloc_zero(sizeof(*block));
    if (!block) return DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY);
    block->type = type;
    block->handle = device->next_state_block_handle++;
    if (!block->handle) block->handle = device->next_state_block_handle++;
    d3d7_state_block_mark_type(block, type);
    if (!d3d7_state_block_capture(device, block)) {d3d7_state_block_destroy(block);return DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY);}
    block->next = device->state_blocks;
    device->state_blocks = block;
    *handle = block->handle;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_Load(IDirect3DDevice7 *iface,
        IDirectDrawSurface7 *destination_iface, POINT *destination_point,
        IDirectDrawSurface7 *source_iface, RECT *source_rect, DWORD flags)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    DDSurface *destination, *source;
    if (!destination_iface || destination_iface->lpVtbl != &g_surface_vtbl ||
            !source_iface || source_iface->lpVtbl != &g_surface_vtbl)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    destination = surface_from_any(destination_iface, NULL);
    source = surface_from_any(source_iface, NULL);
    if (destination->owner != device->owner || source->owner != device->owner)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    return DDWG_TRACE_ERROR(d3d_texture_load7(destination, source,
            destination_point, source_rect, flags));
}

static HRESULT WINAPI d3d7_device_LightEnable(IDirect3DDevice7 *iface,
        DWORD index, WINBOOL enable)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D9WGLightState *entry;
    if (device->recording_state_block) {
        D3D7StateBlock *block = device->recording_state_block;
        if (index < D3D7_MAX_LIGHTS) {
            if (!block->light_mask[index] && !device->light_set[index]) {d9wg_light_default(&block->lights[index]);block->light_mask[index] = 1;block->light_set[index] = TRUE;}
            block->light_enable_mask[index] = 1;block->light_enabled[index] = !!enable;
        } else {
            D9WGLightState *current = d9wg_light_find(device->extra_lights, index);
            entry = d9wg_light_get(&block->extra_lights, index, TRUE);
            if (!entry) return DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY);
            if (!entry->light_mask && (!current || !current->set)) {d9wg_light_default(&entry->light);entry->light_mask = TRUE;entry->set = TRUE;}
            entry->enable_mask = TRUE;entry->enabled = !!enable;
        }
        return D3D_OK;
    }
    entry = index < D3D7_MAX_LIGHTS ? NULL : d9wg_light_get(&device->extra_lights, index, TRUE);
    if (index >= D3D7_MAX_LIGHTS && !entry) return DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY);
    D3DLIGHT7 *light = entry ? &entry->light : &device->lights[index];
    BOOL *set = entry ? &entry->set : &device->light_set[index];
    if (!*set) {
        d9wg_light_default(light);
        if (!d3d7_emit_light(device, index, light)) return DDWG_TRACE_ERROR(D3DERR_LIGHT_SET_FAILED);
        *set = TRUE;
    }
    D9WGLightEnable command = {device->wire_handle, index, !!enable, 0};
    if (!emit_command(D9WG_OP_LIGHT_ENABLE, &command, sizeof(command))) return DDWG_TRACE_ERROR(D3DERR_LIGHT_SET_FAILED);
    if (entry) entry->enabled = !!enable;else device->light_enabled[index] = !!enable;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_GetLightEnable(IDirect3DDevice7 *iface,
        DWORD index, WINBOOL *enable)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    BOOL known, enabled;
    if (index < D3D7_MAX_LIGHTS) {known = device->light_set[index];enabled = device->light_enabled[index];}
    else {
        D9WGLightState *entry = d9wg_light_find(device->extra_lights, index);
        known = entry && entry->set;enabled = entry ? entry->enabled : FALSE;
    }
    if (!d9wg_light_query_enable(known, enabled, enable))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_SetClipPlane(IDirect3DDevice7 *iface,
        DWORD index, D3DVALUE *plane)
{
    D3D7Device *device = d3d7_device_from_iface(iface);
    D9WGSetClipPlane command;
    if (!plane || index >= D3D7_MAX_CLIP_PLANES) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    if (device->recording_state_block) {
        D3D7StateBlock *block = device->recording_state_block;
        block->clip_plane_mask[index] = 1;CopyMemory(block->clip_planes[index], plane, sizeof(command.plane));
        return D3D_OK;
    }
    command.device_handle = device->wire_handle;
    command.index = index;
    CopyMemory(command.plane, plane, sizeof(command.plane));
    if (!emit_command(D9WG_OP_SET_CLIP_PLANE, &command, sizeof(command)))
        return DDWG_TRACE_ERROR(D3DERR_INITFAILED);
    CopyMemory(device->clip_planes[index], plane, sizeof(command.plane));
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_GetClipPlane(IDirect3DDevice7 *iface,
        DWORD index, D3DVALUE *plane)
{
    if (!plane || index >= D3D7_MAX_CLIP_PLANES) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    CopyMemory(plane, d3d7_device_from_iface(iface)->clip_planes[index],
            sizeof(float) * 4u);
    return D3D_OK;
}

static HRESULT WINAPI d3d7_device_GetInfo(IDirect3DDevice7 *iface,
        DWORD info_id, void *info, DWORD info_size)
{
    (void)iface; (void)info_id; (void)info; (void)info_size;
    /* The D3D7 contract explicitly permits S_FALSE for unsupported queries. */
    return S_FALSE;
}

/*
 * The depth surface a render target uses is not chosen by Direct3D at all --
 * it is whatever DirectDraw surface is attached to the colour surface, and an
 * app may attach or detach it at any time, including after CreateDevice. The
 * binding therefore has to be re-sent when the attachment changes under the
 * currently bound target; otherwise the host keeps rendering against the
 * depth buffer that was attached when the device was created, or against one
 * that has since been detached.
 */
static void d3d7_refresh_render_target(DDrawObject *object, DDSurface *surface)
{
    D3D7Device *device;
    for (device = object ? object->d3d7_device : NULL; device; device = device->next_in_owner)
        if (device->render_target == surface) d3d7_emit_render_target(device);
}

static void d3d7_rebind_after_flip(DDrawObject *object)
{
    D3D7Device *device;
    UINT stage;
    for (device = object ? object->d3d7_device : NULL; device; device = device->next_in_owner) {
        d3d7_emit_render_target(device);
        for (stage = 0; stage < D3D7_MAX_TEXTURE_STAGES; ++stage) {
            DDSurface *texture = d3d7_sampled_texture(device, device->textures[stage]);
            if (texture) {
                D9WGSetTexture command;
                if (!prepare_surface_for_host(texture)) continue;
                ZeroMemory(&command, sizeof(command));
                command.device_handle = device->wire_handle;
                command.stage = stage;
                command.texture_handle = texture->handle;
                emit_command(D9WG_OP_SET_TEXTURE, &command, sizeof(command));
            }
        }
    }
}


/* ------------------------------------------------------------------ *
 * IDirect3DVertexBuffer7
 * ------------------------------------------------------------------ */

static HRESULT WINAPI d3d7_vb_QueryInterface(IDirect3DVertexBuffer7 *iface,
        REFIID iid, void **out)
{
    D3D7VertexBuffer *buffer = d3d7_vb_from_iface(iface);
    if (!out) return DDWG_TRACE_ERROR(E_POINTER);
    *out = NULL;
    if (!iid) return DDWG_TRACE_ERROR(E_NOINTERFACE);
    if (iid_is_unknown(iid))
        *out = buffer->creation_version == DD_VERSION_7
            ? (void *)&buffer->vtbl : (void *)&buffer->legacy_vtbl;
    else if (buffer->creation_version == DD_VERSION_7 &&
            guid_equal(iid, &IID_IDirect3DVertexBuffer7))
        *out = &buffer->vtbl;
    else if (buffer->creation_version != DD_VERSION_7 &&
            guid_equal(iid, &IID_IDirect3DVertexBuffer))
        *out = &buffer->legacy_vtbl;
    else return DDWG_TRACE_ERROR(E_NOINTERFACE);
    IDirect3DVertexBuffer7_AddRef(iface);
    return S_OK;
}

static ULONG WINAPI d3d7_vb_AddRef(IDirect3DVertexBuffer7 *iface)
{
    return (ULONG)InterlockedIncrement(&d3d7_vb_from_iface(iface)->ref);
}

static ULONG WINAPI d3d7_vb_Release(IDirect3DVertexBuffer7 *iface)
{
    D3D7VertexBuffer *buffer = d3d7_vb_from_iface(iface);
    LONG remaining = InterlockedDecrement(&buffer->ref);
    if (remaining == 0) {
        D9WGDestroyResource destroy;
        DDrawObject *owner = buffer->owner;
        BOOL public_ref = buffer->owner_public_ref;
        destroy.resource_handle = buffer->handle;
        destroy.resource_kind = D9WG_RESOURCE_BUFFER_VERTEX;
        emit_command(D9WG_OP_DESTROY_RESOURCE, &destroy, sizeof(destroy));
        d9wg_clip_buffer_free(&buffer->clips, d9wg_vertex_windows_clip_release, NULL);
        heap_free(buffer->shadow);
        heap_free(buffer);
        ddraw_child_detach(owner, public_ref);
    }
    return (ULONG)(remaining < 0 ? 0 : remaining);
}

static HRESULT WINAPI d3d7_vb_Lock(IDirect3DVertexBuffer7 *iface,
        DWORD flags, void **data, DWORD *data_size)
{
    D3D7VertexBuffer *buffer = d3d7_vb_from_iface(iface);
    if (!data) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    /* These hints were introduced by Direct3D7. Legacy vertex buffers keep
     * synchronized uploads even when callers pass the later flag bits. */
    if (buffer->creation_version < DD_VERSION_7)
        flags &= ~(DDLOCK_NOOVERWRITE | DDLOCK_DISCARDCONTENTS);
    if (flags & DDLOCK_DISCARDCONTENTS) {
        d9wg_clip_buffer_free(&buffer->clips, d9wg_vertex_windows_clip_release, NULL);
        /* Native DD3/7 treat DISCARD as a synchronization hint; the CPU
         * backing bytes remain observable across repeated locks. */
    }
    /* Repeated locks share the same mapping. Keep any write intent, and
     * only retain NOOVERWRITE when every lock made that promise. */
    if (buffer->locked) {
        DWORD unanimous = DDLOCK_READONLY | DDLOCK_NOOVERWRITE;
        buffer->lock_flags = ((buffer->lock_flags | flags) & ~unanimous)
                | ((buffer->lock_flags & flags) & unanimous);
    } else buffer->lock_flags = flags;
    buffer->locked = TRUE;
    *data = buffer->shadow;
    if (data_size) *data_size = buffer->byte_count;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_vb_Unlock(IDirect3DVertexBuffer7 *iface)
{
    D3D7VertexBuffer *buffer = d3d7_vb_from_iface(iface);
    BOOL result = TRUE;
    if (!buffer->locked) return D3D_OK;
    if (!(buffer->lock_flags & DDLOCK_READONLY))
        result = emit_buffer_update(buffer->handle, 0, buffer->shadow,
                buffer->byte_count, buffer->lock_flags);
    buffer->locked = FALSE;
    buffer->lock_flags = 0;
    return DDWG_TRACE_ERROR(result ? D3D_OK
            : D3DERR_VERTEXBUFFERUNLOCKFAILED);
}

static float d3d7_sqrt(float value)
{
    return d9wg_sqrt_positive(value);
}

static void d3d7_transform_vector(const D3DMATRIX *matrix,
        const float *input, float *output)
{
    d9wg_transform_vector4(matrix, input, output);
}





static BOOL d3d7_prepare_lighting(D3D7Device *device, const D3DMATRIX *world_view,
        BOOL lighting, D9WGTNLLighting *state)
{
    UINT index;
    static const float identity[16] = {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    float legacy_light_transform[16];
    const void *lighting_view = &device->transforms[D3DTRANSFORMSTATE_VIEW];
    d9wg_lighting_sdk_prepare(state, &device->material, device->render_states, world_view);
    state->specular_alpha_material = device->creation_version >= 7u;
    if (device->creation_version < 7u && device->material.power == 0.0f)
        state->flags.specular_enable = FALSE;
    state->flags.lighting = lighting &&
            (device->creation_version >= 7u || device->legacy_material);
    if (!state->flags.lighting) return TRUE;
    if (device->creation_version < 7u) {
        d9wg_lighting_legacy_geometry(state, &device->transforms[D3DTRANSFORMSTATE_WORLD],
                &device->transforms[D3DTRANSFORMSTATE_VIEW], legacy_light_transform);
        lighting_view = legacy_light_transform;
    }
    for (index = 0; index < D3D7_MAX_LIGHTS; ++index) {
        if (device->light_set[index] && device->light_enabled[index] &&
                !d9wg_lighting_sdk_add(state, index, &device->lights[index],
                    device->creation_version < 7u && device->lights[index].dltType == D3DLIGHT_PARALLELPOINT
                            ? identity : lighting_view)) return FALSE;
    }
    for (D9WGLightState *entry = device->extra_lights; entry; entry = entry->next) {
        if (entry->set && entry->enabled && !d9wg_lighting_sdk_add(state, entry->index, &entry->light,
                device->creation_version < 7u && entry->light.dltType == D3DLIGHT_PARALLELPOINT
                        ? identity : lighting_view)) return FALSE;
    }
    return TRUE;
}

static BOOL d3d7_upload_vertex_range(D3D7VertexBuffer *buffer,
        UINT offset, UINT byte_count)
{
    return emit_buffer_update(buffer->handle, offset, buffer->shadow + offset,
            byte_count, 0);
}

static HRESULT d3d7_process_vertex_bytes(D3D7VertexBuffer *destination,
        DWORD vertex_op, DWORD destination_index, DWORD count,
        const BYTE *source, DWORD source_fvf, UINT source_stride,
        DWORD source_index, D3D7Device *device, DWORD flags)
{
    D9WGProcessLayout source_layout, destination_layout;
    D3DMATRIX world_view, world_view_projection;
    D9WGTNLLighting light_state;
    uint32_t destination_offset;
    if (!(vertex_op & D3DVOP_TRANSFORM) || !count || !source || destination->locked ||
            !d9wg_process_fvf(D9WG_FVF_D3D7, source_fvf, &source_layout) ||
            !d9wg_process_legacy_output(destination->desc.dwFVF, &destination_layout) ||
            source_layout.position_transformed)
        return DDWG_TRACE_ERROR(D3DERR_INVALIDVERTEXFORMAT);
    if (!d9wg_process_range(destination->byte_count, 0, destination->stride,
            destination_layout.stride, destination_index, count, &destination_offset))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    d3d7_multiply_matrix(&device->transforms[D3DTRANSFORMSTATE_WORLD],
            &device->transforms[D3DTRANSFORMSTATE_VIEW], &world_view);
    d3d7_multiply_matrix(&world_view,
            &device->transforms[D3DTRANSFORMSTATE_PROJECTION], &world_view_projection);
    if (!d3d7_prepare_lighting(device, &world_view, (vertex_op & D3DVOP_LIGHT) != 0, &light_state))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    BOOL update_normal_inverse = device->creation_version >= 7u && light_state.flags.lighting &&
            source_layout.normal >= 0 && !device->render_states[D3DRENDERSTATE_VERTEXBLEND]
            && d9wg_lighting_process7_normal(&light_state, &world_view, device->process_normal_inverse);
    if (device->creation_version >= 7u && light_state.flags.lighting) {
        if (light_state.material.power == 0.0f)
            light_state.material.power = device->process_specular_power;
        if (light_state.material.power == 0.0f)
            light_state.flags.specular_enable = FALSE;
    }
    D9WGVertexState vertex_state;
    d9wg_vertex_state_init(&vertex_state, device->render_states);
    vertex_state.blend_zero_w_nan = device->creation_version >= 7u && !(vertex_op & D3DVOP_CLIP);
    if (!d9wg_vertex_textures_init(&vertex_state, device->texture_stage_states,
            sizeof(device->texture_stage_states[0]), &device->transforms[D3DTRANSFORMSTATE_TEXTURE0]))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    d9wg_vertex_clip_planes_init(&vertex_state, device->render_states[D3DRENDERSTATE_CLIPPLANEENABLE],
            device->clip_planes, &device->transforms[D3DTRANSFORMSTATE_WORLD]);
    D9WGProcessViewport viewport = { (float)device->viewport.dwX, (float)device->viewport.dwY,
            (float)device->viewport.dwWidth, (float)device->viewport.dwHeight,
            device->viewport.dvMinZ, device->viewport.dvMaxZ };
    /* The public/strided entry points already validate the source allocation. */
    uint64_t source_length = ((uint64_t)source_index + count)*source_stride;
    if (source_length > 0xffffffffu) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    uint32_t blend_error = d9wg_vertex_windows_blend(&vertex_state, device->render_states,
            &device->transforms[D3DTRANSFORMSTATE_WORLD], 4, 2,
            &device->transforms[D3DTRANSFORMSTATE_VIEW], &device->transforms[D3DTRANSFORMSTATE_PROJECTION]);
    if (blend_error) return DDWG_TRACE_ERROR(blend_error == 2 ? DDERR_OUTOFMEMORY : DDERR_INVALIDPARAMS);
    D3DDEVICEDESC7 caps;D9WGClipBatch *clip_batch;
    d3d7_fill_caps_for(&device->device_guid, &caps);
    const float guard_band[4] = {caps.dvGuardBandLeft, caps.dvGuardBandTop,
            caps.dvGuardBandRight, caps.dvGuardBandBottom};
    uint32_t clip_error = d9wg_vertex_windows_clip(&vertex_state, (vertex_op & D3DVOP_CLIP) != 0,
            destination_layout.legacy_xyz_output ? 0 : destination_offset + destination_layout.position,
            destination_layout.legacy_xyz_output ? 16 : destination->stride,
            count, &viewport, guard_band, &clip_batch);
    if (clip_error) {
        d9wg_vertex_windows_blend_free(&vertex_state);
        return DDWG_TRACE_ERROR(clip_error == 2 ? DDERR_OUTOFMEMORY : DDERR_INVALIDPARAMS);
    }
    /* Original VertexBuffer3 copies colours/texture coordinates even with
     * DONOTCOPYDATA; VertexBuffer7 applies the flag to unaffected attributes. */
    BOOL processed = d9wg_process_vertices(&source_layout,
            source, (uint32_t)source_length, 0, source_stride, source_index, &destination_layout,
            destination->shadow, destination->byte_count, destination_index, count,
            &world_view, &world_view_projection, &viewport, &light_state,
            device->creation_version < 7u || !(flags & D3DPV_DONOTCOPYDATA), &vertex_state);
    d9wg_vertex_windows_blend_free(&vertex_state);
    if (!processed) {
        if (clip_batch) d9wg_vertex_windows_clip_release(NULL, clip_batch);
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    }
    if (device->creation_version >= 7u && light_state.flags.lighting &&
            device->material.power > 0.0f)
        device->process_specular_power = device->material.power;
    if (update_normal_inverse)
        CopyMemory(device->process_normal_inverse, light_state.normal_matrix,
                sizeof(device->process_normal_inverse));
    d9wg_clip_legacy_processed(&device->clip_status, clip_batch,
            destination->shadow + destination_offset + destination_layout.position,
            destination->stride, count, (vertex_op & D3DVOP_EXTENTS) != 0, &viewport);
    /* XYZ records are temporary classification data. Their fourth position
     * word overlaps an attribute / next vertex, so they cannot be retained
     * as XYZRHW draw metadata. */
    if (destination_layout.legacy_xyz_output && clip_batch) {
        d9wg_vertex_windows_clip_release(NULL, clip_batch);clip_batch = NULL;
    }
    UINT written = count * destination->stride;
    if (destination_layout.write_extent > destination->stride) {
        UINT extra = destination_layout.write_extent - destination->stride;
        UINT available = destination->byte_count - destination_offset - written;
        written += extra < available ? extra : available;
    }
    d9wg_clip_buffer_commit(&destination->clips, clip_batch, destination_offset,
            written, d9wg_vertex_windows_clip_release, NULL);
    return d3d7_upload_vertex_range(destination, destination_offset, written)
            ? D3D_OK : D3DERR_VERTEXBUFFERUNLOCKFAILED;
}

/* Legacy weighted processing can consume scalars following XYZ even when
 * the FVF omitted them. Transcode only bytes within the source backing. */
static BYTE *d3d7_implicit_weight_stream(const BYTE *source,
        UINT source_bytes, UINT source_stride, UINT first, UINT count, UINT weights)
{
    if (!weights || weights > 3u) return NULL;
    UINT output_stride = 12u + weights*4u;
    if (!count || source_stride < 12u || count > 0xffffffffu / output_stride)
        return NULL;
    uint64_t first_offset = (uint64_t)first*source_stride;
    if (first_offset > source_bytes || source_bytes - first_offset < 12u ||
            (uint64_t)(count - 1u)*source_stride > source_bytes - first_offset - 12u)
        return NULL;
    BYTE *expanded = heap_alloc_zero((SIZE_T)count*output_stride);
    if (!expanded) return NULL;
    for (UINT vertex = 0; vertex < count; ++vertex) {
        uint64_t offset = ((uint64_t)first + vertex)*source_stride;
        CopyMemory(expanded + vertex*output_stride, source + (UINT)offset, 12u);
        for (UINT weight = 0; weight < weights; ++weight) {
            uint64_t weight_offset = offset + 12u + weight*4u;
            if (weight_offset + 4u <= source_bytes)
                CopyMemory(expanded + vertex*output_stride + 12u + weight*4u,
                        source + (UINT)weight_offset, 4u);
        }
    }
    return expanded;
}

static HRESULT WINAPI d3d7_vb_ProcessVertices(IDirect3DVertexBuffer7 *iface,
        DWORD vertex_op, DWORD destination_index, DWORD count,
        IDirect3DVertexBuffer7 *source_iface, DWORD source_index,
        IDirect3DDevice7 *device, DWORD flags)
{
    D3D7VertexBuffer *destination = d3d7_vb_from_iface(iface);
    D3D7VertexBuffer *source;
    D3D7Device *d3d_device;
    if (!source_iface || source_iface->lpVtbl != &g_d3d7_vb_vtbl ||
            !device || device->lpVtbl != &g_d3d7_device_vtbl)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    source = d3d7_vb_from_iface(source_iface);
    d3d_device = d3d7_device_from_iface(device);
    if (source->owner != destination->owner ||
            d3d_device->owner != destination->owner || source->locked ||
            source_index > source->desc.dwNumVertices ||
            count > source->desc.dwNumVertices - source_index)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    BYTE *snapshot = NULL;
    const BYTE *input = source->shadow;
    if (source == destination) {
        snapshot = heap_alloc_zero(source->byte_count);
        if (!snapshot) return DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY);
        CopyMemory(snapshot, source->shadow, source->byte_count);input = snapshot;
    }
    BYTE *expanded = NULL;
    DWORD fvf = source->desc.dwFVF;
    UINT stride = source->stride;
    UINT weights = d3d_device->render_states[D3DRENDERSTATE_VERTEXBLEND];
    if (count && fvf == D3DFVF_XYZ && weights >= 1u && weights <= 3u) {
        expanded = d3d7_implicit_weight_stream(input, source->byte_count,
                stride, source_index, count, weights);
        if (!expanded) { heap_free(snapshot);return DDWG_TRACE_ERROR(DDERR_OUTOFMEMORY); }
        input = expanded;fvf = D3DFVF_XYZB1 + (weights - 1u)*2u;
        stride = 12u + weights*4u;source_index = 0;
    }
    HRESULT result = d3d7_process_vertex_bytes(destination, vertex_op,
            destination_index, count, input, fvf, stride, source_index, d3d_device, flags);
    heap_free(expanded);heap_free(snapshot);return result;
}

static HRESULT WINAPI d3d7_vb_GetVertexBufferDesc(
        IDirect3DVertexBuffer7 *iface, D3DVERTEXBUFFERDESC *description)
{
    const D3DVERTEXBUFFERDESC *stored = &d3d7_vb_from_iface(iface)->desc;
    if (!description) return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    /* Native fills the three payload fields, independently of the caller's
     * dwSize. It preserves that word, including zero. */
    description->dwCaps = stored->dwCaps;
    description->dwFVF = stored->dwFVF;
    description->dwNumVertices = stored->dwNumVertices;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_vb_Optimize(IDirect3DVertexBuffer7 *iface,
        IDirect3DDevice7 *device, DWORD flags)
{
    D3D7VertexBuffer *buffer = d3d7_vb_from_iface(iface);
    (void)flags;
    if (!device || d3d7_device_from_iface(device)->owner != buffer->owner)
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    buffer->desc.dwCaps |= D3DVBCAPS_OPTIMIZED;
    return D3D_OK;
}

static HRESULT WINAPI d3d7_vb_ProcessVerticesStrided(
        IDirect3DVertexBuffer7 *iface, DWORD vertex_op,
        DWORD destination_index, DWORD count,
        D3DDRAWPRIMITIVESTRIDEDDATA *data, DWORD fvf,
        IDirect3DDevice7 *device, DWORD flags)
{
    D3D7VertexBuffer *destination = d3d7_vb_from_iface(iface);
    D3D7Device *d3d_device;
    BYTE *packed;
    UINT bytes;
    D3D7FVFLayout layout;
    D9WGVertexElement elements[D3D7_MAX_VERTEX_ELEMENTS];
    UINT element_count = 0;
    HRESULT result;
    if (!device || device->lpVtbl != &g_d3d7_device_vtbl ||
            d3d7_device_from_iface(device)->owner != destination->owner ||
            !d3d7_decode_fvf(fvf, &layout, elements, &element_count))
        return DDWG_TRACE_ERROR(DDERR_INVALIDPARAMS);
    d3d_device = d3d7_device_from_iface(device);
    packed = d3d7_pack_strided(fvf, data, count, &bytes);
    (void)bytes;
    if (!packed) return DDWG_TRACE_ERROR(D3DERR_INVALIDVERTEXFORMAT);
    result = d3d7_process_vertex_bytes(destination, vertex_op,
            destination_index, count, packed, fvf, layout.stride, 0,
            d3d_device, flags);
    heap_free(packed);
    return DDWG_TRACE_ERROR(result);
}

static IDirect3D7Vtbl g_d3d7_vtbl = {
    d3d7_QueryInterface, d3d7_AddRef, d3d7_Release, d3d7_EnumDevices,
    d3d7_CreateDevice, d3d7_CreateVertexBuffer, d3d7_EnumZBufferFormats,
    d3d7_EvictManagedTextures,
};

static IDirect3DDevice7Vtbl g_d3d7_device_vtbl = {
    d3d7_device_QueryInterface, d3d7_device_AddRef, d3d7_device_Release,
    d3d7_device_GetCaps, d3d7_device_EnumTextureFormats,
    d3d7_device_BeginScene, d3d7_device_EndScene,
    d3d7_device_GetDirect3D, d3d7_device_SetRenderTarget,
    d3d7_device_GetRenderTarget, d3d7_device_Clear,
    d3d7_device_SetTransform, d3d7_device_GetTransform,
    d3d7_device_SetViewport, d3d7_device_MultiplyTransform,
    d3d7_device_GetViewport, d3d7_device_SetMaterial,
    d3d7_device_GetMaterial, d3d7_device_SetLight, d3d7_device_GetLight,
    d3d7_device_SetRenderState, d3d7_device_GetRenderState,
    d3d7_device_BeginStateBlock, d3d7_device_EndStateBlock,
    d3d7_device_PreLoad, d3d7_device_DrawPrimitive,
    d3d7_device_DrawIndexedPrimitive, d3d7_device_SetClipStatus,
    d3d7_device_GetClipStatus, d3d7_device_DrawPrimitiveStrided,
    d3d7_device_DrawIndexedPrimitiveStrided, d3d7_device_DrawPrimitiveVB,
    d3d7_device_DrawIndexedPrimitiveVB,
    d3d7_device_ComputeSphereVisibility, d3d7_device_GetTexture,
    d3d7_device_SetTexture, d3d7_device_GetTextureStageState,
    d3d7_device_SetTextureStageState, d3d7_device_ValidateDevice,
    d3d7_device_ApplyStateBlock, d3d7_device_CaptureStateBlock,
    d3d7_device_DeleteStateBlock, d3d7_device_CreateStateBlock,
    d3d7_device_Load, d3d7_device_LightEnable,
    d3d7_device_GetLightEnable, d3d7_device_SetClipPlane,
    d3d7_device_GetClipPlane, d3d7_device_GetInfo,
};

static IDirect3DVertexBuffer7Vtbl g_d3d7_vb_vtbl = {
    d3d7_vb_QueryInterface, d3d7_vb_AddRef, d3d7_vb_Release,
    d3d7_vb_Lock, d3d7_vb_Unlock, d3d7_vb_ProcessVertices,
    d3d7_vb_GetVertexBufferDesc, d3d7_vb_Optimize,
    d3d7_vb_ProcessVerticesStrided,
};
