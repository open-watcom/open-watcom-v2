# DOS/32A DOS Extender Builder Control file
# =========================================

set PROJNAME=dos32a

set PROJDIR=<CWD>

[ INCLUDE "<OWROOT>/build/prolog.ctl" ]

[ INCLUDE "<OWROOT>/build/defrule.ctl" ]

[ BLOCK <BLDRULE> rel ]
#======================
    cdsay <PROJDIR>

[ BLOCK <BLDRULE> rel cprel ]
#============================
    <CCCMD> dosi86/*.exe                                "<OWRELROOT>/binw/"
    <CCCMD> dos386/*.exe                                "<OWRELROOT>/binw/"
    <CCCMD> "<OWROOT>/contrib/extender/dos32a/license.txt" "<OWRELROOT>/binw/license.d32"
    <CCCMD> "<OWROOT>/contrib/extender/dos32a/docs/readme.txt" "<OWRELROOT>/binw/readme.d32"
    <CCCMD> nt386/*.exe                                 "<OWRELROOT>/binnt/"
    <CCCMD> ntx64/*.exe                                 "<OWRELROOT>/binnt64/"
    <CCCMD> linux386/sb.exe                             "<OWRELROOT>/binl/sb"
    <CCCMD> linux386/sc.exe                             "<OWRELROOT>/binl/sc"
    <CCCMD> linux386/ss.exe                             "<OWRELROOT>/binl/ss"
    <CCCMD> linux386/sver.exe                           "<OWRELROOT>/binl/sver"
    <CCCMD> linuxx64/sb.exe                             "<OWRELROOT>/binl64/sb"
    <CCCMD> linuxx64/sc.exe                             "<OWRELROOT>/binl64/sc"
    <CCCMD> linuxx64/ss.exe                             "<OWRELROOT>/binl64/ss"
    <CCCMD> linuxx64/sver.exe                           "<OWRELROOT>/binl64/sver"
    <CCCMD> os2386/*.exe                                "<OWRELROOT>/binp/"

[ BLOCK . . ]

[ INCLUDE "<OWROOT>/build/epilog.ctl" ]
