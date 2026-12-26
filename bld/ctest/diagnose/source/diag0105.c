/*
 * line numbers after inline assembler (issue #1658)
 */
void one_line( void )
{
    _asm nop
    undef_1;

    _asm nop;   // comment
    undef_2;
}

void block( void )
{
    _asm {
        nop
        nop     ; asm comment

        nop
    }
    undef_3;

    _asm { nop }
    undef_4;
}

void directive( void )
{
    _asm nop
#define UNDEF   undef_5
    UNDEF;

    _asm {
        nop
#if 0
        nop
#endif
        nop
    }
    undef_6;
}
