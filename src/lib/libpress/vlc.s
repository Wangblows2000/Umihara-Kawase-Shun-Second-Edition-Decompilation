# libpress vlc.obj: Huffman decoder for MDEC bitstreams (.BS version 2 and 3)

.include "macro.inc"

.set noat
.set noreorder

.section .text, "ax"

# Special codes in the decoded AC tables and in the output
.set MDEC_EOB, 0xFE00               # end of block
.set MDEC_ESC, 0x7C1F               # escape: the next 16 bits are a raw code

# Decoder state kept between calls (vlc_state)
.set VLC_SRC, 0x00
.set VLC_DST, 0x04
.set VLC_BITS, 0x08
.set VLC_USED, 0x0C
.set VLC_QUANT, 0x10
.set VLC_BLOCK, 0x14
.set VLC_DC_CR, 0x18
.set VLC_DC_CB, 0x1C
.set VLC_DC_Y, 0x20

# int DecDCTvlcSize(int size): sets how many words one DecDCTvlc call may
# decode (0 = no limit) and returns the old value (in halfwords)
glabel DecDCTvlcSize
    la      $t0, vlc_size
    addi    $at, $a0, -1
    blez    $at, .Lno_limit
     lw     $v0, 0($t0)
    sll     $at, $a0, 1
    jr      $ra
     sw     $at, 0($t0)
.Lno_limit:
    li      $at, 0xFFFFFF
    jr      $ra
     sw     $at, 0($t0)
endlabel DecDCTvlcSize

# Drops the bits counted in $v1 above 16: loads the next halfword behind them.
#   $v0 = bit buffer, $v1 = bits used, $a0 = source
.macro refill tmp, label
    andi    $at, $v1, 0x10
    beqz    $at, \label
     andi   $v1, $v1, 0xF
    lhu     \tmp, 0($a0)
    addi    $a0, $a0, 2
    sllv    \tmp, \tmp, $v1
    or      $v0, $v0, \tmp
\label:
.endm

# int DecDCTvlc(u_long *bs, u_long *buf): decodes a bitstream to MDEC run-level
# codes. bs == 0 continues the previous call. Returns 1 if the size limit
# stopped it, 0 when the frame is complete.
#
#   $a0 source            $a1 destination      $a2 AC table, $a3 long AC table
#   $v0 bit buffer        $v1 bits used        $t4 quantizer << 10
#   $t5 block: 0 = version 2, 1 Cr, 2 Cb, 3-6 Y
#   $t6 end of this call  $t7, $t8, $t9 last DC of Cr, Cb, Y
glabel DecDCTvlc
    la      $t0, vlc_size
    la      $a2, vlc_ac_table
    la      $a3, vlc_ac_table_long
    bnez    $a0, .Lnew_frame
     lw     $t1, 0($t0)
    la      $t0, vlc_state
    lw      $a0, VLC_SRC($t0)
    lw      $a1, VLC_DST($t0)
    lw      $v0, VLC_BITS($t0)
    lw      $v1, VLC_USED($t0)
    lw      $t4, VLC_QUANT($t0)
    lw      $t5, VLC_BLOCK($t0)
    lw      $t7, VLC_DC_CR($t0)
    lw      $t8, VLC_DC_CB($t0)
    lw      $t9, VLC_DC_Y($t0)
    add     $t1, $t1, $t1
    b       .Lac_code
     add    $t6, $a1, $t1

.Lnew_frame:
    add     $t5, $zero, $zero
    add     $t7, $zero, $zero
    add     $t8, $zero, $zero
    add     $t9, $zero, $zero
    add     $t1, $t1, $t1
    add     $t6, $a1, $t1
    lw      $t1, 0($a0)             # MDEC command with the output length
    lhu     $t4, 4($a0)             # quantizer
    lhu     $t2, 6($a0)             # bitstream version
    lhu     $v0, 8($a0)
    lhu     $v1, 0xA($a0)
    addi    $t2, $t2, -3
    bltz    $t2, .Lversion2
     sll    $t4, $t4, 10
    addi    $t5, $zero, 1           # version 3: DC values are delta coded
.Lversion2:
    addi    $a0, $a0, 0xC
    sll     $v0, $v0, 16
    or      $v0, $v0, $v1
    or      $v1, $zero, $zero
    sw      $t1, 0($a1)
    andi    $t1, $t1, 0xFFFF
    sll     $t1, $t1, 2
    addiu   $t1, $t1, 4
    add     $t1, $t1, $a1
    la      $t0, vlc_out_end         # end of the output buffer
    sw      $t1, 0($t0)
    addi    $a1, $a1, 2

# DC coefficient of the next block
.Lblock:
    beqz    $t5, .Ldc_raw
     srl    $t0, $v0, 22
    xori    $at, $t0, 0x3FF
    beqz    $at, .Lend_of_frame
     addi   $a1, $a1, 2
    addi    $at, $t5, -3
    bltz    $at, .Ldc_table
     addi   $at, $a2, -0x400        # chrominance DC table
    addi    $at, $at, -0x400        # luminance DC table
.Ldc_table:
    srl     $t0, $v0, 24
    sll     $t0, $t0, 2
    add     $t0, $t0, $at
    lhu     $t1, 0($t0)             # code length
    lhu     $t2, 2($t0)             # number of value bits
    and     $t0, $zero, $zero
    beqz    $t2, .Ldc_delta
     sllv   $v0, $v0, $t1
    addi    $at, $zero, 32
    sub     $at, $at, $t2
    srlv    $t0, $v0, $at
    bltz    $v0, .Ldc_positive
     sllv   $v0, $v0, $t2
    addi    $t3, $zero, -1
    srlv    $t3, $t3, $at
    sub     $t0, $t0, $t3
.Ldc_positive:
    add     $v1, $v1, $t2
.Ldc_delta:
    add     $v1, $v1, $t1
    refill  $t1, .Ldc_predict
    addi    $at, $t5, -2
    bgtz    $at, .Ldc_y
     add    $t1, $t9, $t0
    beqz    $at, .Ldc_cb
     add    $t1, $t8, $t0
    add     $t1, $t7, $t0
    b       .Ldc_store
     add    $t7, $t7, $t0
.Ldc_cb:
    b       .Ldc_store
     add    $t8, $t8, $t0
.Ldc_y:
    add     $t9, $t9, $t0
.Ldc_store:
    sll     $t1, $t1, 2
    andi    $t1, $t1, 0x3FF
    or      $t1, $t4, $t1
    addi    $t5, $t5, 1
    addi    $at, $t5, -7
    bnez    $at, .Lcheck_limit
     sh     $t1, 0($a1)
    b       .Lcheck_limit
     addi   $t5, $t5, -6            # back to Cr of the next macroblock

.Ldc_raw:
    xori    $at, $t0, 0x1FF
    beqz    $at, .Lend_of_frame
     addi   $a1, $a1, 2
    sll     $v0, $v0, 10
    addi    $v1, $v1, 10
    refill  $t1, .Ldc_raw_store
    or      $t0, $t4, $t0
    sh      $t0, 0($a1)

.Lcheck_limit:
    subu    $at, $a1, $t6
    bgez    $at, .Lsuspend
     addi   $a1, $a1, 2

# AC coefficients: 13 bits index a table of up to three codes, longer codes
# are looked up in the second table with the 9 bits after the first 8
.Lac_code:
    srl     $t0, $v0, 19
    sll     $t0, $t0, 3
    add     $t0, $t0, $a2
    lw      $t1, 0($t0)
    nop
    bnez    $t1, .Lac_short
     andi   $at, $t1, 0xFF          # code length
    sll     $v0, $v0, 8
    addi    $v1, $v1, 8
    refill  $t0, .Lac_long
    srl     $t0, $v0, 23
    sll     $t0, $t0, 2
    add     $t0, $t0, $a3
    lw      $t1, 0($t0)
    add     $t3, $zero, $zero
    b       .Lac_drop
     andi   $at, $t1, 0xFF
.Lac_short:
    lw      $t3, 4($t0)             # second and third code
.Lac_drop:
    sllv    $v0, $v0, $at
    add     $v1, $v1, $at
    refill  $t0, .Lac_first
    srl     $t1, $t1, 16
    xori    $at, $t1, MDEC_ESC
    beqz    $at, .Lescape
     xori   $at, $t1, MDEC_EOB
    beqz    $at, .Lblock
     sh     $t1, 0($a1)
    beqz    $t3, .Lac_code
     addi   $a1, $a1, 2
    andi    $t2, $t3, 0xFFFF
    xori    $at, $t2, MDEC_ESC
    beqz    $at, .Lescape
     xori   $at, $t2, MDEC_EOB
    beqz    $at, .Lblock
     sh     $t2, 0($a1)
    srl     $t2, $t3, 16
    beqz    $t2, .Lac_code
     addi   $a1, $a1, 2
    xori    $at, $t2, MDEC_ESC
    beqz    $at, .Lescape
     xori   $at, $t2, MDEC_EOB
    beqz    $at, .Lblock
     sh     $t2, 0($a1)
    b       .Lac_code
     addi   $a1, $a1, 2

.Lescape:
    srl     $t0, $v0, 16
    sh      $t0, 0($a1)
    addi    $a1, $a1, 2
    lhu     $t0, 0($a0)
    addi    $a0, $a0, 2
    sll     $v0, $v0, 16
    sllv    $t0, $t0, $v1
    b       .Lac_code
     or     $v0, $v0, $t0

# Pads the output buffer with end-of-block codes
.Lend_of_frame:
    la      $t0, vlc_out_end
    lw      $t1, 0($t0)
    ori     $t0, $zero, MDEC_EOB
.Lpad:
    subu    $at, $a1, $t1
    bgez    $at, .Lframe_done
     nop
    sh      $t0, 0($a1)
    b       .Lpad
     addi   $a1, $a1, 2
.Lframe_done:
    jr      $ra
     add    $v0, $zero, $zero

.Lsuspend:
    la      $t0, vlc_state
    sw      $a0, VLC_SRC($t0)
    sw      $a1, VLC_DST($t0)
    sw      $v0, VLC_BITS($t0)
    sw      $v1, VLC_USED($t0)
    sw      $t4, VLC_QUANT($t0)
    sw      $t5, VLC_BLOCK($t0)
    sw      $t7, VLC_DC_CR($t0)
    sw      $t8, VLC_DC_CB($t0)
    sw      $t9, VLC_DC_Y($t0)
    jr      $ra
     addi   $v0, $zero, 1
endlabel DecDCTvlc
