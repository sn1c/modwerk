        | SPDX-License-Identifier: GPL-2.0-only
        | page-reload-fix - [PAGE]+NO reloads a digital voice's type too, Analog
        | Rytm MKII OS 1.74.
        |
        | The page reload (0x400b0686, from RELOAD PAGE's handler 0x400380ce)
        | copies the page's parameter words from the saved kit into the live
        | kit with 0x400af32c(project, track, ids, machine). machine is the
        | track's machine on a SYNTH page and -1 on any other. For a drum track
        | (0..11) the copy ends at 0x400af45c with a3 the live kit, a4 the saved
        | kit and d2 the track, and applies the sound there:
        |
        |   400af45c  move.l  %d2,-(%sp)
        |   400af45e  move.l  #152,%d0
        |   400af464  muls.l  %d0,%d2
        |   400af468  pea     42(%a3,%d2.l)
        |   400af46c  jsr     0x4011f5c4
        |
        | Both paths of the copy reach 0x400af45c with the stack as the
        | routine's prologue left it (its pushes are popped), so machine is at
        | 76(%sp) there. No branch lands inside the site's 8 bytes.
        |
        | Site 0x400af45c (8 bytes): jsr page_reload_fix_site, nop. The stub
        | calls page_reload_fix(live kit, saved kit, track, machine), then does
        | the two instructions it replaced: d2 pushed under the return address
        | and d0 = 152.

        .text

        .align  2
        .globl  page_reload_fix_site
page_reload_fix_site:
        lea     -16(%sp),%sp
        movem.l %d0-%d1/%a0-%a1,(%sp)
        move.l  96(%sp),-(%sp)          | machine: 76 + 4 (return) + 16
        move.l  %d2,-(%sp)              | track
        move.l  %a4,-(%sp)              | saved kit
        move.l  %a3,-(%sp)              | live kit
        jsr     page_reload_fix
        lea     16(%sp),%sp
        movem.l (%sp),%d0-%d1/%a0-%a1
        lea     16(%sp),%sp
        move.l  (%sp),-(%sp)            | the return address again,
        move.l  %d2,4(%sp)              | d2 where it was
        move.l  #152,%d0
        rts
