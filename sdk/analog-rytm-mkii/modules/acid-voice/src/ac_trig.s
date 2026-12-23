        | SPDX-License-Identifier: GPL-3.0-or-later
        | ------------------------------------------------------------------
        | ac_trig_fire: site 0x4009b082 in trig_fire, where it stores the trig's
        | final flag word (accent, slide, after every module's change) into the
        | trig's record. Only a trig that plays gets here: lock trigs and failed
        | conditions leave earlier. Keeps the word for the track in ac_trig and
        | counts it, for the next trig's slide below. trig_fire runs a step ahead
        | of the trig's sound, so the voice's hit takes its flags from stock's
        | playing-trig word instead (machine.c).
        |
        | On a track playing SY ACID 303 or SY ACID VCF, a slide trig's length becomes 128 steps, as a
        | 303 holds its gate through a slide: the AMP (HLD 0 follows the length) stays open until
        | the next trig, which slides and brings its own. Stock's length is
        | the word at a1, which the instruction after the site stores.
        |
        | On SY ACID VCF's track, the trig after a slide trig loses the filter envelope's trig (the
        | word's bit 9, TRIG page ENV, which stock tests at 0x401210fa before it restarts the
        | envelope), so the analog filter's envelope runs on through the slide as a 303's does.
        | "After" is the track's last trig that played, however long ago.
        |
        | In: d2 the flags, d5 the slide's rate, a4 the record, a1 the length's
        | table entry, the track at 92(%sp) (trig_fire's first argument). d0
        | holds a value stock tests after the site: kept, as is every register.
        | ------------------------------------------------------------------
        .equ    RESUME, 0x4009b08a                | move.l (%a1),32(%a4): the length
        .equ    RESUME_LENGTH_SET, 0x4009b08e
        .equ    SLIDE_LENGTH, 345600000           | 128 steps, stock's longest finite length
        .equ    TRACKS, 16
        .equ    MACHINE_TRACKS, 12
        .equ    TRACK_MACHINE, 0x8000ea00         | each track's machine, a byte (the base's TRACK_MACHINE_AT)
        .equ    SLOT, 42
        .equ    SLOT_A, 38
        .equ    NO_ENV_TRIG, 0xfffffdff           | clears bit 9

        .text
        .globl  ac_trig_fire
        .balign 2
ac_trig_fire:
        lea     -12(%sp),%sp
        movem.l %d0-%d1/%a0,(%sp)
        move.l  104(%sp),%d0                      | the track: 92 + the 12 saved
        cmp.l   #TRACKS,%d0
        bcc.s   8f
        lea     ac_trig+4,%a0
        move.l  (%a0,%d0.l*4),%d1                 | the track's last trig's flags
        move.l  %d2,(%a0,%d0.l*4)                 | flags[track]
        lea     4*TRACKS(%a0),%a0
        addq.l  #1,(%a0,%d0.l*4)                  | seq[track]
        cmp.l   #MACHINE_TRACKS,%d0
        bcc.s   8f
        lea     TRACK_MACHINE,%a0
        move.b  (%a0,%d0.l),%d0
        andi.l  #0xff,%d0
        cmp.l   #SLOT_A,%d0
        bne.s   1f
        btst    #5,%d1                            | slid into: TRIG_BIT_SLIDE on the last
        beq.s   3f
        move.l  %d2,%d1
        andi.l  #NO_ENV_TRIG,%d1
        bra.s   2f
1:      cmp.l   #SLOT,%d0
        bne.s   8f
3:      move.l  %d2,%d1
2:      move.l  %d1,20(%a4)                       | displaced, the flags
        move.l  %d5,16(%a4)                       | displaced
        btst    #5,%d2                            | TRIG_BIT_SLIDE
        beq.s   9f
        move.l  #SLIDE_LENGTH,%d0
        move.l  %d0,32(%a4)
        movem.l (%sp),%d0-%d1/%a0
        lea     12(%sp),%sp
        jmp     RESUME_LENGTH_SET
8:      move.l  %d2,20(%a4)                       | displaced
        move.l  %d5,16(%a4)                       | displaced
9:      movem.l (%sp),%d0-%d1/%a0
        lea     12(%sp),%sp
        jmp     RESUME
