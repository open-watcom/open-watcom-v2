:cmt.*****************************************************************************
:cmt.*
:cmt.*                            Open Watcom Project
:cmt.*
:cmt.* Copyright (c) 2022-2025 The Open Watcom Contributors. All Rights Reserved.
:cmt.*    Portions Copyright (c) 1983-2002 Sybase, Inc. All Rights Reserved.
:cmt.*
:cmt.*  ========================================================================
:cmt.*
:cmt.*    This file contains Original Code and/or Modifications of Original
:cmt.*    Code as defined in and that are subject to the Sybase Open Watcom
:cmt.*    Public License version 1.0 (the 'License'). You may not use this file
:cmt.*    except in compliance with the License. BY USING THIS FILE YOU AGREE TO
:cmt.*    ALL TERMS AND CONDITIONS OF THE LICENSE. A copy of the License is
:cmt.*    provided with the Original Code and Modifications, and is also
:cmt.*    available at www.sybase.com/developer/opensource.
:cmt.*
:cmt.*    The Original Code and all software distributed under the License are
:cmt.*    distributed on an 'AS IS' basis, WITHOUT WARRANTY OF ANY KIND, EITHER
:cmt.*    EXPRESS OR IMPLIED, AND SYBASE AND ALL CONTRIBUTORS HEREBY DISCLAIM
:cmt.*    ALL SUCH WARRANTIES, INCLUDING WITHOUT LIMITATION, ANY WARRANTIES OF
:cmt.*    MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, QUIET ENJOYMENT OR
:cmt.*    NON-INFRINGEMENT. Please see the License for the specific language
:cmt.*    governing rights and limitations under the License.
:cmt.*
:cmt.*  ========================================================================
:cmt.*
:cmt.* Description:  C compiler command line options.
:cmt.*
:cmt.*****************************************************************************
:cmt.
:cmt. Source file uses UTF-8 encoding, ¥
:cmt.
:cmt. Definition of command line options to use by optencod utility to generate
:cmt.   appropriate command line parser and usage text.
:cmt.
:cmt.
:cmt. GML Macros used:
:cmt.
:cmt.   :chain. <option> <option> ...   options that start with <option>
:cmt.                                       can be chained together i.e.,
:cmt.                                       -oa -ox -ot => -oaxt
:cmt.   :option. <option> <synonym> ... define an option
:cmt.   :title. <text>                  English title usage text
:cmt.   :jtitle. <text>                 Japanese title usage text
:cmt.   :titleu. <text>                 English title usage text for QNX resource file
:cmt.   :jtitleu. <text>                Japanese title usage text for QNX resource file
:cmt.   :usagegroup. <group_id>         define group of options that have group
:cmt.                                       <group_id> are grouped together in
:cmt.                                       usage text
:cmt.   :usagechain. <group_id> <option>    
:cmt.                                   group of options that start with <option>
:cmt.                                       are chained together in usage text for
:cmt.                                       defined group <group_id>
:cmt.
:cmt.   :target. <targ1> <targ2> ...    valid for these targets (default is 'any')
:cmt.   :ntarget. <targ1> <targ2> ...   not valid for these targets
:cmt.   :immediate. <fn> [<usage argid>]
:cmt.                                   <fn> is called when option parsed
:cmt.   :code. <source-code>            <source-code> is executed when option parsed
:cmt.   :enumerate. <name> [<option>]   option is one value in <name> enumeration
:cmt.   :number. [<fn>] [<default>] [<usage argid>]
:cmt.                                   =<num> allowed; call <fn> to check
:cmt.   :id. [<fn>] [<usage argid>]     =<id> req'd; call <fn> to check
:cmt.   :char. [<fn>] [<usage argid>]   =<char> req'd; call <fn> to check
:cmt.   :file. [<usage argid>]          =<file> req'd
:cmt.   :path. [<usage argid>]          =<path> req'd
:cmt.   :special. <fn> [<usage argid>]  call <fn> to parse option
:cmt.
:cmt.   :optional.                      value is optional
:cmt.   :internal.                      option is undocumented
:cmt.   :prefix.                        prefix of a :special. option
:cmt.   :nochain.                       option isn't chained with other options
:cmt.                                       in parser code
:cmt.   :timestamp.                     kludge to record "when" an option
:cmt.                                       is set so that dependencies
:cmt.                                       between options can be simulated
:cmt.   :negate.                        negate option value
:cmt.
:cmt.   :usage. <text>                  English usage text
:cmt.   :jusage. <text>                 Japanese usage text
:cmt.
:cmt.   :usagenochain.                  option isn't chained with other options
:cmt.                                       in usage text
:cmt.   :group. <group_id>              group <group_id> to which option is
:cmt.                                       included
:cmt.
:cmt. Global macros
:cmt.
:cmt.   :noequal.                       args can't have option '='
:cmt.   :argequal. <char>               args use <char> instead of '='
:cmt.
:cmt. where <targ>:
:cmt.   default - any, dbg, unused
:cmt.   architecture - i86, 386, x64, axp, ppc, mps, sparc
:cmt.   host OS - bsd, dos, linux, nov, nt, os2, osx, pls, qnx, rsi, haiku, rdos, win
:cmt.   extra - targ1, targ2
:cmt.
:cmt. The :jtitle. or :jusage. tag is required if no text is associated with the tag.
:cmt. Otherwise, English text defined with :title. or :use. tag will be used instead.
:cmt.
:cmt. If any required argument is blank then use '.' (dot) character as placeholder.
:cmt.


:title. Usage: wccaxp [options] file [options]
:jtitle. 使用方法: wccaxp [options] file [options]
:target. axp

:title. Usage: wccppc [options] file [options]
:jtitle. 使用方法: wccppc [options] file [options]
:target. ppc

:title. Usage: wccmps [options] file [options]
:jtitle. 使用方法: wccmps [options] file [options]
:target. mps

:title. Usage: wcc386 [options] file [options]
:jtitle. 使用方法: wcc386 [options] file [options]
:titleu. Usage: %C [options] file [options]
:jtitleu. 使用方法: %C [options] file [options]
:target. 386

:title. Usage: wcc [options] file [options]
:jtitle. 使用方法: wcc [options] file [options]
:titleu. Usage: %C [options] file [options]
:jtitleu. 使用方法: %C [options] file [options]
:target. i86

:title.  ..
:jtitle. ..
:target. any

:title. Options:
:jtitle. オプション:
:target. any
:title.  .         ( /option is also accepted )
:jtitle. .         ( /optionも使用できます )
:target. any
:ntarget. bsd linux osx qnx haiku


:chain. o p

:option. ? h
:target. any
:usagenochain.
:usage. print this message
:jusage. このメッセージを表示します

:option. 0
:target. i86
:enumerate. arch_i86
:usage. 8086 instructions
:jusage. 8086 命令

:option. 1
:target. i86
:enumerate. arch_i86
:usage. 186 instructions
:jusage. 186 命令

:option. 2
:target. i86
:enumerate. arch_i86
:usage. 286 instructions
:jusage. 286 命令

:option. 3
:target. i86
:enumerate. arch_i86
:usage. 386 instructions
:jusage. 386 命令

:option. 4
:target. i86
:enumerate. arch_i86
:usage. 386 instructions, optimize for 486
:jusage. 386 命令, 486用最適化

:option. 5
:target. i86
:enumerate. arch_i86
:usage. 386 instructions, optimize for Pentium
:jusage. 386 命令, Pentium用最適化

:option. 6
:target. i86
:enumerate. arch_i86
:usage. 386 instructions, optimize for Pentium Pro
:jusage. 386 命令, Pentium Pro用最適化

:option. 3r 3
:target. 386
:enumerate. arch_386
:usage. 386 register calling conventions
:jusage. 386 レジスタ呼び出し規約

:option. 3s
:target. 386
:enumerate. arch_386
:usage. 386 stack calling conventions
:jusage. 386 スタック呼び出し規約

:option. 4r 4
:target. 386
:enumerate. arch_386
:usage. 486 register calling conventions
:jusage. 486 レジスタ呼び出し規約

:option. 4s
:target. 386
:enumerate. arch_386
:usage. 486 stack calling conventions
:jusage. 486 スタック呼び出し規約

:option. 5r 5
:target. 386
:enumerate. arch_386
:usage. Pentium register calling conventions
:jusage. Pentium レジスタ呼び出し規約

:option. 5s
:target. 386
:enumerate. arch_386
:usage. Pentium stack calling conventions
:jusage. Pentium スタック呼び出し規約

:option. 6r 6
:target. 386
:enumerate. arch_386
:usage. Pentium Pro register calling conventions
:jusage. Pentium Pro レジスタ呼び出し規約

:option. 6s
:target. 386
:enumerate. arch_386
:usage. Pentium Pro stack calling conventions
:jusage. Pentium Pro スタック呼び出し規約

:option. aa
:target. any
:usage. allow non const initializers for local aggregates or unions
:jusage.

:usagechain. . ad
:usage. Make Dependency Information

:option. ad
:target. any
:file.
:optional.
:usage. generate make style automatic dependency file
:jusage.

:option. adbs
:target. any
:usage. force path separators to '\\' in auto-depend file
:jusage.

:option. add
:target. any
:file.
:optional.
:usage. specify first dependency in make style auto-depend file
:jusage.

:option. adfs
:target. any
:usage. force path separators to '/' in auto-depend file
:jusage.

:option. adhp
:target. any
:file.
:optional.
:usage. specify default path for headers without one
:jusage.

:option. adt
:target. any
:file.
:optional.
:usage. specify target in make style auto-depend file
:jusage.

:option. ai
:target. any
:usage. turn off type checking on static initialization
:jusage.

:option. aq
:target. any
:usage. turn off qualifier mismatch warning for const/volatile
:jusage.

:option. as
:target. axp
:usage. assume short integers are aligned
:jusage. short 整数が整列していると仮定します

:usagechain. . b
:usage. Application type

:option. bc
:target. any
:usage. build target is a console application
:jusage. 構築ターゲットはコンソール･アプリケーションです

:option. bd
:target. any
:usage. build target is a dynamic link library (DLL)
:jusage. 構築ターゲットはダイナミック･リンク･ライブラリです(DLL)

:option. bg
:target. any
:usage. build target is a GUI application
:jusage. 構築ターゲットはGUIアプリケーションです

:option. bm
:target. any
:usage. build target is a multi-thread environment
:jusage. 構築ターゲットはマルチスレッド環境です

:option. br
:target. 386 axp ppc mps
:usage. build target uses DLL version of C/C++ run-time library
:jusage. 構築ターゲットはDLL版のC/C++実行時ライブラリを使用します

:option. bt
:target. any
:usagenochain.
:id. . <os>
:optional.
:usage. build target is operating system <os>
:jusage. 構築ターゲットはオペレーティング･システム <os>

:option. bw
:target. any
:usage. build target is a default windowing application
:jusage. 構築ターゲットはデフォルト･ウィンドウ･アプリケーションです

:usagechain. . d
:usage. Debugging Information

:option. d0
:target. any
:enumerate. debug_info
:timestamp.
:usage. none
:jusage. デバッグ情報はありません

:option. d1
:target. any
:enumerate. debug_info
:timestamp.
:usage. only line numbers
:jusage. 行番号デバッグ情報

:option. d1+
:target. any
:enumerate. debug_info
:timestamp.
:usage. only line numbers
:jusage. 行番号デバッグ情報

:option. d2
:target. any
:enumerate. debug_info
:timestamp.
:usage. symbolic information
:jusage. 完全シンボルデバッグ情報

:option. d2~
:target. any
:enumerate. debug_info
:timestamp.
:usage. -d2 but without type names
:jusage. 型名なしの完全シンボルデバッグ情報

:option. d3
:target. any
:enumerate. debug_info
:timestamp.
:usage. symbolic information with unreferenced type names
:jusage. 参照されていない型名を含む完全シンボルデバッグ情報

:option. d9
:target. any
:enumerate. debug_info
:timestamp.
:internal.
:usage. full symbolic information
:jusage.

:option. d+
:target. any
:usagenochain.
:special. scanDefinePlus
:usage. allow extended -d macro definitions
:jusage. 拡張された -d マクロ定義を許可します

:option. db
:target. any
:usagenochain.
:prefix.
:usage. generate browsing information
:jusage. ブラウズ情報を生成します

:option. d
:target. any
:usagenochain.
:special. scanDefine <name>[=text]
:usage. same as #define name [text] before compilation
:jusage. コンパイル前の #define name [text] と同じ

:option. ec
:target. any
:usagenochain.
:internal.
:usage. emit code coverage gear
:jusage.

:usagechain. . ec
:usage. Default calling convention

:option. ecc
:target. i86 386
:enumerate. intel_call_conv
:usage. __cdecl
:jusage.

:option. ecd
:target. i86 386
:enumerate. intel_call_conv
:usage. __stdcall
:jusage.

:option. ecf
:target. i86 386
:enumerate. intel_call_conv
:usage. __fastcall
:jusage.

:option. eco
:target. i86 386
:enumerate. intel_call_conv
:internal.
:usage. _Optlink
:jusage.

:option. ecp
:target. i86 386
:enumerate. intel_call_conv
:usage. __pascal
:jusage.

:option. ecr
:target. i86 386
:enumerate. intel_call_conv
:usage. __fortran
:jusage.

:option. ecs
:target. i86 386
:enumerate. intel_call_conv
:usage. __syscall
:jusage.

:option. ecw
:target. i86 386
:enumerate. intel_call_conv
:usage. __watcall (default)
:jusage.

:option. eb
:target. axp ppc mps
:usage. emit big-endian object files
:jusage.

:option. el
:target. axp ppc mps
:usage. emit little-endian object files
:jusage.

:option. ee
:target. i86 386
:usage. call epilogue hook routine
:jusage. エピローグ･フックルーチンを呼び出します

:option. ef
:target. any
:usage. use full path names in error messages
:jusage. エラーメッセージに完全パス名を使用します

:option. ei
:target. any
:enumerate. enum_size
:usage. force enum base type to use at least an int
:jusage. enum型のベース型としてint型以上の大きさを使用します

:option. em
:target. any
:enumerate. enum_size
:usage. force enum base type to use minimum integral type
:jusage. enum型のベース型として最小の整数型を使用します

:option. en
:target. any
:usage. emit routine names in the code segment
:jusage. ルーチン名をコードセグメントに出力します

:option. eoc
:target. 386 axp ppc mps
:usage. emit COFF object files
:jusage.

:option. eoe
:target. 386 axp ppc mps
:usage. emit ELF object files
:jusage.

:option. eoo
:target. i86 386
:usage. emit OMF object files
:jusage.

:option. ep
:target. any
:number. checkPrologSize 0
:usage. call prologue hook routine with <num> stack bytes available
:jusage. <num>バイトのスタックを使用するプロローグ･フック･ルーチンを呼び出します

:option. eq
:target. any
:immediate. handleOptionEQ
:usage. do not display error messages (but still write to .err file)
:jusage. エラーメッセージを表示しません(しかし.errファイルには書き込みます)

:option. et
:target. 386
:usage. emit Pentium profiling code
:jusage. Pentiumプロファイリング･コードを生成します

:option. et0
:target. 386
:usage.  emit Pentium-CTR0 profiling code
:jusage. Pentium-CTR0プロファイリング･コードを生成します

:option. etp
:target. 386
:internal.
:usage.  emit Timing for Profiler
:jusage. プロファイラのタイミングを出力します

:option. esp
:target. 386
:internal.
:usage.  emit Statement counting for Profiler
:jusage. プロファイラ用ステートメント･カウンティングを出力します

:option. ez
:target. 386
:usage. generate PharLap EZ-OMF object files
:jusage. PharLap EZ-OMFオブジェクト･ファイルを生成します

:option. e
:target. any
:number. checkErrorLimit 20
:usage. set limit on number of error messages
:jusage. エラーメッセージ数の制限を設定します

:option. fh
:target. any
:file.
:optional.
:timestamp.
:usage. use pre-compiled header (PCH) file
:jusage. プリコンパイル･ヘッダー(PCH)を使用します

:option. fhq
:target. any
:file.
:optional.
:timestamp.
:usage. do not display pre-compiled header activity warnings
:jusage.

:option. fi
:target. any
:file.
:usage. force <file> to be included
:jusage.

:option. fip
:target. any
:file.
:optional.
:usage. automatic inclusion of <file> instead of _preincl.h (default)
:jusage.

:option. fo
:target. any
:file.
:optional.
:usage. set object file name
:jusage. オブジェクトファイルを設定します

:option. fr
:target. any
:file.
:optional.
:usage. set error file name
:jusage. エラー･ファイル名を設定します

:option. ft
:target. any
:enumerate. file_83
:usage. check for truncated versions of file names
:jusage. 切り詰めたファイル名をチェックします

:option. fti
:target. any
:usage. print informational message when opening include file
:jusage.

:option. fx
:target. any
:enumerate. file_83
:usage. do not check for truncated versions of file names
:jusage. 切り詰めたファイル名をチェックしません

:usagechain. . fp
:usage. Generate Floating-point code

:option. fpc
:target. i86 386
:usagenochain.
:enumerate. intel_fpu_model
:usage. calls to floating-point library
:jusage. 浮動小数点ライブラリを呼び出します

:option. fpi
:target. i86 386
:usagenochain.
:enumerate. intel_fpu_model
:usage. inline 80x87 instructions with emulation
:jusage. エミュレーション付きインライン80x87命令

:option. fpi87
:target. i86 386
:usagenochain.
:enumerate. intel_fpu_model
:usage. inline 80x87 instructions
:jusage. インライン80x87命令

:option. fp2 fp287
:target. i86 386
:enumerate. intel_fpu_level
:usage. 80287 FPU code
:jusage. 80287浮動小数点コードを生成します

:option. fp3 fp387
:target. i86 386
:enumerate. intel_fpu_level
:usage. 80387 FPU code
:jusage. 80387浮動小数点コードを生成します

:option. fp5
:target. i86 386
:enumerate. intel_fpu_level
:usage. 80387 FPU code optimize for Pentium
:jusage.

:option. fp6
:target. i86 386
:enumerate. intel_fpu_level
:usage. 80387 FPU code optimize for Pentium Pro
:jusage.

:option. fpr
:target. i86 386
:usagenochain.
:usage. generate backward compatible 80x87 code
:jusage. バージョン9.0以前と互換の80x87コードを生成します

:option. fpd
:target. i86 386
:usagenochain.
:usage. enable Pentium FDIV bug check
:jusage. Pentium FDIVチェックをします

:option. fld
:target. i86 386
:usagenochain.
:internal.
:usage. enable 10-byte long double
:jusage. enable 10-byte long double

:option. g
:target. i86 386
:id. . <name>
:usage. set code group name
:jusage. コード･グループ名を設定します

:usagechain. . h
:usage. Debugging Information format

:option. hc
:target. any
:enumerate. dbg_output
:usage. generate Codeview debugging information
:jusage. Codeviewデバッグ情報を生成します

:option. hd
:target. any
:enumerate. dbg_output
:usage. generate DWARF debugging information
:jusage. DWARFデバッグ情報を生成します

:option. hda
:target. any
:enumerate. dbg_output
:internal.
:usage. generate DWARF debugging information
:jusage. DWARFデバッグ情報を生成します

:option. hdg
:target. any
:enumerate. dbg_output
:internal.
:usage. generate DWARF debugging information
:jusage. DWARFデバッグ情報を生成します

:option. hw
:target. i86 386
:enumerate. dbg_output
:usage. generate Watcom debugging information
:jusage. Watcomデバッグ情報を生成します

:option. i
:target. any
:path.
:usage. add directory to list of include directories
:jusage. インクルード・ディレクトリのリストを追加します

:option. j
:target. any
:usage. change char default from unsigned to signed
:jusage. char型のデフォルトをunsignedからsignedに変更します

:option. la
:target. dbg
:ntarget. i86 386
:usage. enable Asm listing
:jusage. enable Asm listing

:option. lc
:target. dbg
:usage. enable API logging
:jusage. enable API logging

:option. lo
:target. dbg
:ntarget. i86 386
:usage. enable OWL logging
:jusage. enable OWL logging

:usagechain. . m
:usage. Memory model
:jusage. メモリ・モデル

:option. mc
:target. i86 386
:enumerate. mem_model
:usage. compact - small code/large data
:jusage. コンパクト･メモリ･モデル(スモール･コード/ラージ･データ)

:option. mf
:target. 386
:enumerate. mem_model
:usage. flat - small code/small data assuming CS=DS=SS=ES
:jusage. フラット･メモリ･モデル(スモール･コード/CS=DS=SS=ESを仮定したスモール･データ)

:option. mh
:target. i86
:enumerate. mem_model
:usage. huge - large code/huge data
:jusage. ヒュージ･メモリ･モデル(ラージ･コード/ヒュージ･データ)

:option. ml
:target. i86 386
:enumerate. mem_model
:usage. large - large code/large data
:jusage. ラージ･メモリ･モデル(ラージ･コード/ラージ･データ)

:option. mm
:target. i86 386
:enumerate. mem_model
:usage. medium - large code/small data
:jusage. ミディアム･メモリ･モデル(ラージ･コード/スモール･データ)

:option. ms
:target. i86 386
:enumerate. mem_model
:usage. small - small code/small data (defaul)
:jusage. スモール･メモリ･モデル(スモール･コード/スモール･データ)

:option. nc
:target. i86 386
:id. . <name>
:usage. set code class name
:jusage. コード･クラス名を設定します

:option. nd
:target. i86 386
:id. . <name>
:usage. set data segment name
:jusage. データ･セグメント名を設定します

:option. nm
:target. any
:file.
:usage. set module name
:jusage. モジュール名を設定します

:option. nt
:target. i86 386
:id. . <name>
:usage. set name of text segment
:jusage. テキスト･セグメント名を設定します

:usagechain. . o
:usage. Optimization
:jusage. o 最適化

:option. oa
:target. any
:usage. relax aliasing constraints
:jusage. エイリアスの制約を緩和します

:option. ob
:target. any
:usage. enable branch prediction
:jusage. 分岐予測にそったコードを生成します

:option. oc
:target. i86 386
:usage. disable <call followed by return> to <jump> optimization
:jusage. <call followed by return>から<jump>の最適化を無効にします

:option. od
:target. any
:enumerate. opt_level
:timestamp.
:usage. disable all optimizations
:jusage. すべての最適化を無効にします

:option. oe
:target. any
:number. checkOENumber 20
:usage. expand user functions inline (<num> controls max size)
:jusage. ユーザ関数をインライン展開します(<num>は最大ｻｲｽﾞを制御します)

:option. of
:target. i86 386
:usage. generate traceable stack frames as needed
:jusage. 必要に応じてトレース可能なスタック･フレームを生成します

:option. of+
:target. i86 386
:usage. always generate traceable stack frames
:jusage. 常にトレース可能なスタック･フレームを生成します

:option. oh
:target. any
:usage. enable expensive optimizations (longer compiles)
:jusage. 最適化を繰り返します(コンパイルが長くなります)

:option. oi
:target. any
:usage. expand intrinsic functions inline
:jusage. 組込み関数をインライン展開します

:option. ok
:target. any
:usage. include prologue/epilogue in flow graph
:jusage. プロローグとエピローグをフロー制御可能にします

:option. ol
:target. any
:usage. enable loop optimizations
:jusage. ループ最適化を可能にします

:option. ol+
:target. any
:usage. enable loop unrolling optimizations
:jusage. ループ・アンローリングでループ最適化を可能にします

:option. om
:target. i86 386
:usage. generate inline code for math functions
:jusage. 算術関数をインラインの80x87コードで展開して生成します

:option. on
:target. any
:usage. allow numerically unstable optimizations
:jusage. 数値的にやや不正確になるがより高速な最適化を可能にします

:option. oo
:target. any
:usage. continue compilation if low on memory
:jusage. メモリが足りなくなってもコンパイルを継続します

:option. op
:target. any
:usage. generate consistent floating-point results
:jusage. 一貫した浮動小数点計算の結果を生成します

:option. or
:target. any
:usage. reorder instructions for best pipeline usage
:jusage. 最適なパイプラインを使用するために命令を並べ替えます

:option. os
:target. any
:enumerate. opt_size_time
:timestamp.
:usage. favor code size over execution time in optimizations
:jusage. 実行時間よりコードサイズの最適化を優先します

:option. ot
:target. any
:enumerate. opt_size_time
:timestamp.
:usage. favor execution time over code size in optimizations
:jusage. コードサイズより実行時間の最適化を優先します

:option. ou
:target. any
:usage. all functions must have unique addresses
:jusage. すべての関数はそれぞれ固有のアドレスを必ず持ちます

:option. ox
:target. i86 386
:enumerate. opt_level
:timestamp.
:usage. equivalent to -obmiler -s
:jusage. -obmiler -sと同等

:option. ox
:target. axp ppc mps
:enumerate. opt_level
:timestamp.
:usage. equivalent to -obiler -s
:jusage. -obiler -sと同等

:option. oz
:target. any
:usage. NULL points to valid memory in the target environment
:jusage. NULLは、ターゲット環境内の有効なメモリを指します

:usagechain. . p
:usage. Preprocess source file
:jusage. p ソースファイルを前処理します

:option. pil
:target. any
:nochain.
:usagenochain.
:usage. preprocessor ignores #line directives
:jusage.

:option. pm
:target. any
:nochain.
:usagenochain.
:usage. dump predefined macros to output
:jusage.

:option. p
:target. any
:usage. preprocess source file
:jusage. ソースファイルの前処理

:option. p#
:target. any
:char.
:internal.
:usage. set preprocessor delimiter to something other than '#'
:jusage. プリプロセッサの区切り記号を'#'以外の何かに設定します

:option. pl
:target. any
:usage. insert #line directives
:jusage. #line擬似命令を挿入します

:option. pc
:target. any
:usage. preserve comments
:jusage. コメントを残します

:option. pw
:target. any
:number. checkPPWidth
:usage. wrap output lines at <num> columns. Zero means no wrap.
:jusage. 出力行を<num>桁で折り返します. 0は折り返しません.

:option. q
:target. any
:usage. operate quietly (display only error messages)
:jusage. 無メッセージモードで動作します(エラーメッセージのみ表示されます)

:option. r
:target. i86 386
:usage. save/restore segment registers across calls
:jusage. 関数呼び出しの前後でセグメントレジスタを退避/リストアします

:option. re
:target. 386
:internal.
:usage.  special Neutrino R/W data access code generation
:jusage.

:option. ri
:target. i86 386
:usage. return chars and shorts as ints
:jusage. 全ての関数の引数と戻り値をint型に変換します

:option. rod
:target. any
:path.
:internal.
:usage.  specified <path> contains read-only files
:jusage. 指定された<path>には読み込み専用ファイルが含まれています

:option. s
:target. any
:usage. remove stack overflow checks
:jusage. スタックオーバフロー・チェックを削除します

:option. sg
:target. i86 386
:usage. generate calls to grow the stack
:jusage. スタックを増加する呼び出しを生成します

:option. si
:target. axp
:usage. generate calls to initialize local storage
:jusage. ローカル･メモリを初期化する呼び出しを生成します

:option. st
:target. i86 386
:usage. touch stack through SS first
:jusage. まず最初にSSを通してスタック・タッチします

:option. tp
:target. dbg
:id. . <name>
:usage. set #pragma on( <name> )
:jusage. #pragma on( <name> )を設定します

:option. u
:target. any
:special. scanUndefine [=<name>]
:usage. undefine macro name
:jusage. マクロ名を未定義にします

:option. v
:target. any
:usage. output function declarations to .def file
:jusage. .defファイルに関数宣言を出力します

:option. vcap
:target. 386 axp
:usage. VC++ compatibility: alloca allowed in argument lists
:jusage. VC++ 互換性: 引数リストの中でallocaを使用できます

:usagechain. . w
:usage. Warning control

:option. w
:target. any
:enumerate. warn_level
:number. checkWarnLevel
:usage. set warning level number
:jusage. 警告レベル番号を設定します

:cmt.
:cmt. wcd  and wce uses list of values which are 'C' prefix and a C compiler
:cmt. message number without any prefix
:cmt.
:option. wcd
:target. any
:id.
:multiple.
:usage. disable warning message <id>
:jusage. 警告制御: 警告メッセージ<id>を禁止します

:option. wce
:target. any
:id.
:multiple.
:usage. enable warning message <id>
:jusage. 警告制御: 警告メッセージ <id> の表示をします

:option. we
:target. any
:usage. treat all warnings as errors
:jusage. すべての警告をエラーとして扱います

:option. wo
:target. i86
:usage. warn about problems with overlaid code
:jusage.

:option. wpx
:target. any
:usagenochain.
:internal.
:usage. warn about global prototypes not defined in header file
:jusage.

:option. wx
:target. any
:enumerate. warn_level
:usage. set warning level to maximum setting
:jusage. 警告レベルを最大設定にします

:option. x
:target. any
:usagenochain.
:usage. ignore all ..INCLUDE environment variables
:jusage. ignore all ..INCLUDE environment variables

:option. xgv
:target. 386
:usagenochain.
:internal.
:usage. indexed global variables
:jusage. インデックス付きグローバル変数

:option. xbsa
:target. any
:usagenochain.
:internal.
:usage. do not align segments if at all possible
:jusage.

:option. xd
:target. axp
:internal.
:enumerate. exc_level
:usage. use default exception handler
:jusage.

:option. xx
:target. any
:usagenochain.
:usage. ignore default directories for file search (.,../h,../c,...)
:jusage. ignore default directories for file search (.,../h,../c,...)

:option. z\a
:target. any
:enumerate. iso
:usage. disable extensions (i.e., accept only ISO/ANSI C)
:jusage. 拡張機能を使用不可にします(つまり, ISO/ANSI Cのみ受け付けます)

:option. z\A
:target. any
:enumerate. iso
:usage. disable all extensions (strict ISO/ANSI C)
:jusage. 拡張機能を使用不可にします(つまり, ISO/ANSI Cのみ受け付けます)

:option. z\a99 z\A99
:target. any
:enumerate. cstd
:internal.
:usage. use ISO/ANSI C99 standard
:jusage. use ISO/ANSI C99 standard

:option. z\a11 z\A11
:target. any
:enumerate. cstd
:internal.
:usage. use ISO/ANSI C11 standard
:jusage. use ISO/ANSI C11 standard

:option. z\a17 z\A17
:target. any
:enumerate. cstd
:internal.
:usage. use ISO/ANSI C17 standard
:jusage. use ISO/ANSI C17 standard

:option. z\a23 z\A23
:target. any
:enumerate. cstd
:internal.
:usage. use ISO/ANSI C23 standard
:jusage. use ISO/ANSI C23 standard

:option. z\am z\Am
:target. any
:usage. disable old non-ISO compliant names (macros, symbols)
:jusage. disable old non-ISO compliant names (macros, symbols)

:option. z\astd z\Astd
:target. any
:special. checkSTD =<std>
:number. . 0
:enumerate. cstd
:usage. use specified ISO/ANSI C language standard (c89,c99,c11,c17,c23)
:jusage. use specified ISO/ANSI C language standard (c89,c99,c11,c17,c23)

:option. zc
:target. i86 386
:usage. place const data into the code segment
:jusage. リテラル文字列をコードセグメントに入れます

:option. zdf
:target. i86 386
:enumerate. ds_peg
:usage. DS floats (i.e. not fixed to DGROUP)
:jusage. DSを浮動にします(つまりDGROUPに固定しません)

:option. zdp
:target. i86 386
:enumerate. ds_peg
:usage. DS is pegged to DGROUP
:jusage. DSをDGROUPに固定します

:option. zdl
:target. 386
:usage. load DS directly from DGROUP
:jusage. DGROUPからDSに直接ロードします

:option. ze
:target. any
:enumerate. iso
:usage. enable extensions (i.e., near, far, export, etc.)
:jusage. 拡張機能を使用可能にします(つまり, near, far, export, 等.)

:option. zev
:target. any
:usage. enable arithmetic on void derived types
:jusage.

:option. zfw
:target. i86
:usage. generate FWAIT instructions on 386 and later
:jusage.

:option. zfw
:target. 386
:usage. generate FWAIT instructions
:jusage.

:option. zff
:target. i86 386
:enumerate. fs_peg
:usage. FS floats (i.e. not fixed to a segment)
:jusage. FSを浮動にします(つまり, 1つのセグメントに固定しません)

:option. zfp
:target. i86 386
:enumerate. fs_peg
:usage. FS is pegged to a segment
:jusage. FSを1つのセグメントに固定します

:option. zg
:target. any
:usage. generate function prototypes using base types
:jusage. 基本型を使用した関数プロトタイプを生成します

:option. zgf
:target. i86 386
:enumerate. gs_peg
:usage. GS floats (i.e. not fixed to a segment)
:jusage. GSを浮動にします(つまり, 1つのセグメントに固定しません)

:option. zgp
:target. i86 386
:enumerate. gs_peg
:usage. GS is pegged to a segment
:jusage. GSを1つのセグメントに固定します

:usagechain. . zk
:usage. Multi-byte/Unicode character support

:option. zk0 zk
:target. any
:enumerate. char_set
:usage. Japanese (Kanji, CP 932)
:jusage.

:option. zk1
:target. any
:enumerate. char_set
:usage. Chinese/Taiwanese (Traditional, CP 950)
:jusage.

:option. zk2
:target. any
:enumerate. char_set
:usage. Korean (Wansung, CP 949)
:jusage.

:option. zk3
:target. any
:enumerate. char_set
:usage. Chinese (Simplified, CP 936)
:jusage.

:option. zk0u
:target. any
:enumerate. char_set
:usage. translate double-byte Kanji to Unicode
:jusage. 2バイト漢字をUnicodeに変換します

:option. zkl
:target. any
:enumerate. char_set
:usage. local installed language
:jusage. 2バイト文字サポート: ローカルにインストールされた言語

:option. zku8
:target. any
:enumerate. char_set
:usage. Unicode UTF-8
:jusage.

:option. zku
:target. any
:enumerate. char_set
:number.
:usage. load Unicode translate table for specified code page
:jusage. 指定したコードページのUnicode変換テーブルをロードします

:option. zl
:target. any
:usage. remove default library information
:jusage. デフォルト･ライブラリ情報を削除します

:option. zld
:target. any
:usage. remove file dependency information
:jusage. ファイル依存情報を削除します

:option. zlf
:target. any
:usage. always generate default library information
:jusage. デフォルト･ライブラリ情報を常に生成します

:option. zls
:target. any
:usage. remove automatically inserted symbols
:jusage.

:option. zi
:target. dbg
:usage. dump informational statistics to stdout
:jusage. 情報として統計値をstdoutに出力します

:option. zm
:target. any
:usage. emit functions in separate segments
:jusage. 各関数を別のセグメントに入れます

:option. zp
:target. any
:number. checkPacking
:usage. pack structure members with alignment {1,2,4,8,16}
:jusage. 構造体メンバーを{1,2,4,8,16}に整列してパックします

:option. zpw
:target. any
:usage. output warning when padding is added in a class
:jusage. クラスにパディングが追加されたときに警告します

:option. zps
:target. axp
:usage. always align structs on qword boundaries
:jusage.

:option. zq
:target. any
:usage. operate quietly (display only error messages)
:jusage. 無メッセージモードで動作します(エラーメッセージのみ表示されます)

:option. zro
:target. i86 386
:enumerate. fp_rounding
:usage. omit floating point rounding calls (non ANSI)
:jusage.

:option. zri
:target. i86 386
:enumerate. fp_rounding
:usage. inline floating point rounding calls
:jusage.

:option. zs
:target. any
:usage. syntax check only
:jusage. 構文チェックのみを行います

:option. zt
:target. i86 386
:number. checkDataThreshold 256
:usage. far data threshold (i.e., larger objects go in far memory)
:jusage. farデータ敷居値(つまり, 敷居値より大きいオブジェクトをfarメモリに置きます)

:option. zu
:target. i86 386
:usage. SS != DGROUP (i.e., do not assume stack is in data segment)
:jusage. SS != DGROUP (つまり, スタックがデータセグメントにあると仮定しません)

:option. z\w
:target. i86
:enumerate. win
:usage. generate code for Microsoft Windows
:jusage. Microsoft Windows用のコードを生成します

:option. z\W
:target. i86
:enumerate. win
:usage. more efficient Microsoft Windows entry sequences
:jusage. より効果的なMicrosoft Windowsエントリコード列を生成します

:option. zw
:target. 386
:enumerate. win
:usage. generate code for Microsoft Windows
:jusage. Microsoft Windows用のコードを生成します

:option. z\ws
:target. i86
:enumerate. win
:usage. generate code for Microsoft Windows with smart callbacks
:jusage. スマート･コールバックをするMicrosoft Windows用コードを生成します

:option. z\Ws
:target. i86
:enumerate. win
:usage. generate code for Microsoft Windows with smart callbacks
:jusage. スマート･コールバックをするMicrosoft Windows用コードを生成します

:option. zz
:target. 386
:usage. remove "@size" from __stdcall names (10.0 compatible)
:jusage. remove "@size" from __stdcall names (10.0 compatible)
