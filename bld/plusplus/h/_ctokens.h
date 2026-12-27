/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2026      The Open Watcom Contributors. All Rights Reserved.
*    Portions Copyright (c) 1983-2002 Sybase, Inc. All Rights Reserved.
*
*  ========================================================================
*
*    This file contains Original Code and/or Modifications of Original
*    Code as defined in and that are subject to the Sybase Open Watcom
*    Public License version 1.0 (the 'License'). You may not use this file
*    except in compliance with the License. BY USING THIS FILE YOU AGREE TO
*    ALL TERMS AND CONDITIONS OF THE LICENSE. A copy of the License is
*    provided with the Original Code and Modifications, and is also
*    available at www.sybase.com/developer/opensource.
*
*    The Original Code and all software distributed under the License are
*    distributed on an 'AS IS' basis, WITHOUT WARRANTY OF ANY KIND, EITHER
*    EXPRESS OR IMPLIED, AND SYBASE AND ALL CONTRIBUTORS HEREBY DISCLAIM
*    ALL SUCH WARRANTIES, INCLUDING WITHOUT LIMITATION, ANY WARRANTIES OF
*    MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, QUIET ENJOYMENT OR
*    NON-INFRINGEMENT. Please see the License for the specific language
*    governing rights and limitations under the License.
*
*  ========================================================================
*
* Description:  WHEN YOU FIGURE OUT WHAT THIS FILE DOES, PLEASE
*               DESCRIBE IT HERE!
*
****************************************************************************/


#define NO_PREC     (-1)
#define PREC_UNARY  15
#define MAX_PREC    15

/*    enum                              text                     precedence  */
pick( T_NULL,                           "end of line",           -1 )
pick( T_EOF,                            "end of file",           -1 )
pick( T_START,                          "",                      0  )
pick( T_COMMA,                          ",",                     -1 )
pick( T_QUESTION,                       "?",                     4  )
pick( T_COLON,                          ":",                     3  )
pick( T_SEMI_COLON,                     ";",                     -1 )
pick( T_COLON_COLON,                    "::",                    -1 )
pick( T_LEFT_PAREN,                     "(",                     2  )
pick( T_RIGHT_PAREN,                    ")",                     1  )
pick( T_LEFT_BRACKET,                   "[",                     -1 )
pick( T_RIGHT_BRACKET,                  "]",                     -1 )
pick( T_LEFT_BRACE,                     "{",                     -1 )
pick( T_RIGHT_BRACE,                    "}",                     -1 )
pick( T_DOT,                            ".",                     -1 )
pick( T_TILDE,                          "~",                     15 )
pick( T_EQUAL,                          "=",                     -1 )
pick( T_EQ,                             "==",                    10 )
pick( T_EXCLAMATION,                    "!",                     15 )
pick( T_NE,                             "!=",                    10 )
pick( T_OR,                             "|",                     7  )
pick( T_OR_EQUAL,                       "|=",                    -1 )
pick( T_OR_OR,                          "||",                    5  )
pick( T_XOR,                            "^",                     8  )
pick( T_XOR_EQUAL,                      "^=",                    -1 )
pick( T_AND,                            "&",                     9  )
pick( T_AND_EQUAL,                      "&=",                    -1 )
pick( T_AND_AND,                        "&&",                    6  )
pick( T_GT,                             ">",                     11 )
pick( T_GE,                             ">=",                    11 )
pick( T_RSHIFT,                         ">>",                    12 )
pick( T_RSHIFT_EQUAL,                   ">>=",                   -1 )
pick( T_LT,                             "<",                     11 )
pick( T_LE,                             "<=",                    11 )
pick( T_LSHIFT,                         "<<",                    12 )
pick( T_LSHIFT_EQUAL,                   "<<=",                   -1 )
pick( T_PLUS,                           "+",                     13 )
pick( T_PLUS_EQUAL,                     "+=",                    -1 )
pick( T_PLUS_PLUS,                      "++",                    -1 )
pick( T_MINUS,                          "-",                     13 )
pick( T_MINUS_EQUAL,                    "-=",                    -1 )
pick( T_MINUS_MINUS,                    "--",                    -1 )
pick( T_TIMES,                          "*",                     14 )
pick( T_TIMES_EQUAL,                    "*=",                    -1 )
pick( T_DIV,                            "/",                     14 )
pick( T_DIV_EQUAL,                      "/=",                    -1 )
pick( T_PERCENT,                        "%",                     14 )
pick( T_PERCENT_EQUAL,                  "%=",                    -1 )
pick( T_SHARP,                          "#",                     -1 )
pick( T_DOT_DOT_DOT,                    "...",                   -1 )
pick( T_SHARP_SHARP,                    "##",                    -1 )
pick( T_ARROW,                          "->",                    -1 )
pick( T_SEG_OP,                         ":>",                    -1 )
pick( T_ARROW_STAR,                     "->*",                   -1 )
pick( T_DOT_STAR,                       ".*",                    -1 )
pick( T_ID,                             "identifier",            -1 )
pick( T_UNKNOWN_ID,                     "identifier",            -1 )
pick( T_TEMPLATE_ID,                    "identifier",            -1 )
pick( T_CONSTANT,                       "constant",              -1 )
pick( T_PPNUMBER,                       "pp-number",             -1 )
pick( T_STRING,                         "string",                -1 )
pick( T_LSTRING,                        "wide string",           -1 )
pick( T_WHITE_SPACE,                    " ",                     -1 )
pick( T_ATSIGN,                         "@",                     -1 )
pick( T_BAD_CHAR,                       "bad character",         -1 )
pick( T_SAVED_ID,                       "identifier",            -1 )
pick( T_BAD_TOKEN,                      "bad token",             -1 )
pick( T_MACRO_PARM,                     "macro parm",            -1 )
pick( T_MACRO,                          "macro",                 -1 )
pick( T_UNARY_PLUS,                     "+",                     15 )
pick( T_UNARY_MINUS,                    "-",                     15 )
pick( T_MACRO_SHARP_SHARP,              "##",                    -1 )
pick( T_MACRO_SHARP,                    "#",                     -1 )
pick( T_GLOBAL_ID,                      "::<id>",                -1 )
pick( T_GLOBAL_UNKNOWN_ID,              "::<id>",                -1 )
pick( T_GLOBAL_TEMPLATE_ID,             "::<id>",                -1 )
pick( T_GLOBAL_TYPE_NAME,               "::<type-name>",         -1 )
pick( T_GLOBAL_TEMPLATE_NAME,           "::<template-name>",     -1 )
pick( T_GLOBAL_NAMESPACE_NAME,          "::<namespace-name>",    -1 )
pick( T_GLOBAL_OPERATOR,                "::operator",            -1 )
pick( T_GLOBAL_TILDE,                   "::~",                   -1 )
pick( T_GLOBAL_NEW,                     "::new",                 -1 )
pick( T_GLOBAL_DELETE,                  "::delete",              -1 )
pick( T_SCOPED_ID,                      "C::<id>",               -1 )
pick( T_SCOPED_UNKNOWN_ID,              "C::<id>",               -1 )
pick( T_SCOPED_TEMPLATE_ID,             "C::<id>",               -1 )
pick( T_SCOPED_TYPE_NAME,               "C::<type-name>",        -1 )
pick( T_SCOPED_TEMPLATE_NAME,           "C::<template-name>",    -1 )
pick( T_SCOPED_NAMESPACE_NAME,          "C::<namespace-name>",   -1 )
pick( T_SCOPED_OPERATOR,                "C::operator",           -1 )
pick( T_SCOPED_TILDE,                   "C::~",                  -1 )
pick( T_SCOPED_TIMES,                   "C::*",                  -1 )
pick( T_TEMPLATE_SCOPED_ID,             "T<>::<id>",             -1 )
pick( T_TEMPLATE_SCOPED_UNKNOWN_ID,     "T<>::<id>",             -1 )
pick( T_TEMPLATE_SCOPED_TEMPLATE_ID,    "T<>::<id>",             -1 )
pick( T_TEMPLATE_SCOPED_TYPE_NAME,      "T<>::<type-name>",      -1 )
pick( T_TEMPLATE_SCOPED_TEMPLATE_NAME,  "T<>::<template-name>",  -1 )
pick( T_TEMPLATE_SCOPED_NAMESPACE_NAME, "T<>::<namespace-name>", -1 )
pick( T_TEMPLATE_SCOPED_OPERATOR,       "T<>::operator",         -1 )
pick( T_TEMPLATE_SCOPED_TILDE,          "T<>::~",                -1 )
pick( T_TEMPLATE_SCOPED_TIMES,          "T<>::*",                -1 )
pick( T_IMPOSSIBLE,                     "???",                   -1 )
pick( T_DEFARG_END,                     "<end-defarg>",          -1 )
pick( T_FILLER0,                        "",                      -1 )
pick( T_FILLER1,                        "",                      -1 )
pick( T_FILLER2,                        "",                      -1 )
pick( T_FILLER3,                        "",                      -1 )
pick( T_FILLER4,                        "",                      -1 )
pick( T_FILLER5,                        "",                      -1 )
pick( T_FILLER6,                        "",                      -1 )
pick( T_FILLER7,                        "",                      -1 )
pick( T_FILLER8,                        "",                      -1 )
pick( T_FILLER9,                        "",                      -1 )

/* digraphs */
pick( T_ALT_LEFT_BRACKET,               "<:",                    -1 )
pick( T_ALT_RIGHT_BRACKET,              ":>",                    -1 )
pick( T_ALT_LEFT_BRACE,                 "<%",                    -1 )
pick( T_ALT_RIGHT_BRACE,                "%>",                    -1 )
pick( T_ALT_SHARP,                      "%:",                    -1 )
pick( T_ALT_SHARP_SHARP,                "%:%:",                  -1 )

/* alternative tokens */
pick( T_ALT_AND,                        "bitand",                9  )
pick( T_ALT_AND_EQUAL,                  "andeq",                 -1 )
pick( T_ALT_AND_AND,                    "and",                   6  )
pick( T_ALT_OR,                         "bitor",                 7  )
pick( T_ALT_OR_EQUAL,                   "or_eq",                 -1 )
pick( T_ALT_OR_OR,                      "or",                    5  )
pick( T_ALT_XOR,                        "xor",                   8  )
pick( T_ALT_XOR_EQUAL,                  "xor_eq",                -1 )
pick( T_ALT_EXCLAMATION,                "not",                   15 )
pick( T_ALT_NE,                         "not_eq",                10 )
pick( T_ALT_TILDE,                      "compl",                 15 )

#ifndef define_precedence

#define FIRST_KEYWORD   (T_ALT_TILDE + 1)

/* start of keywords */
#include "keywords.gh"

#define LAST_KEYWORD    (T_MACRO_VAR_PARM - 1)

pick( T_MACRO_VAR_PARM,                 "macro var parm",        -1 )
pick( T_MACRO_EMPTY_VAR_PARM,           "macro var empty parm",  -1 )

#endif
