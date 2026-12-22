/* libsnd vm_init.c: _SsVmInit, and SpuInitMalloc of libspu */

#include "libsnd/libsnd_int.h"

#define SVM_MALLOC_NUM 32
extern char _svm_malloc_table[]; /* for SpuInitMalloc, SVM_MALLOC_NUM blocks */

/* Resets the voice manager; it uses the first voices (1-24) */
void _SsVmInit(char voices)
{
    u_short i;
    long n;
    SpuVoiceAttr attr;

    _spu_setInTransfer(0);
    _svm_damper = 0;
    SpuInitMalloc(SVM_MALLOC_NUM, _svm_malloc_table);
    for (i = 0; i < 24 * 8; i++) {
        _svm_sreg_buf[i] = 0;
    }
    for (i = 0; i < 24; i++) {
        _svm_sreg_dirty[i] = 0;
    }
    _svm_vab_count = 0;
    for (i = 0; i < SVM_VAB_MAX; i++) {
        _svm_vab_used[i] = 0;
    }
    n = voices;
    if (n < 0 || n >= 24) {
        spuVmMaxVoice = 24;
    } else {
        spuVmMaxVoice = n;
    }
    attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_WDSA | SPU_VOICE_ADSR_ADSR1
                | SPU_VOICE_ADSR_ADSR2;
    attr.pitch = 0x1000;
    attr.addr = 0x1000; /* _spu_dummy */
    attr.volume.left = 0;
    attr.volume.right = 0;
    attr.adsr1 = 0x80FF;
    attr.adsr2 = 0x4000;
    for (i = 0; i < spuVmMaxVoice; i++) {
        _svm_voice[i].age = 24;
        _svm_voice[i].vag = VAG_NOISE;
        _svm_voice[i].keystat = 0;
        _svm_voice[i].pitch = 0;
        _svm_voice[i].envx = 0;
        _svm_voice[i].seq_sep_no = -1;
        _svm_voice[i].prog = 0;
        _svm_voice[i].fake_prog = 0;
        _svm_voice[i].tone = 0xFF;
        _svm_voice[i].vol = 0;
        _svm_voice[i].channel = 0;
        _svm_voice[i].pan = 64;
        _svm_voice[i].note_vol = 0;
        _svm_voice[i].auto_vol = 0;
        _svm_voice[i].unk20 = 0;
        _svm_voice[i].unk22 = 0;
        _svm_voice[i].unk24 = 0;
        _svm_voice[i].auto_pan = 0;
        _svm_voice[i].unk2C = 0;
        _svm_voice[i].unk2E = 0;
        _svm_voice[i].unk30 = 0;
        _svm_voice[i].unk32 = 0;
        _svm_voice[i].unk26 = 0;
        attr.voice = 1 << i;
        SpuSetVoiceAttr(&attr);
        _svm_cur.voice = i;
        _SsVmKeyOffNow(1);
    }
    _svm_rattr.mask = 0;
    _svm_rattr.depth.left = 0x3FFF;
    _svm_rattr.depth.right = 0x3FFF;
    _svm_rattr.mode = SPU_REV_MODE_OFF;
    _svm_okon1 = 0;
    _svm_okon2 = 0;
    _svm_okof1 = 0;
    _svm_orev1 = 0;
    _svm_orev2 = 0;
    _svm_onos1 = 0;
    _svm_onos2 = 0;
    _svm_auto_kof_mode = 0;
    _svm_stereo_mono = 0;
    _svm_vab_not_send_size = 0;
    kMaxPrograms = 128;
    _SsVmFlush();
}

/* Sets up the list top for num blocks of sound memory; returns num, or 0 */
long SpuInitMalloc(long num, char *top)
{
    if (num > 0) {
        ((SPU_MALLOC *)top)->addr = SPU_BLOCK_LAST | SPU_MEM_START;
        _spu_memList = (SPU_MALLOC *)top;
        _spu_AllocLastNum = 0;
        _spu_AllocBlockNum = num;
        ((SPU_MALLOC *)top)->size = (0x10000 << _spu_mem_mode_plus) - SPU_MEM_START;
        return num;
    }
    return 0;
}
