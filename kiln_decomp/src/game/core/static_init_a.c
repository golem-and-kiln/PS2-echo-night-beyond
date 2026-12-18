/* Static initialization (__sinit) constructors for Echo Night - Beyond (0x00297900..0x0029BCC0). */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "core/static_init_a.h"
#include <string.h>

#define ENB_PTMF_SIZE_BYTES 12U
#define ENB_F32_ONE_BITS    0x3F800000U
#define ENB_F32_NEG_ONE_BITS 0xBF800000U
#define ENB_F32_HALF_BITS   0x3F000000U
#define ENB_F32_512_BITS    0x44000000
#define ENB_F32_448_BITS    0x43E00000

/**
 * Copy a 12-byte Metrowerks pointer-to-member-function tuple between globals.
 */
static void enb_sinit_copy_ptmf(const void *dst_raw, const void *src) {
    void *dst = (void *)dst_raw;

    memcpy(dst, src, ENB_PTMF_SIZE_BYTES);
}

/**
 * Bind a destructible global object's vtable pointer and register its atexit destructor.
 */
static void enb_sinit_register_vtable_dtor(void *obj_raw, const void *vtable, void *dtor_fn, void *atexit_node) {
    EnbGhostDestructibleObj *obj = (EnbGhostDestructibleObj *)obj_raw;

    obj->vtable = vtable;
    Crt_InternalHelper_103(obj_raw, dtor_fn, atexit_node);
}

/**
 * Write four 32-bit words representing an EnbVec4f across four scalar table slots.
 */
static void enb_sinit_set_vec4_slots(
    u32 *slot_x,
    u32 *slot_y,
    u32 *slot_z,
    u32 *slot_w,
    u32 x_bits,
    u32 y_bits,
    u32 z_bits,
    u32 w_bits) {
    slot_x[0] = x_bits;
    slot_y[0] = y_bits;
    slot_z[0] = z_bits;
    slot_w[0] = w_bits;
}

/**
 * Write a 32-bit float bit pattern into the first word of a u32 table slot.
 */
static void enb_sinit_store_f32_word(u32 *dst_slot, f32 value) {
    memcpy(dst_slot, &value, sizeof(value));
}

/**
 * Initialize a 16-byte EnbVec4f (0, 0, 0, 1) inside a u32 array slot.
 */
static void enb_sinit_init_unit_w_vec4(u32 *dst_words) {
    dst_words[0] = 0U;
    dst_words[1] = 0U;
    dst_words[2] = 0U;
    dst_words[3] = ENB_F32_ONE_BITS;
}

/**
 * Copy a fixed-size byte string formatted into a temporary buffer, stopping at max_bytes.
 */
static void enb_sinit_copy_formatted_bytes(const void *dst_raw, const char *src_bytes, size_t byte_count) {
    void *dst = (void *)dst_raw;

    memcpy(dst, src_bytes, byte_count);
}

/**
 * Set an 8-word monitor PIP texture slot across its split table slots.
 */
static void enb_sinit_set_pip_slot_words(
    u32 *x0_slot,
    u32 *y0_slot,
    u32 *x1_slot,
    u32 *y1_slot,
    u32 *u0_slot,
    u32 *v0_slot,
    u32 *u1_slot,
    u32 *v1_slot,
    u32 x0,
    u32 y0,
    u32 x1,
    u32 y1,
    u32 u0_bits,
    u32 v0_bits,
    u32 u1_bits,
    u32 v1_bits) {
    x0_slot[0] = x0;
    y0_slot[0] = y0;
    x1_slot[0] = x1;
    y1_slot[0] = y1;
    u0_slot[0] = u0_bits;
    v0_slot[0] = v0_bits;
    u1_slot[0] = u1_bits;
    v1_slot[0] = v1_bits;
}

/**
 * Compute ceiling division by 64 matching MIPS bgez/sra rounding.
 */
static s32 enb_sinit_div64_ceil(s32 value) {
    s32 rem = value & 0x3F;

    if (value >= 0) {
        return (value >> 6) + ((rem != 0) ? 1 : 0);
    }
    return ((value + 0x3F) >> 6) + ((rem != 0) ? 1 : 0);
}

/**
 * Compute floor log2 of 256 (8) via bit doubling loop.
 */
static s32 enb_sinit_log2_256(void) {
    s32 shift = 0;
    s32 val = 1;

    do {
        val <<= 1;
        shift++;
    } while (val < 0x100);
    return shift;
}

/* 0x00297900 */
void EnbSinit_InitMi2AniChunkBinders(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_30, kEnbRoData_Table_24);
    enb_sinit_copy_ptmf(kEnbRoData_Table_31, kEnbRoData_Table_25);
    enb_sinit_copy_ptmf(kEnbRoData_Table_32, kEnbRoData_Table_26);
    enb_sinit_copy_ptmf(kEnbRoData_Table_33, kEnbRoData_Table_27);
    enb_sinit_copy_ptmf(kEnbRoData_Table_34, kEnbRoData_Table_28);
}

/* 0x002979D0 */
void EnbSinit_InitEcho3AppInstance(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_1459, kEnbRoData_Table_40);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1460, kEnbRoData_Table_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1461, gEnbGp_State_41);
    EnbEcho3App_Construct(&gEnbScene_TaskVm);
    Crt_InternalHelper_103(&gEnbScene_TaskVm, EnbEcho3App_Destroy, gEnbGp_State_46);
}

/* 0x00297A90 */
void EnbSinit_InitAppArgHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_55, kEnbRoData_Table_48);
    enb_sinit_copy_ptmf(kEnbRoData_Table_56, kEnbRoData_Table_49);
    enb_sinit_copy_ptmf(kEnbRoData_Table_57, kEnbRoData_Table_50);
    enb_sinit_copy_ptmf(kEnbRoData_Table_58, kEnbRoData_Table_51);
    enb_sinit_copy_ptmf(kEnbRoData_Table_59, kEnbRoData_Table_52);
    enb_sinit_copy_ptmf(kEnbRoData_Table_60, kEnbRoData_Table_53);
}

/* 0x00297B90 */
void EnbSinit_InitDebugMenuTextColors(void) {
    gEnbDebugMenu_NormalTextRgba = 0x50FFFFFFU;
    gEnbDebugMenu_SelectTextRgba = 0x50202020U;
}

/* 0x00297BC0 */
void EnbSinit_InitGhostMi3ObjPool(void) {
    EnbRect4i *empty_rect = (EnbRect4i *)(void *)&kEnbScreen_EmptyRect;

    empty_rect->x0 = 0;
    empty_rect->y0 = 0;
    empty_rect->x1 = 0x200;
    empty_rect->y1 = 0x1C0;

    kEnbRoData_Table_1485[0] = 0U;
    kEnbRoData_Table_1486[0] = 0x200U;
    kEnbRoData_Table_1487[0] = 0x1C0U;

    memset(gEnbDraw_FogStateStorage, 0, sizeof(u32));
    gEnbGp_State_124 = 0;
    gEnbGp_State_125 = 0U;
    Crt_InternalHelper_103(gEnbDraw_FogStateStorage, EnbGhostMi3ObjArray_Destroy, gEnbGp_State_122);
}

/* 0x00297C20 */
void EnbSinit_InitGhostActorAndMgrHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_1506, kEnbRoData_Table_83);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1507, kEnbRoData_Table_84);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1508, kEnbRoData_Table_85);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1509, kEnbRoData_Table_86);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1510, kEnbRoData_Table_87);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1511, kEnbRoData_Table_88);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1512, kEnbRoData_Table_89);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1513, kEnbRoData_Table_90);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1514, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1515, kEnbRoData_Table_97);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1516, kEnbRoData_Table_98);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1517, kEnbRoData_Table_99);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1518, kEnbRoData_Table_100);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1519, gEnbGp_State_41);
}

/* 0x00297EC0 */
void EnbSinit_InitDocGridSet(void) {
    u32 capacity = 0x20U;
    void *items_ptr = &gEnbGp_State_138[0x10];

    gEnbApp_SubsystemPtrList.reserved_00 = (u32)(uptr)kEnbMapGridSet_Vtable;
    gEnbApp_SubsystemPtrList.reserved_04 = (u32)(uptr)kEnbMapGridLayer_Vtable;
    gEnbApp_SubsystemPtrList.items = (void **)items_ptr;
    gEnbApp_SubsystemPtrList.count = 0;

    /* Embedded EnbTaskPtrArray slot header mirrored across gEnbGp_State_138. */
    memcpy(&gEnbGp_State_138[0x00], &kEnbMapGridLayer_Vtable, sizeof(u32));
    memcpy(&gEnbGp_State_138[0x04], &items_ptr, sizeof(u32));
    memset(&gEnbGp_State_138[0x08], 0, sizeof(u32));
    memcpy(&gEnbGp_State_138[0x0C], &capacity, sizeof(u32));

    Crt_InternalHelper_103(&gEnbApp_SubsystemPtrList, EnbDocGridSet_Destroy, gEnbGp_State_136);
}

/* 0x00297F20 */
void EnbSinit_InitHitEmptyHeaderMagic(void) {
    u32 b0 = (u32)(u8)kEnbStr_ERR[0];
    u32 b1 = (u32)(u8)kEnbStr_ERR[1];
    u32 b2 = (u32)(u8)kEnbStr_ERR[2];
    u32 b3 = (u32)(s32)(s8)kEnbStr_ERR[3];

    gEnbHit_DefaultEmptyHeader.magic = b0 | (b1 << 8) | (b2 << 16) | (b3 << 24);
}

/* 0x00297F70 */
void EnbSinit_InitModelIniKeyNames(void) {
    EnbTaskList_FormatName16(gEnbModelIni_SectionModel, kEnbStr_MDLNAME);
    EnbTaskList_FormatName16(gEnbModelIni_SectionTex, kEnbStr_HDLNAME);
    EnbTaskList_FormatName16(gEnbModelIni_SectionHit, kEnbStr_ANMNAME);
    EnbTaskList_FormatName16(gEnbModelIni_SectionAni, kEnbStr_TEXNAME);
    EnbTaskList_FormatName16((char *)gEnbGp_State_184, kEnbStr_MDLNAME);
    EnbTaskList_FormatName16((char *)gEnbGp_State_185, kEnbStr_ANINAME);
    EnbTaskList_FormatName16((char *)gEnbGp_State_186, kEnbStr_TM2NAME);
}

/* 0x00298010 */
void EnbSinit_InitMonitorCamConfig(void) {
    EnbMonitorPipTexSlot *pip_slots = (EnbMonitorPipTexSlot *)(void *)kEnbMonitor_PipTexSlots;
    s32 *def_min = (s32 *)(void *)kEnbMonitor_DefaultRectMin;
    s32 *def_max = (s32 *)(void *)kEnbMonitor_DefaultRectMax;
    EnbName32 formatted_name;
    f32 min_angle_rad;
    f32 max_angle_rad;

    gEnbMonitor_ViewportRect.x0 = 0x20;
    gEnbMonitor_ViewportRect.y0 = 0x4D;
    gEnbMonitor_ViewportRect.x1 = 0x179;
    gEnbMonitor_ViewportRect.y1 = 0x17B;

    gEnbMonitor_SubWinRects[0].x0 = 0x188;
    gEnbMonitor_SubWinRects[0].y0 = 0x5B;
    gEnbMonitor_SubWinRects[0].x1 = 0x1DD;
    gEnbMonitor_SubWinRects[0].y1 = 0xA6;

    gEnbMonitor_SubWinRects[1].x0 = 0x188;
    gEnbMonitor_SubWinRects[1].y0 = 0xAB;
    gEnbMonitor_SubWinRects[1].x1 = 0x1DD;
    gEnbMonitor_SubWinRects[1].y1 = 0xF6;

    gEnbMonitor_SubWinRects[2].x0 = 0x188;
    gEnbMonitor_SubWinRects[2].y0 = 0xFB;
    gEnbMonitor_SubWinRects[2].x1 = 0x1DD;
    gEnbMonitor_SubWinRects[2].y1 = 0x146;

    gEnbMonitor_SubWinRects[3].x0 = 0x188;
    gEnbMonitor_SubWinRects[3].y0 = 0x14B;
    gEnbMonitor_SubWinRects[3].x1 = 0x1DD;
    gEnbMonitor_SubWinRects[3].y1 = 0x196;

    CRT____construct_array(gEnbMonitor_SubWinFlags, EnbScreenColor_Construct, NULL, 4, 4);

    pip_slots[0].tex_rect.x0 = 0;
    pip_slots[0].tex_rect.y0 = 0;
    pip_slots[0].tex_rect.x1 = 0x40;
    pip_slots[0].tex_rect.y1 = 0x40;
    pip_slots[0].uv_min.x = 0.0f;
    pip_slots[0].uv_min.y = 0.0f;
    pip_slots[0].uv_max.x = 0.5f;
    pip_slots[0].uv_max.y = 0.5f;

    pip_slots[1].tex_rect.x0 = 0x40;
    pip_slots[1].tex_rect.y0 = 0;
    pip_slots[1].tex_rect.x1 = 0x80;
    pip_slots[1].tex_rect.y1 = 0x40;
    pip_slots[1].uv_min.x = 0.5f;
    pip_slots[1].uv_min.y = 0.0f;
    pip_slots[1].uv_max.x = 1.0f;
    pip_slots[1].uv_max.y = 0.5f;

    pip_slots[2].tex_rect.x0 = 0;
    pip_slots[2].tex_rect.y0 = 0x40;
    pip_slots[2].tex_rect.x1 = 0x40;
    pip_slots[2].tex_rect.y1 = 0x80;
    pip_slots[2].uv_min.x = 0.0f;
    pip_slots[2].uv_min.y = 0.5f;
    pip_slots[2].uv_max.x = 0.5f;
    pip_slots[2].uv_max.y = 1.0f;

    pip_slots[3].tex_rect.x0 = 0x40;
    pip_slots[3].tex_rect.y0 = 0x40;
    pip_slots[3].tex_rect.x1 = 0x80;
    pip_slots[3].tex_rect.y1 = 0x80;
    pip_slots[3].uv_min.x = 0.5f;
    pip_slots[3].uv_min.y = 0.5f;
    pip_slots[3].uv_max.x = 1.0f;
    pip_slots[3].uv_max.y = 1.0f;

    enb_sinit_set_pip_slot_words(
        (u32 *)(void *)&pip_slots[0].tex_rect.x0, kEnbRoData_Table_1544, kEnbRoData_Table_1545, kEnbRoData_Table_1546,
        kEnbRoData_Table_1547, kEnbRoData_Table_1548, kEnbRoData_Table_1549, kEnbRoData_Table_1550,
        0U, 0U, 0x40U, 0x40U, 0U, 0U, ENB_F32_HALF_BITS, ENB_F32_HALF_BITS);
    enb_sinit_set_pip_slot_words(
        kEnbRoData_Table_1551, kEnbRoData_Table_1552, kEnbRoData_Table_1553, kEnbRoData_Table_1554,
        kEnbRoData_Table_1555, kEnbRoData_Table_1556, kEnbRoData_Table_1557, kEnbRoData_Table_1558,
        0x40U, 0U, 0x80U, 0x40U, ENB_F32_HALF_BITS, 0U, ENB_F32_ONE_BITS, ENB_F32_HALF_BITS);
    enb_sinit_set_pip_slot_words(
        kEnbRoData_Table_1559, kEnbRoData_Table_1560, kEnbRoData_Table_1561, kEnbRoData_Table_1562,
        kEnbRoData_Table_1563, kEnbRoData_Table_1564, kEnbRoData_Table_1565, kEnbRoData_Table_1566,
        0U, 0x40U, 0x40U, 0x80U, 0U, ENB_F32_HALF_BITS, ENB_F32_HALF_BITS, ENB_F32_ONE_BITS);
    enb_sinit_set_pip_slot_words(
        kEnbRoData_Table_1567, kEnbRoData_Table_1568, kEnbRoData_Table_1569, kEnbRoData_Table_1570,
        kEnbRoData_Table_1571, kEnbRoData_Table_1572, kEnbRoData_Table_1573, kEnbRoData_Table_1574,
        0x40U, 0x40U, 0x80U, 0x80U, ENB_F32_HALF_BITS, ENB_F32_HALF_BITS, ENB_F32_ONE_BITS, ENB_F32_ONE_BITS);

    def_min[0] = 0;
    def_min[1] = 0;
    def_max[0] = 0x80;
    def_max[1] = 0x80;
    kEnbRoData_Table_1576[0] = 0U;
    kEnbRoData_Table_1578[0] = 0x80U;

    EnbScreenTexDesc_Init(&gEnbMonitor_SavedTex0, 500U, 0, 0x80, 0x80, 0x3A0001FCULL);
    gEnbGp_State_219 = (s32)ENB_F32_ONE_BITS;

    enb_sinit_set_pip_slot_words(
        kEnbRoData_Table_1579, kEnbRoData_Table_1580, kEnbRoData_Table_1581, kEnbRoData_Table_1582,
        kEnbRoData_Table_1583, kEnbRoData_Table_1584, kEnbRoData_Table_1585, kEnbRoData_Table_1586,
        0U, 0U, 0x80U, 0x80U, 0U, 0U, ENB_F32_ONE_BITS, ENB_F32_ONE_BITS);

    EnbScreenTexDesc_Init(gEnbGp_State_220, 500U, 0, 0x80, 0x80, 0x3A0001FCULL);
    gEnbGp_State_221 = (s32)ENB_F32_ONE_BITS;

    enb_sinit_copy_ptmf(kEnbRoData_Table_2853, kEnbRoData_Table_128);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1588, kEnbRoData_Table_129);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1589, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1591, kEnbRoData_Table_134);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1592, kEnbRoData_Table_135);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1593, kEnbRoData_Table_136);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1594, kEnbRoData_Table_137);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1595, kEnbRoData_Table_138);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1596, gEnbGp_State_41);

    EnbName32_FormatArg(&formatted_name, (const char *)kEnbRoData_Table_1608);
    enb_sinit_copy_formatted_bytes(kEnbRoData_Table_140, formatted_name.text, 0x20U);

    enb_sinit_init_unit_w_vec4(kEnbRoData_Table_141);
    memset(kEnbRoData_Table_142, 0, ENB_PTMF_SIZE_BYTES);

    min_angle_rad = -180.0f * kEnbMath_DegToRadF32;
    max_angle_rad = 180.0f * kEnbMath_DegToRadF32;
    enb_sinit_store_f32_word(kEnbRoData_Table_143, min_angle_rad);
    enb_sinit_store_f32_word(kEnbRoData_Table_144, max_angle_rad);
    enb_sinit_store_f32_word(kEnbRoData_Table_145, min_angle_rad);
    enb_sinit_store_f32_word(kEnbRoData_Table_146, max_angle_rad);

    enb_sinit_copy_ptmf(kEnbRoData_Table_1598, kEnbRoData_Table_147);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1599, kEnbRoData_Table_148);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1600, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1601, kEnbRoData_Table_149);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1602, gEnbGp_State_41);
}

/* 0x00298680 */
void EnbSinit_InitPadSpriteHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_1610, kEnbRoData_Table_150);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1611, kEnbRoData_Table_151);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1612, kEnbRoData_Table_152);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1613, gEnbGp_State_41);
}

/* 0x00298730 */
void EnbSinit_InitScreenBoundsDefaults(void) {
    gEnbGp_State_224 = 0;
    gEnbGp_State_225 = 0;
    gEnbGp_State_226 = ENB_F32_512_BITS;
    gEnbGp_State_227 = ENB_F32_448_BITS;
}

/* 0x00298760 */
void EnbSinit_InitAudioBankSlotArray(void) {
    memset(&gEnbGp_State_229[0x10], 0, 9U);
    Crt_InternalHelper_103(&gEnbGp_State_229[0x10], EnbAudioBankSlotArray_Destroy, gEnbGp_State_229);
}

/* 0x002987A0 */
void EnbSinit_InitSoundSystemHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_1619, kEnbRoData_Table_157);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1620, kEnbRoData_Table_158);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1621, kEnbRoData_Table_159);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1622, gEnbGp_State_41);
}

/* 0x00298850 */
void EnbSinit_InitStayIniKeyNames(void) {
    EnbTaskList_FormatName16((char *)(void *)kEnbStr_StayIni_ParamSec, kEnbStr_PARAM_FILE);
    EnbTaskList_FormatName16((char *)(void *)kEnbStr_StayIni_TextureSec, kEnbStr_TORIAEZ_TM2);
    EnbTaskList_FormatName16((char *)gEnbGp_State_237, kEnbStr_TORIAEZ_MDL);
    EnbTaskList_FormatName16((char *)(void *)kEnbStr_StayIni_ModelSec, kEnbStr_DEBUG_MDL);
    EnbTaskList_FormatName16((char *)(void *)kEnbStr_StayIni_MenuSec, kEnbStr_DBP_FILE);
}

/* 0x002988D0 */
void EnbSinit_InitVmdRenderDefaults(void) {
    s32 tw;
    s32 th;
    u64 *hud_tex0 = (u64 *)(void *)&kEnbVmd_HudTex0_EventSfx;

    gEnbVmd_ActiveDmaModePtr = gEnbGp_State_244;
    gEnbGp_State_244[0] = 0xFFU;
    Crt_InternalHelper_103(gEnbGp_State_244, EnbVmdDmaMode_Destroy, gEnbGp_State_243);
    CRT____construct_array(gEnbGp_State_245, EnbVmd_InitDefaultRenderOpts, NULL, 0xAC, 0x0C);

    tw = enb_sinit_log2_256();
    th = enb_sinit_log2_256();
    *hud_tex0 = 0x12300ULL | ((u64)tw << 26) | ((u64)th << 30) | ((u64)0x0C << 32);
}

/* 0x002989C0 */
void EnbSinit_InitDrawPassesAndWorldHandlers(void) {
    enb_sinit_register_vtable_dtor(gEnbGp_State_262, gEnbData_Table_243, EnbDrawNodeSubD_Destroy, gEnbGp_State_261);
    enb_sinit_register_vtable_dtor(gEnbGp_State_264, gEnbData_Table_242, EnbDrawNodeSubC_Destroy, gEnbGp_State_263);
    enb_sinit_register_vtable_dtor(gEnbGp_State_266, gEnbData_Table_241, EnbDrawNodeSubB_Destroy, gEnbGp_State_265);
    enb_sinit_register_vtable_dtor(gEnbGp_State_268, gEnbData_Table_240, EnbDrawNodeSubA_Destroy, gEnbGp_State_267);
    enb_sinit_register_vtable_dtor(gEnbGhost_ZbufClearPass, kEnbTitleOverlayNode_Vtable, EnbTitleOverlayNode_Destroy, gEnbGp_State_269);
    enb_sinit_register_vtable_dtor(gEnbGhost_ZbufSetPass, kEnbTitleEffectNode_Vtable, EnbTitleEffectNode_Destroy, gEnbGp_State_271);
    enb_sinit_register_vtable_dtor(gEnbGhost_ResetGsPass, gEnbData_Table_283, EnbGhostDefaultRendererSub_Destroy, gEnbGp_State_273);
    enb_sinit_register_vtable_dtor(gEnbGp_State_291, kEnbGhostDefaultRenderer_SubVtable, EnbSceneDrawSlotB_Destroy, gEnbGp_State_282);
    enb_sinit_register_vtable_dtor(gEnbGp_State_300, kEnbSceneVmdGroup_Vtable, EnbSceneDrawSlotA_Destroy, gEnbGp_State_298);

    EnbFlickerFilterPass_Construct(gEnbGp_State_302);
    Crt_InternalHelper_103(gEnbGp_State_302, EnbFlickerFilterPass_Destroy, gEnbGp_State_301);

    enb_sinit_copy_ptmf(kEnbRoData_Table_1801, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1807, kEnbRoData_Table_240);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1808, kEnbRoData_Table_241);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1809, gEnbGp_State_41);
}

/* 0x00298C40 */
void EnbSinit_InitSceneManagerTransitions(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_1856, kEnbRoData_Table_245);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1857, kEnbRoData_Table_246);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1858, kEnbRoData_Table_247);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1859, kEnbRoData_Table_248);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1860, kEnbRoData_Table_249);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1861, kEnbRoData_Table_250);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1862, kEnbRoData_Table_251);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1863, kEnbRoData_Table_252);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1864, kEnbRoData_Table_253);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1865, gEnbGp_State_41);
}

/* 0x00298DF0 */
void EnbSinit_InitSceneMgrNullHandler(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_1866, gEnbGp_State_41);
}

/* 0x00298E20 */
void EnbSinit_InitPlayerCoordBasisVectors(void) {
    u32 *empty_scene_word = (u32 *)(void *)kEnbStr_EmptySceneName;

    kEnbRoData_Table_1873[0] = 0U;

    enb_sinit_set_vec4_slots(kEnbRoData_Table_1874, kEnbRoData_Table_1875, kEnbRoData_Table_1876, kEnbRoData_Table_1877, 0U, 0U, 0U, ENB_F32_ONE_BITS);
    enb_sinit_set_vec4_slots(kEnbRoData_Table_1878, kEnbRoData_Table_1879, kEnbRoData_Table_1880, kEnbRoData_Table_1881, 0U, ENB_F32_NEG_ONE_BITS, 0U, ENB_F32_ONE_BITS);
    enb_sinit_set_vec4_slots(kEnbRoData_Table_1882, kEnbRoData_Table_1883, kEnbRoData_Table_1884, kEnbRoData_Table_1885, 0U, ENB_F32_ONE_BITS, 0U, ENB_F32_ONE_BITS);
    enb_sinit_set_vec4_slots(kEnbRoData_Table_1886, kEnbRoData_Table_1887, kEnbRoData_Table_1888, kEnbRoData_Table_1889, 0U, 0U, ENB_F32_ONE_BITS, ENB_F32_ONE_BITS);
    enb_sinit_set_vec4_slots(kEnbRoData_Table_1890, kEnbRoData_Table_1891, kEnbRoData_Table_1892, kEnbRoData_Table_1893, 0U, 0U, ENB_F32_NEG_ONE_BITS, ENB_F32_ONE_BITS);
    enb_sinit_set_vec4_slots(kEnbRoData_Table_1894, kEnbRoData_Table_1895, kEnbRoData_Table_1896, kEnbRoData_Table_1897, ENB_F32_NEG_ONE_BITS, 0U, 0U, ENB_F32_ONE_BITS);
    enb_sinit_set_vec4_slots(kEnbRoData_Table_1898, kEnbRoData_Table_1899, kEnbRoData_Table_1900, kEnbRoData_Table_1901, ENB_F32_ONE_BITS, 0U, 0U, ENB_F32_ONE_BITS);

    enb_sinit_set_vec4_slots(empty_scene_word, kEnbRoData_Table_1903, kEnbRoData_Table_1904, kEnbRoData_Table_1905, ENB_F32_ONE_BITS, 0U, 0U, 0U);
    enb_sinit_set_vec4_slots(kEnbRoData_Table_1906, kEnbRoData_Table_1907, kEnbRoData_Table_1908, kEnbRoData_Table_1909, 0U, ENB_F32_ONE_BITS, 0U, 0U);
    enb_sinit_set_vec4_slots(kEnbRoData_Table_1910, kEnbRoData_Table_1911, kEnbRoData_Table_1912, kEnbRoData_Table_1913, 0U, 0U, ENB_F32_ONE_BITS, 0U);
    enb_sinit_set_vec4_slots(kEnbRoData_Table_1914, kEnbRoData_Table_1915, kEnbRoData_Table_1916, kEnbRoData_Table_1917, 0U, 0U, 0U, ENB_F32_ONE_BITS);
    enb_sinit_set_vec4_slots(kEnbRoData_Table_1918, kEnbRoData_Table_1919, kEnbRoData_Table_1920, kEnbRoData_Table_1921, 0U, 0U, 0U, ENB_F32_ONE_BITS);
}

/* 0x00298FC0 */
void EnbSinit_InitDocumentItemHandlers(void) {
    char tmp_name[16];

    CRT__strncpy(tmp_name, kEnbStr_ReverbDefaultEmpty, 0x0FU);
    tmp_name[15] = '\0';

    CRT__strncpy(tmp_name, kEnbStr_dummy, 0x0FU);
    tmp_name[15] = '\0';

    CRT__strncpy(gEnbBss_Buffer_44, kEnbStr_ReverbDefaultEmpty, 0x0FU);
    gEnbBss_Buffer_45 = 0U;

    CRT__strcpy(gEnbBss_Buffer_44, tmp_name);
    gEnbBss_Buffer_46 = 0;

    enb_sinit_copy_ptmf(kEnbRoData_Table_1924, kEnbRoData_Table_276);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1925, kEnbRoData_Table_277);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1926, gEnbGp_State_41);
}

/* 0x002990E0 */
void EnbSinit_InitGhostCamWaveAndNoiseLuts(void) {
    s32 i;

    for (i = 0; i < 0x401; i++) {
        f32 angle = (3.1415927f * (f32)i) / 2048.0f;
        gEnbGhostCam_WaveLut[i] = CRT__sinf(angle);
    }

    Crt_InternalHelper_103(gEnbBss_Buffer_51, EnbColorLerp_Destroy, gEnbBss_Buffer_50);
    CRT____construct_array(gEnbNoise_GrayLut, EnbScreenColor_Construct, NULL, 4, 0x100);
}

/* 0x002991A0 */
void EnbSinit_NoopStub(void) {
}

/* 0x002991B0 */
void EnbSinit_InitSceneObjCmdHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_1941, kEnbRoData_Table_289);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1942, kEnbRoData_Table_290);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1943, kEnbRoData_Table_291);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1944, kEnbRoData_Table_292);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1945, kEnbRoData_Table_293);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1946, kEnbRoData_Table_294);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1947, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1948, kEnbRoData_Table_303);
    enb_sinit_copy_ptmf(kEnbRoData_Table_1949, gEnbGp_State_41);

    enb_sinit_copy_ptmf(gEnbBss_Buffer_107, kEnbRoData_Table_333);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_108, kEnbRoData_Table_334);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_109, kEnbRoData_Table_335);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_110, kEnbRoData_Table_336);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_111, kEnbRoData_Table_337);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_112, kEnbRoData_Table_338);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_113, kEnbRoData_Table_339);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_114, kEnbRoData_Table_340);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_115, kEnbRoData_Table_341);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_116, kEnbRoData_Table_342);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_117, kEnbRoData_Table_343);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_118, kEnbRoData_Table_344);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_119, kEnbRoData_Table_345);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_120, kEnbRoData_Table_346);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_121, kEnbRoData_Table_347);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_122, kEnbRoData_Table_348);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_123, kEnbRoData_Table_349);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_124, kEnbRoData_Table_350);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_125, kEnbRoData_Table_351);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_126, kEnbRoData_Table_352);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_127, kEnbRoData_Table_353);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_128, kEnbRoData_Table_354);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_129, kEnbRoData_Table_355);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_130, kEnbRoData_Table_356);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_131, kEnbRoData_Table_357);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_132, kEnbRoData_Table_358);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_133, kEnbRoData_Table_359);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_134, kEnbRoData_Table_360);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_135, kEnbRoData_Table_361);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_136, kEnbRoData_Table_362);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_137, kEnbRoData_Table_363);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_138, kEnbRoData_Table_364);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_139, kEnbRoData_Table_365);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_140, kEnbRoData_Table_366);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_141, kEnbRoData_Table_367);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_142, kEnbRoData_Table_368);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_143, kEnbRoData_Table_369);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_144, kEnbRoData_Table_370);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_145, kEnbRoData_Table_371);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_146, kEnbRoData_Table_372);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_147, kEnbRoData_Table_373);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_148, kEnbRoData_Table_374);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_149, kEnbRoData_Table_375);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_150, kEnbRoData_Table_376);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_151, kEnbRoData_Table_377);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_152, kEnbRoData_Table_378);
}

/* 0x00299E20 */
void EnbSinit_InitShadowLightSlots(void) {
    CRT____construct_array(gEnbShadow_LightSlots, EnbShadowLightSlot_Construct, EnbShadowLightSlot_Destroy, 0x50, 4);
    Crt_InternalHelper_103(NULL, EnbShadowLightSlot_DestroyGlobalArray, gEnbBss_Buffer_153);

    gEnbBss_Buffer_155 = 0;
    gEnbVmd_SearchLightDiffR = 255.0f;
    gEnbVmd_SearchLightDiffG = 255.0f;
    gEnbVmd_SearchLightDiffB = 255.0f;
    gEnbBss_Buffer_159 = 0;
    gEnbVmd_SearchLightSpecR = 255.0f;
    gEnbVmd_SearchLightSpecG = 255.0f;
    gEnbVmd_SearchLightSpecB = 255.0f;
    gEnbBss_Buffer_163 = 0;
}

/* 0x00299EC0 */
void EnbSinit_InitWorldStepTimerAndOverlays(void) {
    EnbGhostDestructibleObj *step_timer_obj = (EnbGhostDestructibleObj *)(void *)gEnbWorld_StepTimerState;

    gEnbBss_Buffer_173 = (s32)ENB_F32_ONE_BITS;
    gEnbBss_Buffer_177 = (s32)ENB_F32_ONE_BITS;
    step_timer_obj->vtable = gEnbData_Table_258;
    EnbColorLerp_Reset((EnbColorLerpState *)(void *)gEnbWorld_StepTimerState);
    Crt_InternalHelper_103(gEnbWorld_StepTimerState, EnbGhostFilterVtableA_Destroy, gEnbBss_Buffer_178);

    gEnbGhost_OverlayOriginX = 0;
    gEnbBss_Buffer_181 = 0;
    gEnbGhost_OverlayEndX = 0;
    gEnbBss_Buffer_183 = 0;
    gEnbBss_Buffer_185 = NULL;
    CRT____construct_array(&gEnbGhost_VmdKey0ScaleA, EnbHitDebugHook_ResetScale, NULL, 0x20, 3);
}

/* 0x00299F70 */
void EnbSinit_InitScriptVmDispatchTable(void) {
    gEnbBss_Buffer_242 = 0;

    enb_sinit_copy_ptmf(gEnbBss_Buffer_243, kEnbRoData_Table_447);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_244, kEnbRoData_Table_448);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_245, kEnbRoData_Table_449);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_246, kEnbRoData_Table_450);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_247, kEnbRoData_Table_451);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_248, kEnbRoData_Table_452);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_249, kEnbRoData_Table_453);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_250, kEnbRoData_Table_454);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_251, kEnbRoData_Table_455);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_252, kEnbRoData_Table_456);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_253, kEnbRoData_Table_457);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_254, kEnbRoData_Table_458);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_255, kEnbRoData_Table_459);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_256, kEnbRoData_Table_460);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_257, kEnbRoData_Table_461);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_258, kEnbRoData_Table_462);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_259, kEnbRoData_Table_463);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_260, kEnbRoData_Table_464);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_261, kEnbRoData_Table_465);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_262, kEnbRoData_Table_466);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_263, kEnbRoData_Table_467);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_264, kEnbRoData_Table_468);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_265, kEnbRoData_Table_469);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_266, kEnbRoData_Table_470);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_267, kEnbRoData_Table_471);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_268, kEnbRoData_Table_472);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_269, kEnbRoData_Table_473);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_270, kEnbRoData_Table_474);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_271, kEnbRoData_Table_475);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_272, kEnbRoData_Table_476);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_273, kEnbRoData_Table_477);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_274, kEnbRoData_Table_478);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_275, kEnbRoData_Table_479);
}

/* 0x0029A680 */
void EnbSinit_InitVec4PoolArrays(void) {
    CRT____construct_array(gEnbBss_Buffer_276, EnbVec4_InitWOne, NULL, 0x10, 0x10);
    CRT____construct_array(gEnbBss_Buffer_277, EnbVec4_InitWOne, NULL, 0x10, 0x10);
    CRT____construct_array(gEnbBss_Buffer_278, EnbVec4_InitWOne, NULL, 0x10, 0x10);
    CRT____construct_array(gEnbBss_Buffer_279, EnbVec4_InitWOne, NULL, 0x10, 0x10);
}

/* 0x0029A720 */
void EnbSinit_InitGhostVmdCtrlAlt(void) {
    EnbGhostDestructibleObj *sentinel_obj = (EnbGhostDestructibleObj *)(void *)kEnbTypeId_DefaultSentinel;

    gEnbBss_Buffer_305 = 0;
    gEnbBss_Buffer_307 = 0;
    gEnbBss_Buffer_306 = -1;
    gEnbBss_Buffer_310 = (s32)ENB_F32_ONE_BITS;
    gEnbBss_Buffer_309 = 1U;
    sentinel_obj->vtable = gEnbData_Table_305;
    gEnbBss_Buffer_308 = 0U;
    gEnbBss_Buffer_311 = 0;
    Crt_InternalHelper_103(kEnbTypeId_DefaultSentinel, EnbGhostVmdCtrlAlt_Destroy, gEnbBss_Buffer_304);
}

/* 0x0029A790 */
void EnbSinit_InitSfxEmitterNullHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2099, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2101, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2103, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2105, gEnbGp_State_41);
}

/* 0x0029A840 */
void EnbSinit_InitSfxEmitterStepHandlers(void) {
    gEnbBss_Buffer_334 = 0;
    enb_sinit_copy_ptmf(gEnbBss_Buffer_335, kEnbRoData_Table_505);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_336, kEnbRoData_Table_506);
}

/* 0x0029A8A0 */
void EnbSinit_InitShadowMapBuffers(void) {
    s32 width = (s32)kEnbRoData_Table_525[0];
    s32 height = (s32)kEnbRoData_Table_526[0];
    s32 psm = gEnbBss_Buffer_354;
    u32 color_size;
    u32 depth_size;
    s32 color_pages;
    s32 depth_pages;
    f32 aspect;

    gEnbBss_Buffer_355 = enb_sinit_div64_ceil(width);
    color_size = EnbGs_CalcColorBufferSize((u32)width, (u32)height, (u32)psm);
    color_pages = ((s32)color_size + 0x1FFF) >> 13;
    gEnbBss_Buffer_356 = (s32)kEnbRoData_Table_527[0] + color_pages;

    depth_size = EnbGs_CalcDepthBufferSize(
        (u32)width,
        (u32)((height + 0x3F) & ~0x3F),
        kEnbRoData_Table_524[0]);
    depth_pages = ((s32)depth_size + 0x1FFF) >> 13;
    gEnbBss_Buffer_357 = gEnbBss_Buffer_356 + depth_pages;

    aspect = (f32)(s32)kEnbRoData_Table_526[0] / (f32)(s32)kEnbRoData_Table_525[0];
    memcpy(gEnbBss_Buffer_361, &aspect, sizeof(aspect));

    CRT____construct_array(gEnbBss_Buffer_363, EnbScreenColor_Construct, NULL, 4, 0x100);
}

/* 0x0029A9D0 */
void EnbSinit_InitFromLogoHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2181, kEnbRoData_Table_550);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2182, kEnbRoData_Table_551);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2183, kEnbRoData_Table_552);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2184, kEnbRoData_Table_553);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2185, gEnbGp_State_41);
}

/* 0x0029AAA0 */
void EnbSinit_InitMainGameSceneHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2189, kEnbRoData_Table_554);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2190, kEnbRoData_Table_555);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2191, kEnbRoData_Table_556);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2192, kEnbRoData_Table_557);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2193, kEnbRoData_Table_558);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2194, kEnbRoData_Table_559);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2195, kEnbRoData_Table_560);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2196, kEnbRoData_Table_561);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2197, kEnbRoData_Table_562);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2198, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2200, kEnbRoData_Table_567);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2201, kEnbRoData_Table_568);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2202, kEnbRoData_Table_569);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2203, kEnbRoData_Table_570);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2204, kEnbRoData_Table_571);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2205, kEnbRoData_Table_572);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2206, kEnbRoData_Table_573);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2207, kEnbRoData_Table_574);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2208, kEnbRoData_Table_575);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2209, kEnbRoData_Table_576);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2210, kEnbRoData_Table_577);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2211, kEnbRoData_Table_578);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2212, kEnbRoData_Table_579);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2213, kEnbRoData_Table_580);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2214, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2216, kEnbRoData_Table_585);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2217, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2219, kEnbRoData_Table_586);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2220, kEnbRoData_Table_587);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2221, kEnbRoData_Table_588);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2222, kEnbRoData_Table_589);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2223, kEnbRoData_Table_590);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2224, kEnbRoData_Table_591);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2225, kEnbRoData_Table_592);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2226, kEnbRoData_Table_593);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2227, kEnbRoData_Table_594);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2228, kEnbRoData_Table_595);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2229, kEnbRoData_Table_596);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2230, kEnbRoData_Table_597);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2231, kEnbRoData_Table_598);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2232, kEnbRoData_Table_599);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2233, kEnbRoData_Table_600);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2234, kEnbRoData_Table_601);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2235, kEnbRoData_Table_602);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2236, kEnbRoData_Table_603);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2237, gEnbGp_State_41);
}

/* 0x0029B4D0 */
void EnbSinit_InitTitleSceneHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2259, kEnbRoData_Table_613);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2260, kEnbRoData_Table_614);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2261, kEnbRoData_Table_615);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2262, kEnbRoData_Table_616);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2263, kEnbRoData_Table_617);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2264, kEnbRoData_Table_618);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2265, kEnbRoData_Table_619);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2266, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2268, kEnbRoData_Table_621);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2269, kEnbRoData_Table_622);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2270, gEnbGp_State_41);
}

/* 0x0029B6D0 */
void EnbSinit_InitRightAngleCosThreshold(void) {
    f32 cos_val = CRT__cosf(90.0f * kEnbMath_DegToRadF32);
    u32 cos_bits;

    memcpy(&cos_bits, &cos_val, sizeof(cos_bits));
    cos_bits &= 0x7FFFFFFFU;
    memcpy(&gEnbBss_Buffer_374, &cos_bits, sizeof(gEnbBss_Buffer_374));
}

/* 0x0029B740 */
void EnbSinit_InitMapObjScriptHandlers(void) {
    char formatted_16[16];
    EnbName32 formatted_32;

    EnbTaskList_FormatName16(formatted_16, kEnbStr_DUMMY_2);
    enb_sinit_copy_formatted_bytes((u32 *)(void *)kEnbRoData_Table_624, formatted_16, 0x10U);

    EnbName32_FormatArg(&formatted_32, (const char *)kEnbRoData_Table_2276);
    enb_sinit_copy_formatted_bytes((u32 *)(void *)kEnbRoData_Table_625, formatted_32.text, 0x20U);

    enb_sinit_init_unit_w_vec4(kEnbRoData_Table_626);
    memset(kEnbRoData_Table_627, 0, ENB_PTMF_SIZE_BYTES);

    enb_sinit_copy_ptmf(kEnbRoData_Table_2274, gEnbGp_State_41);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_421, kEnbRoData_Table_654);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_422, kEnbRoData_Table_655);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_423, kEnbRoData_Table_656);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_424, kEnbRoData_Table_657);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_425, kEnbRoData_Table_658);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_426, kEnbRoData_Table_659);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_427, kEnbRoData_Table_660);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_428, kEnbRoData_Table_661);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_429, kEnbRoData_Table_662);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_430, kEnbRoData_Table_663);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_431, kEnbRoData_Table_664);
}

/* 0x0029BA50 */
void EnbSinit_InitItemInspectHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2278, kEnbRoData_Table_669);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2279, kEnbRoData_Table_670);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2280, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2282, kEnbRoData_Table_671);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2283, gEnbGp_State_41);
}

/* 0x0029BB40 */
void EnbSinit_InitMainMenuSceneHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2305, kEnbRoData_Table_697);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2306, kEnbRoData_Table_698);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2307, kEnbRoData_Table_699);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2308, kEnbRoData_Table_700);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2309, kEnbRoData_Table_701);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2310, kEnbRoData_Table_702);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2311, kEnbRoData_Table_703);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2312, gEnbGp_State_41);
}

/* 0x0029BC90 */
void EnbSinit_InitMenuDataNullHandler(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2319, gEnbGp_State_41);
}

/* 0x0029BCC0 */
void EnbSinit_InitMenuListNullHandler(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2323, gEnbGp_State_41);
}
