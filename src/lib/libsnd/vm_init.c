#include "libsnd/libsnd_int.h"

/* _SsVmInit */
extern short _svm_damper;      /* _svm_rr_add */
extern char _svm_malloc_table[];     /* SPU malloc table */
extern short _svm_sreg_buf[];    /* _svm_sreg_buf */
extern u_char _svm_sreg_dirty[];   /* _svm_sreg_dirty */
extern u_short _svm_vab_count;
extern u_char _svm_vab_used[];   /* _svm_vab_used */
extern char spuVmMaxVoice;       /* spuVmMaxVoice */
extern SpuReverbAttr _svm_rattr; /* _svm_rattr */
extern short _svm_okon1;
extern short _svm_okon2;
extern short _svm_okof1;
extern short _svm_orev1;
extern short _svm_orev2;
extern short _svm_onos1;
extern short _svm_onos2;
extern char _svm_auto_kof_mode;
extern short _svm_stereo_mono;
extern long _svm_vab_not_send_size;
extern short kMaxPrograms;
void _spu_setInTransfer(long flag);             /* _spu_setInTransfer */
long SpuInitMalloc(long num, char *top);   /* SpuInitMalloc */
void SpuSetVoiceAttr(SpuVoiceAttr *attr);    /* SpuSetVoiceAttr */
void _SsVmKeyOffNow(long flag);
void _SsVmFlush(void);                  /* _SsVmFlush */

void _SsVmInit(char voice_count)
{
    u_short i;
    long n;
    SpuVoiceAttr attr;

    _spu_setInTransfer(0);
    _svm_damper = 0;
    SpuInitMalloc(32, _svm_malloc_table);
    for (i = 0; i < 0xC0; i++) {
        _svm_sreg_buf[i] = 0;
    }
    for (i = 0; i < 24; i++) {
        _svm_sreg_dirty[i] = 0;
    }
    _svm_vab_count = 0;
    for (i = 0; i < 16; i++) {
        _svm_vab_used[i] = 0;
    }
    n = voice_count;
    if (n < 0 || n >= 24) {
        spuVmMaxVoice = 24;
    } else {
        spuVmMaxVoice = n;
    }
    attr.mask = 0x60093;
    attr.pitch = 0x1000;
    attr.addr = 0x1000;
    attr.volume.left = 0;
    attr.volume.right = 0;
    attr.adsr1 = 0x80FF;
    attr.adsr2 = 0x4000;
    for (i = 0; i < spuVmMaxVoice; i++) {
        _svm_voice[i].unk2 = 24;
        _svm_voice[i].unk0 = 0xFF;
        _svm_voice[i].unk1D = 0;
        _svm_voice[i].unk4 = 0;
        _svm_voice[i].unk6 = 0;
        _svm_voice[i].seq_sep_no = -1;
        _svm_voice[i].prog = 0;
        _svm_voice[i].pg = 0;
        _svm_voice[i].tone = 0xFF;
        _svm_voice[i].vol = 0;
        _svm_voice[i].channel = 0;
        _svm_voice[i].pan = 64;
        _svm_voice[i].unk36 = 0;
        _svm_voice[i].unk1E = 0;
        _svm_voice[i].unk20 = 0;
        _svm_voice[i].unk22 = 0;
        _svm_voice[i].unk24 = 0;
        _svm_voice[i].unk2A = 0;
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
    _svm_rattr.mode = 0;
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
    kMaxPrograms = 0x80;
    _SsVmFlush();
}

/* SpuInitMalloc */
long SpuInitMalloc(long num, char *top)
{
    if (num > 0) {
        ((SPU_MALLOC *)top)->addr = 0x40001010;
        _spu_memList = (SPU_MALLOC *)top;
        _spu_AllocLastNum = 0;
        _spu_AllocBlockNum = num;
        ((SPU_MALLOC *)top)->size = (0x10000 << _spu_mem_mode_plus) - 0x1010;
        return num;
    }
    return 0;
}
