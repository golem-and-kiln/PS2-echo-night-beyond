#include "render/polyg_noise_math.h"
#include "render/polyg_trail_exec.h"
#include "game_protos.h"
#include "globals.h"
#include <math.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static f32 enb_polyg_noise_1d(const EnbPolygNoiseState *noise, f32 x) {
    f32 shifted = x + 4096.0f;
    s32 cell = (s32)x;
    f32 frac = x - (f32)cell;
    s32 ix;
    s32 p0;
    s32 p1;
    f32 g0;
    f32 g1;
    f32 u;

    if (shifted >= 2147483648.0f) {
        ix = ((s32)(shifted - 2147483648.0f) | (s32)(1U << 31)) & 0xFF;
    } else {
        ix = ((s32)shifted) & 0xFF;
    }
    p0 = noise->perm_table[ix];
    p1 = noise->perm_table[(ix + 1) & 0xFF];
    g0 = frac * noise->grad_table[p0];
    g1 = (frac - 1.0f) * noise->grad_table[p1];
    u = (frac * frac) * (3.0f - (2.0f * frac));
    return g0 + (u * (g1 - g0));
}

static f32 enb_polyg_smoothstep(f32 t) {
    return (t * t) * (3.0f - (2.0f * t));
}

/* 0x002252E0 */
f32 EnbPolygNoise_EvalOctaves(void *noise_raw, f32 x, f32 gain, f32 lacunarity, f32 octaves) {
    u8 *bytes = noise_raw;
    EnbPolygNoiseState *noise = noise_raw;
    s32 int_oct = (s32)octaves;
    f32 rem = octaves - (f32)int_oct;
    u32 *flags = (void *)(bytes + 0x10E0);
    f32 *cached_gain = (void *)(bytes + 0x10DC);
    f32 *gain_table = (void *)(bytes + 0x1010);
    f32 total = 0.0f;
    u32 idx = 0U;

    if ((*flags & 1U) == 0U || *cached_gain != gain) {
        f32 freq = 1.0f;
        *cached_gain = gain;
        *flags |= 1U;
        for (idx = 0U; (f32)idx <= octaves; idx++) {
            gain_table[idx] = powf(freq, -gain);
            freq *= lacunarity;
        }
    }

    for (idx = 0U; (f32)idx < octaves; idx++) {
        total += gain_table[idx] * enb_polyg_noise_1d(noise, x);
        x *= lacunarity;
    }
    if (rem != 0.0f) {
        total += gain_table[idx] * rem * enb_polyg_noise_1d(noise, x);
    }
    return total;
}

/* 0x00225670 */
s32 EnbPolygNoise_SampleDisplacement(void *noise_raw, void *out_vec_raw, const void *cfg_raw, f32 t, f32 duration) {
    u8 *noise_bytes = noise_raw;
    EnbPolygNoiseState *noise = noise_raw;
    f32 *out_v = out_vec_raw;
    const u8 *cfg = cfg_raw;
    s32 fractal_mode;
    f32 freq;
    f32 fade_in;
    f32 fade_out;
    f32 weight = 1.0f;
    f32 env;
    f32 gain_val;
    f32 amp_vec[4];
    f32 sample_v[3];
    const f32 *amp_src = (const void *)(cfg + 0x20);
    u32 seed_base;
    u32 bias_bits;
    s32 axis;

    if (out_v == NULL || duration <= 0.0f || cfg == NULL) {
        return 1;
    }

    fractal_mode = *((const s32 *)(cfg + 0x04));
    freq = *((const f32 *)(cfg + 0x08));
    gain_val = *((const f32 *)(cfg + 0x0C));
    fade_in = (f32)(*((const u32 *)(cfg + 0x10)));
    fade_out = (f32)(*((const u32 *)(cfg + 0x14)));
    bias_bits = *((const u32 *)(cfg + 0x18));
    amp_vec[0] = amp_src[0];
    amp_vec[1] = amp_src[1];
    amp_vec[2] = amp_src[2];
    amp_vec[3] = amp_src[3];

    if (t < 0.0f) {
        t = 0.0f;
    } else if (t > duration) {
        t = duration;
    }
    t *= 2.4f;
    duration *= 2.4f;

    if (t < fade_in) {
        weight *= enb_polyg_smoothstep(t / fade_in);
    }
    if (t > (duration - fade_out)) {
        weight *= enb_polyg_smoothstep((duration - t) / fade_out);
    }

    env = 1.0f - gain_val;
    seed_base = *((const u32 *)cfg);
    if (fractal_mode != 0) {
        f32 scaled_t = (0.012f * t) * freq;
        for (axis = 0; axis < 3; axis++) {
            s32 p = noise->perm_table[(seed_base + (u32)axis) & 0xFFU];
            sample_v[axis] = EnbPolygNoise_EvalOctaves(noise_bytes, scaled_t + (f32)p, env, 2.0f, 6.0f);
        }
    } else {
        f32 scaled_t = (0.012f * t) * freq;
        u32 idx_u = seed_base;
        for (axis = 0; axis < 3; axis++) {
            s32 p = noise->perm_table[idx_u & 0xFFU];
            sample_v[axis] = enb_polyg_noise_1d(noise, scaled_t + (f32)p);
            idx_u += 1U;
        }
    }

    for (axis = 0; axis < 3; axis++) {
        if ((bias_bits & (1U << (u32)axis)) != 0U) {
            sample_v[axis] += 0.5f;
        }
        out_v[axis] = amp_vec[axis] * (sample_v[axis] * weight);
    }
    return 0;
}

/* 0x00225B10 */
void EnbPolygNoise_InitTable(void *noise_raw) {
    u8 *bytes = noise_raw;
    EnbPolygNoiseState *noise = noise_raw;
    s32 i;

    Sce_InternalHelper_950(0);
    for (i = 0; i < 0x100; i++) {
        s32 r = SCE__rand() % 512;
        noise->perm_table[i] = i;
        noise->grad_table[i] = (f32)(r - 256) / 256.0f;
    }
    for (i = 0xFF; i != 0; i--) {
        s32 swap_idx = SCE__rand() % 256;
        s32 tmp = noise->perm_table[i];
        noise->perm_table[i] = noise->perm_table[swap_idx];
        noise->perm_table[swap_idx] = tmp;
    }
    for (i = 0; i < 0x100; i++) {
        noise->perm_table[0x100 + i] = noise->perm_table[i];
        noise->grad_table[0x100 + i] = noise->grad_table[i];
    }
    *((u32 *)(bytes + 0x10E0)) = 0U;
}

/* 0x00225CD0 */
void EnbPolygMath_BuildAxisAngleMat(void *out_mat_raw, const void *axis_raw, f32 angle_rad) {
    const f32 *axis = axis_raw;
    f32 half = 0.5f * angle_rad;
    f32 s = CRT__sinf(half);
    f32 q[4];

    q[0] = axis[0] * s;
    q[1] = axis[1] * s;
    q[2] = axis[2] * s;
    q[3] = CRT__cosf(half);
    EnbPolygMath_QuatToMat44(out_mat_raw, q);
}

/* 0x00225D60 */
void EnbPolygMath_CrossVec3(void *out_vec_raw, const void *lhs_raw, const void *rhs_raw) {
    EnbVec4f *out_v = out_vec_raw;
    const EnbVec4f *a = lhs_raw;
    const EnbVec4f *b = rhs_raw;

    out_v->x = (a->y * b->z) - (a->z * b->y);
    out_v->y = (a->z * b->x) - (a->x * b->z);
    out_v->z = (a->x * b->y) - (a->y * b->x);
    out_v->w = 1.0f;
}

/* 0x00225D90 */
void EnbPolygMath_NormalizeVec3(void *out_vec_raw, const void *in_vec_raw) {
    EnbVec4f *out_v = out_vec_raw;
    const EnbVec4f *in_v = in_vec_raw;
    f32 len = sqrtf((in_v->x * in_v->x) + (in_v->y * in_v->y) + (in_v->z * in_v->z));
    f32 inv = 1.0f / len;

    out_v->x = in_v->x * inv;
    out_v->y = in_v->y * inv;
    out_v->z = in_v->z * inv;
    out_v->w = 1.0f;
}

/* 0x00225DD0 */
void EnbPolygMath_MulMat33Vec3(void *out_vec_raw, const void *vec_raw, const void *mat_raw) {
    EnbVec4f *out_v = out_vec_raw;
    const EnbVec4f *v = vec_raw;
    const EnbMat44 *m = mat_raw;
    f32 x = v->x;
    f32 y = v->y;
    f32 z = v->z;

    out_v->x = (m->m[0][0] * x) + (m->m[1][0] * y) + (m->m[2][0] * z);
    out_v->y = (m->m[0][1] * x) + (m->m[1][1] * y) + (m->m[2][1] * z);
    out_v->z = (m->m[0][2] * x) + (m->m[1][2] * y) + (m->m[2][2] * z);
    out_v->w = 1.0f;
}

/* 0x00225E10 */
void EnbPolygMath_BuildBasisFromYawPitch(void *out_mat_raw, f32 yaw_rad, f32 pitch_rad, f32 roll_rad) {
    EnbMat44 mx;
    EnbMat44 my;
    EnbMat44 mz;

    sceVu0RotMatrixX(&mx, kEnbRoData_Table_950, pitch_rad);
    sceVu0RotMatrixY(&my, kEnbRoData_Table_950, yaw_rad);
    sceVu0RotMatrixZ(&mz, kEnbRoData_Table_950, roll_rad);
    EnbPolygMath_MulMat44(out_mat_raw, &mx, &my);
    EnbPolygMath_MulMat44(out_mat_raw, out_mat_raw, &mz);
}

/* 0x00225EB0 */
void EnbPolygMath_BuildBasisFromEulerYXZ(void *out_mat_raw, f32 yaw_rad, f32 pitch_rad, f32 roll_rad) {
    EnbMat44 mx;
    EnbMat44 my;
    EnbMat44 mz;

    sceVu0RotMatrixX(&mx, kEnbRoData_Table_950, pitch_rad);
    sceVu0RotMatrixY(&my, kEnbRoData_Table_950, yaw_rad);
    sceVu0RotMatrixZ(&mz, kEnbRoData_Table_950, roll_rad);
    EnbPolygMath_MulMat44(out_mat_raw, &my, &mx);
    EnbPolygMath_MulMat44(out_mat_raw, out_mat_raw, &mz);
}

/* 0x00225F50 */
void EnbPolygMath_MulMat44(void *out_mat_raw, const void *lhs_raw, const void *rhs_raw) {
    EnbMat44 *out_m = out_mat_raw;
    const EnbMat44 *a = lhs_raw;
    const EnbMat44 *b = rhs_raw;
    EnbMat44 res;
    s32 row;
    s32 col;

    for (row = 0; row < 4; row++) {
        for (col = 0; col < 4; col++) {
            res.m[row][col] =
                (b->m[0][col] * a->m[row][0]) +
                (b->m[1][col] * a->m[row][1]) +
                (b->m[2][col] * a->m[row][2]) +
                (b->m[3][col] * a->m[row][3]);
        }
    }
    *out_m = res;
}

/* 0x00225FD0 */
void EnbPolygMath_SetTranslateMat44(void *out_mat_raw, f32 x, f32 y, f32 z) {
    EnbMat44 *out_m = out_mat_raw;

    EnbPolygMath_SetIdentityMat44(out_m);
    out_m->m[3][0] += x;
    out_m->m[3][1] += y;
    out_m->m[3][2] += z;
}

/* 0x00226030 */
void EnbPolygMath_SetScaleMat44(void *out_mat_raw, f32 sx, f32 sy, f32 sz) {
    EnbMat44 *out_m = out_mat_raw;
    s32 col;

    EnbPolygMath_SetIdentityMat44(out_m);
    for (col = 0; col < 4; col++) {
        out_m->m[0][col] *= sx;
        out_m->m[1][col] *= sy;
        out_m->m[2][col] *= sz;
    }
}

/* 0x00226090 */
void EnbPolygMath_QuatToMat44(void *out_mat_raw, const void *quat_raw) {
    EnbMat44 *out_m = out_mat_raw;
    const f32 *q = quat_raw;
    f32 qx = q[0];
    f32 qy = q[1];
    f32 qz = q[2];
    f32 qw = q[3];
    f32 norm2 = (qx * qx) + (qy * qy) + (qz * qz) + (qw * qw);
    f32 s = (norm2 > 0.0f) ? (2.0f / norm2) : 0.0f;
    f32 xs = qx * s;
    f32 ys = qy * s;
    f32 zs = qz * s;
    f32 wx = qw * xs;
    f32 wy = qw * ys;
    f32 wz = qw * zs;
    f32 xx = qx * xs;
    f32 xy = qx * ys;
    f32 xz = qx * zs;
    f32 yy = qy * ys;
    f32 yz = qy * zs;
    f32 zz = qz * zs;

    out_m->m[0][0] = 1.0f - (yy + zz);
    out_m->m[0][1] = xy + wz;
    out_m->m[0][2] = xz - wy;
    out_m->m[0][3] = 0.0f;
    out_m->m[1][0] = xy - wz;
    out_m->m[1][1] = 1.0f - (xx + zz);
    out_m->m[1][2] = yz + wx;
    out_m->m[1][3] = 0.0f;
    out_m->m[2][0] = xz + wy;
    out_m->m[2][1] = yz - wx;
    out_m->m[2][2] = 1.0f - (xx + yy);
    out_m->m[2][3] = 0.0f;
    out_m->m[3][0] = 0.0f;
    out_m->m[3][1] = 0.0f;
    out_m->m[3][2] = 0.0f;
    out_m->m[3][3] = 1.0f;
}

/* 0x002261A0 */
void EnbPolygMath_EvalBezierVec4(void *out_vec_raw, const void *p0_raw, const void *p1_raw, const void *t0_raw, const void *t1_raw, f32 t) {
    EnbVec4f *out_v = out_vec_raw;
    const EnbVec4f *p0 = p0_raw;
    const EnbVec4f *p1 = p1_raw;
    const EnbVec4f *t0 = t0_raw;
    const EnbVec4f *t1 = t1_raw;
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    f32 h00 = (2.0f * t3) - (3.0f * t2) + 1.0f;
    f32 h10 = (-2.0f * t3) + (3.0f * t2);
    f32 h01 = t3 - (2.0f * t2) + t;
    f32 h11 = t3 - t2;

    out_v->x = (p0->x * h00) + (p1->x * h10) + (t0->x * h01) + (t1->x * h11);
    out_v->y = (p0->y * h00) + (p1->y * h10) + (t0->y * h01) + (t1->y * h11);
    out_v->z = (p0->z * h00) + (p1->z * h10) + (t0->z * h01) + (t1->z * h11);
    out_v->w = (p0->w * h00) + (p1->w * h10) + (t0->w * h01) + (t1->w * h11);
}

/* 0x00226250 */
void EnbPolygMath_LerpVec4(void *out_vec_raw, const void *a_raw, const void *b_raw, f32 ratio) {
    EnbVec4f *out_v = out_vec_raw;
    const EnbVec4f *a = a_raw;
    const EnbVec4f *b = b_raw;

    out_v->x = a->x + (ratio * (b->x - a->x));
    out_v->y = a->y + (ratio * (b->y - a->y));
    out_v->z = a->z + (ratio * (b->z - a->z));
    out_v->w = a->w + (ratio * (b->w - a->w));
}

/* 0x00226290 */
void EnbPolygMath_SetIdentityMat44(void *out_mat_raw) {
    EnbMat44 *out_m = out_mat_raw;

    CRT__memcpy(out_m, kEnbRoData_Table_950, sizeof(EnbMat44));
}

/* 0x002262C0 */
s32 EnbPolygEmitter_BuildScene(void *emitter_raw) {
    u8 *bytes = emitter_raw;
    s32 param_a = *((const s32 *)(bytes + 0x1200));
    s32 param_b = *((const s32 *)(bytes + 0x1204));
    s32 res = EnbPolygTrail_ResetSliceAndBuild(bytes + 0x4, param_a, param_b);

    if ((res & 0xFF) == 1) {
        return 0;
    }
    bytes[0x11F8] = 0U;
    bytes[0x11F9] = 0U;
    *((u32 *)(bytes + 0x11FC)) = 0U;
    return 1;
}

/* 0x00226320 */
f32 EnbPolygEmitter_StepAll(void *emitter_raw) {
    u8 *bytes = emitter_raw;
    EnbPolygTrailEmitterHost **host_slot = (void *)(bytes + 0x1208);
    EnbPolygTrailEmitterHost *host = *host_slot;
    f32 rem;
    s32 *pending;

    if (bytes[0x11F8] == 0U) {
        rem = EnbPolygTrail_StepPlayback(bytes + 0x4, (void *)(bytes + 0x11F4), 0.0f);
        bytes[0x11F8] = 1U;
    } else {
        rem = EnbPolygTrail_StepPlayback(bytes + 0x4, (void *)(bytes + 0x11F4), 0.016666668f);
        if (rem < 0.0f) {
            if (bytes[0x11F9] == 0U) {
                bytes[0x11F9] = 1U;
                host->vtable->on_loop_restart(host);
            }
        } else {
            bytes[0x11F9] = 0U;
        }
    }

    *((u32 *)(bytes + 0x11FC)) = *((const u32 *)(bytes + 0x1198));
    host = *host_slot;
    host->active_flag = bytes[0x11F9];

    pending = (void *)(bytes + 0x11F4);
    if (*pending != 0) {
        host->vtable->begin_frame(host);
        host->vtable->submit_batches(
            host,
            *((const s32 *)(bytes + 0x1198)),
            *((const s32 *)(bytes + 0x1184)),
            *((void **)(bytes + 0x11E0)));
    }
    host->vtable->set_node_array(host, *((void **)(bytes + 0x11E8)));

    if (*((const s32 *)(bytes + 0x1184)) > 0) {
        u8 *node = *((u8 **)(bytes + 0x11E0));
        while (node != NULL) {
            const char *name = *((const char *const *)(node + 0xC));
            if (strcmp(name, kEnbStr_o_000_slight) == 0) {
                EnbMat44 cam_m;
                sceVu0CopyMatrix(&cam_m, *((const void *const *)(node + 0x10)));
                host = *host_slot;
                host->vtable->set_cam_matrix(host, &cam_m);
            } else {
                if (name[0] == 'c' && name[1] == '_' && name[2] == 'c' && name[3] == '0' && name[4] == '0') {
                    EnbMat44 char_m;
                    const u8 *mat_base = *((const u8 *const *)(node + 0x10));
                    host = *host_slot;
                    sceVu0CopyMatrix(&char_m, mat_base + (host->char_slot_index << 6));
                    host->vtable->set_char_matrix(host, &char_m);
                }
                host = *host_slot;
                host->vtable->draw_node(host, node);
            }
            node = *((u8 **)(node + 0x18));
        }
    }

    if (*((const s32 *)(bytes + 0x11D4)) > 0) {
        u8 *batch = *((u8 **)(bytes + 0x11F0));
        while (batch != NULL) {
            if (*((const s32 *)(batch + 0x60)) != 0) {
                u8 *mesh = *((u8 **)(batch + 0x78));
                while (mesh != NULL) {
                    host = *host_slot;
                    host->vtable->draw_mesh_batch(host, batch, mesh);
                    mesh = *((u8 **)(mesh + 0x20));
                }
            }
            batch = *((u8 **)(batch + 0x74));
        }
    }

    return (*((const f32 *)(bytes + 0x11A4)) - rem) / 1000.0f;
}

/* 0x002265D0 */
void EnbPolygEmitter_NoopSlot01(void *emitter_raw) {
    (void)emitter_raw;
}

/* 0x002265E0 */
void EnbPolygEmitter_NoopSlot00(void *emitter_raw) {
    (void)emitter_raw;
}
