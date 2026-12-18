/* Collision hit-model BSP loader, pointer relocator, and tri-plane axis sorter. */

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
#include "field/hit_model_load.h"

static void enb_hit_reloc_subtree_slots(EnbHitBspNode *sub_node, void *reloc_base) {
    EnbHitBspSlot_RelocateIfSet(&sub_node->right_raw, reloc_base);
    EnbHitBspSlot_RelocateIfSet(&sub_node->extra_raw, reloc_base);
    EnbHitBspSlot_RelocateIfSet(&sub_node->next_raw, reloc_base);
    if (sub_node->right != NULL) {
        EnbHitBsp_RelocateNodes(sub_node->right, reloc_base);
    }
    if (sub_node->extra != NULL) {
        EnbHitBsp_RelocateNodes(sub_node->extra, reloc_base);
    }
}

s32 EnbHitBsp_RelocateNodes(EnbHitBspNode *node, void *reloc_base) {
    EnbHitBspNode *right_child;
    EnbHitBspNode *extra_child;

    if (node->right != NULL) {
        node->right = EnbHitModel_RelocOffsetPtr(node->right, reloc_base);
    }
    if (node->extra != NULL) {
        node->extra = EnbHitModel_RelocOffsetPtr(node->extra, reloc_base);
    }
    if (node->next_0c != NULL) {
        node->next_0c = EnbHitModel_RelocOffsetPtr(node->next_0c, reloc_base);
    }

    right_child = node->right;
    if (right_child != NULL) {
        if (right_child->right != NULL) {
            right_child->right = EnbHitModel_RelocOffsetPtr(right_child->right, reloc_base);
        }
        if (right_child->extra != NULL) {
            right_child->extra = EnbHitModel_RelocOffsetPtr(right_child->extra, reloc_base);
        }
        if (right_child->next_0c != NULL) {
            right_child->next_0c = EnbHitModel_RelocOffsetPtr(right_child->next_0c, reloc_base);
        }
        if (right_child->right != NULL) {
            enb_hit_reloc_subtree_slots(right_child->right, reloc_base);
        }
        if (right_child->extra != NULL) {
            enb_hit_reloc_subtree_slots(right_child->extra, reloc_base);
        }
    }

    extra_child = node->extra;
    if (extra_child != NULL) {
        if (extra_child->right != NULL) {
            extra_child->right = EnbHitModel_RelocOffsetPtr(extra_child->right, reloc_base);
        }
        if (extra_child->extra != NULL) {
            extra_child->extra = EnbHitModel_RelocOffsetPtr(extra_child->extra, reloc_base);
        }
        if (extra_child->next_0c != NULL) {
            extra_child->next_0c = EnbHitModel_RelocOffsetPtr(extra_child->next_0c, reloc_base);
        }
        if (extra_child->right != NULL) {
            enb_hit_reloc_subtree_slots(extra_child->right, reloc_base);
        }
        if (extra_child->extra != NULL) {
            enb_hit_reloc_subtree_slots(extra_child->extra, reloc_base);
        }
    }

    return 1;
}

void *EnbHitBspSlot_RelocateIfSet(void **slot_ptr, void *reloc_base) {
    u8 *base_bytes = reloc_base;

    if (*slot_ptr != NULL) {
        *slot_ptr = base_bytes + (uptr)(*slot_ptr);
    }
    return *slot_ptr;
}

void *EnbHitModel_RelocOffsetPtr(const void *offset_as_ptr, void *reloc_base) {
    u8 *base_bytes = reloc_base;
    return base_bytes + (uptr)offset_as_ptr;
}

s32 EnbHitModel_RelocateAndPrepare(EnbHitModelHeader *hit) {
    s32 i;

    if (hit->relocated != 0U) {
        return 1;
    }
    if (hit->magic != 0x10000605U) {
        return 0;
    }

    if (hit->materials != NULL) {
        hit->materials = EnbHitModel_RelocOffsetPtr(hit->materials, hit);
    }
    if (hit->meshes != NULL) {
        hit->meshes = EnbHitModel_RelocOffsetPtr(hit->meshes, hit);
    }

    for (i = 0; i < hit->material_count; i++) {
        EnbHitMaterial *mat = &hit->materials[i];
        if (mat->surface.name_ptr != NULL) {
            mat->surface.name_ptr = EnbHitModel_RelocOffsetPtr(mat->surface.name_ptr, hit);
        }
        if (mat->event_info.event_str != NULL) {
            mat->event_info.event_str = EnbHitModel_RelocOffsetPtr(mat->event_info.event_str, hit);
        }
    }

    for (i = 0; i < hit->material_count; i++) {
        EnbHitMaterial *mat = &hit->materials[i];
        const char *surf_name = mat->surface.name_ptr;
        u32 found_id = 0U;
        u32 j;
        s32 parsed_event_id = -1;

        for (j = 0U; j < 10U; j++) {
            if (SCE__strcasecmp(kEnbHit_SurfaceTm2Names[j], surf_name) == 0) {
                found_id = j;
                break;
            }
        }
        mat->surface.surface_id = found_id;

        if (mat->event_info.event_str != NULL &&
            SCE__sscanf(mat->event_info.event_str, kEnbStr_event_02d, &parsed_event_id) != 0) {
            mat->event_info.event_id = parsed_event_id;
        } else {
            mat->event_info.event_id = -1;
        }
    }

    for (i = 0; i < hit->mesh_count; i++) {
        EnbHitMesh *mesh = &hit->meshes[i];
        s32 p;

        if (mesh->bsp_root == NULL) {
            continue;
        }
        mesh->bsp_root = EnbHitModel_RelocOffsetPtr(mesh->bsp_root, hit);
        if (mesh->verts != NULL) {
            mesh->verts = EnbHitModel_RelocOffsetPtr(mesh->verts, hit);
        }
        if (mesh->planes != NULL) {
            mesh->planes = EnbHitModel_RelocOffsetPtr(mesh->planes, hit);
        }
        if (mesh->colors != NULL) {
            mesh->colors = EnbHitModel_RelocOffsetPtr(mesh->colors, hit);
        }

        EnbHitBsp_RelocateNodes(mesh->bsp_root, hit);

        for (p = 0; p < mesh->plane_count; p++) {
            EnbHitNormalPlane *plane = &mesh->planes[p];
            f32 ax = ABS(plane->normal_vec.x);
            f32 ay = ABS(plane->normal_vec.y);
            f32 az = ABS(plane->normal_vec.z);

            if (az <= ax) {
                if (ay <= ax) {
                    plane->axis_perm[0] = 1U;
                    plane->axis_perm[1] = 2U;
                    plane->axis_perm[2] = 0U;
                } else {
                    plane->axis_perm[0] = 0U;
                    plane->axis_perm[1] = 1U;
                    plane->axis_perm[2] = 2U;
                }
                plane->axis_perm[3] = 0U;
            } else {
                if (ay <= az) {
                    plane->axis_perm[0] = 1U;
                    plane->axis_perm[1] = 2U;
                    plane->axis_perm[2] = 0U;
                } else {
                    plane->axis_perm[0] = 2U;
                    plane->axis_perm[1] = 0U;
                    plane->axis_perm[2] = 1U;
                }
                plane->axis_perm[3] = 1U;
            }
        }
    }

    return 1;
}
