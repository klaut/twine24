// GNU simulator entry point. Write a fixed-size result buffer
// through the simulator's libgloss interface, then exit.
.text
.global __start
__start:
    SP.H = 0x003f;
    SP.L = 0xffe0;
    R0 = SYSCFG;
    BITSET (R0,1);
    SYSCFG = R0;
    CALL _measure;
    P0.H = arguments;
    P0.L = arguments;
    R0 = P0;
    P0 = 5;
    EXCPT 0;
    P0.H = arguments;
    P0.L = arguments;
    R0 = 0;
    [P0] = R0;
    R0 = P0;
    P0 = 1;
    EXCPT 0;
.data
.align 4
arguments:
    .long 1, _results, 1920, 0
// Emit the entire stereo block from the simulator for comparison.
.text
.global _emit_block
_emit_block:
    P0.H = pcm_args;
    P0.L = pcm_args;
    [P0+4] = R0;
    R0 = P0;
    P0 = 5;
    EXCPT 0;
    RTS;
.data
.align 4
pcm_args:
    .long 1, 0, 1024, 0
