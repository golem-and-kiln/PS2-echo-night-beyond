/* Shared global state and read-only data tables for Echo Night - Beyond. */

#include "common.h"
#include "globals.h"
#include "game_protos.h"

const u32 kEnbSpriteDrawConfig_Vtable[8] = {0U};
const u32 kEnbBaseSceneObject_Vtable[8] = {0U};
const u32 kEnbSceneLinkCursor_Vtable[8] = {0U};
const u32 kEnbParticlePoolController_Vtable[8] = {0U};
const u32 kEnbSingletonController_Vtable[8] = {0U};
const u32 kEnbAudioChannelAdapter_Vtable[8] = {0U};
const u32 kEnbRenderChainBinding_PrimaryVtable[8] = {0U};
const u32 kEnbRenderChainBinding_SecondaryVtable[8] = {0U};
const u32 kEnbInlineByteStream_Vtable[8] = {0U};
const u32 kEnbTaggedTaskDescriptor_Vtable[8] = {0U};
const u32 kEnbSceneSlotAccessor_Vtable[8] = {0U};
const uptr kEnbVtable_Class150[4] = {0U};

const EnbMemoryHeapVtable kEnbMemoryHeap_Vtable = {
    0U,
    0U,
    EnbMemoryHeap_Destroy,
    EnbMemoryHeap_Alloc,
    EnbMemoryHeap_AllocAligned,
    EnbMemoryHeap_AllocTop,
    EnbMemoryHeap_AllocAlignedTop,
    EnbMemoryHeap_FreeBlock,
    EnbMemoryHeap_OpNewThunk,
    EnbMemoryHeap_OpDeleteThunk,
};

const EnbMemoryHeapVtable kEnbDefaultHeap_Vtable = {
    0U,
    0U,
    EnbDefaultHeap_Destroy,
    EnbMemoryHeap_Alloc,
    EnbMemoryHeap_AllocAligned,
    EnbMemoryHeap_AllocTop,
    EnbMemoryHeap_AllocAlignedTop,
    EnbMemoryHeap_FreeBlock,
    EnbMemoryHeap_OpNewThunk,
    EnbMemoryHeap_OpDeleteThunk,
};

const EnbMemoryHeapVtable kEnbSceneHeap_Vtable = {
    0U,
    0U,
    EnbSceneHeap_Destroy,
    EnbSceneHeap_Alloc,
    EnbSceneHeap_AllocAligned,
    EnbMemoryHeap_AllocTop,
    EnbMemoryHeap_AllocAlignedTop,
    EnbMemoryHeap_FreeBlock,
    EnbMemoryHeap_OpNewThunk,
    EnbMemoryHeap_OpDeleteThunk,
};

const EnbMemoryHeapVtable kEnbStackHeap_Vtable = {
    0U,
    0U,
    EnbStackHeap_Destroy,
    EnbStackHeap_Alloc,
    EnbStackHeap_AllocAligned,
    EnbMemoryHeap_AllocTop,
    EnbMemoryHeap_AllocAlignedTop,
    EnbStackHeap_FreeBlock,
    EnbStackHeap_OpNewThunk,
    EnbStackHeap_OpDeleteThunk,
};

const EnbOwnedMemBufVtable kEnbOwnedMemBuf_Vtable = {
    0U,
    0U,
    EnbOwnedMemBuf_Destroy,
    EnbOwnedMemBuf_AllocSceneBlock,
    EnbOwnedMemBuf_FreeSceneBlock,
};

const EnbOwnedMemBufVtable kEnbScratchMemBuf_Vtable = {
    0U,
    0U,
    EnbScratchMemBuf_Destroy,
    EnbScratchMemBuf_AllocThunk,
    EnbScratchMemBuf_FreeThunk,
};

const EnbContainerVtable kEnbHeapSlotList_Vtable = {
    0U,
    0U,
    EnbHeapSlotList_Destroy,
};

const EnbContainerVtable kEnbDynArrayName32_Vtable = {
    0U,
    0U,
    EnbDynArrayName32_Destroy,
};

const EnbContainerVtable kEnbArrayStorageName32_Vtable = {
    0U,
    0U,
    EnbArrayStorageName32_DestroyFree,
};

const EnbContainerVtable kEnbDynArrayPtr_Vtable = {
    0U,
    0U,
    EnbDynArrayPtr_Destroy,
};

const EnbContainerVtable kEnbDynArrayS32_Vtable = {
    0U,
    0U,
    EnbDynArrayS32_Destroy,
};

const EnbContainerVtable kEnbArrayStorageS32_Vtable = {
    0U,
    0U,
    EnbArrayStorageS32_BaseDestroy,
};

const EnbContainerVtable kEnbArrayStoragePtr_Vtable = {
    0U,
    0U,
    EnbArrayStoragePtr_BaseDestroy,
};

const EnbSoundControllerVtable kEnbSoundController_Vtable = {
    0U,
    0U,
    EnbSoundController_Destroy,
    0U,
};

const EnbSoundSystemVtable kEnbSoundSystem_Vtable = {
    0U,
    0U,
    EnbSoundSystem_Destroy,
    0U,
};

const EnbStreamAudioPlayerVtable kEnbStreamAudioPlayer_Vtable = {
    0U,
    0U,
    EnbStreamAudioPlayer_Destroy,
    0U,
};

const EnbPadManagerVtable kEnbPadManager_Vtable = { 0U, 0U, EnbPadManager_Destroy, NULL, NULL, NULL };
