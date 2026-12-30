/* preprocessing only: numbers are checked in #if, not in the text (issue #595) */

#define TEXT( a, b, c ) a b c
TEXT( 146, Node010c, 008 );
08 0x 0b 1i5 99999999999999999999999 '\x' "\x"
_asm { mov al,08h }

#if 08
#endif

08
