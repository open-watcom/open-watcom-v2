/****************************************************************************
*
*                            Open Watcom Project
*
* Copyright (c) 2002-2026 The Open Watcom Contributors. All Rights Reserved.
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
* Description:  OS/2 Dialog related semantic actions.
*
****************************************************************************/


/*
 * The data structures for OS/2 dialog templates are as follows:
 *
 * struct DLGTEMPLATE {
 *     USHORT      cbTemplate;         // Template size
 *     USHORT      type;               // Dialog type - always zero?
 *     USHORT      codepage;           // Dialog codepage
 *     USHORT      offadlgti;          // Offset to first item
 *     USHORT      fsTemplateStatus;   // Template status flags
 *     USHORT      iItemFocus;         // Index to initial focus window
 *     USHORT      coffPresParams;     // Offset to presentation parameters
 *     DLGTIITEM   adlgti[1];          // Array of item templates
 * }
 *
 * struct DLGTITEM {
 *     USHORT      fsItemStatus;       // Item status flags
 *     USHORT      cChildren;          // Number of child windows
 *     USHORT      cchClassName;       // Number of chars in class name
 *     USHORT      offClassName;       // Offset to class name
 *     USHORT      cchText;            // Number of chars in window text
 *     USHORT      offText;            // Offset to window text
 *     ULONG       flStyle;            // Window style
 *     USHORT      x;                  // X coordinate
 *     USHORT      y;                  // Y coordinate
 *     USHORT      cx;                 // Width
 *     USHORT      cy;                 // Height
 *     USHORT      id;                 // Window ID
 *     USHORT      offPresParams;      // Offset to presentation parameters
 *     USHORT      offCtlData;         // Offset to class specific data
 * }
 *
 */

#include <assert.h>
#include "global.h"
#include "rcerrors.h"
#include "semantic.h"
#include "semantc2.h"
#include "layer0.h"
#include "rcrtns.h"
#include "reserr.h"
#include "rccore.h"


static bool WriteOS2DialogBoxItems( char *tmpldata, size_t size, FILE *fp )
/*************************************************************************/
{
    if( RESWRITE( fp, tmpldata, size ) != size ) {
        WRES_ERROR( WRS_WRITE_FAILED );
        return( true );
    } else {
        return( false );
    }
}

static void InitOS2DialogBoxHeader( DialogHeaderOS2 *header, uint_32 codepage, size_t size )
/******************************************************************************************/
{
    header->Size             = DialogHeaderOS2_FILESIZE + size;
    header->Type             = 0;
    header->Codepage         = codepage;
    header->OffsetFirstTmpl  = 14;
    header->TemplateStatus   = 1;
    header->ItemFocus        = (uint_16)-1;
    header->OffsetPresParams = 0;
}

static bool WriteOS2DialogBoxHeader( DialogHeaderOS2 *header, FILE *fp )
/**********************************************************************/
{
    bool    error;

    error = ResWriteUint16( fp, header->Size );
    if( !error ) {
        error = ResWriteUint16( fp, header->Type );
    }
    if( !error ) {
        error = ResWriteUint16( fp, header->Codepage );
    }
    if( !error ) {
        error = ResWriteUint16( fp, header->OffsetFirstTmpl );
    }
    if( !error ) {
        error = ResWriteUint16( fp, header->TemplateStatus );
    }
    if( !error ) {
        error = ResWriteUint16( fp, header->ItemFocus );
    }
    if( !error ) {
        error = ResWriteUint16( fp, header->OffsetPresParams );
    }
    return( error );
}

static FullDialogCtrlListOS2 *SemOS2EmptyDialogCtrlList( void )
/*************************************************************/
{
    FullDialogCtrlListOS2     *newlist;

    newlist = MemAllocSafe( sizeof( FullDialogCtrlListOS2 ) );
    newlist->head = NULL;
    newlist->tail = NULL;
    newlist->numctrls = 0;
    return( newlist );
}

FullDialogCtrlListOS2 *SemOS2AddDialogCtrlList( FullDialogCtrlListOS2 *list,
                    FullDialogBoxControlOS2 *ctrl, DataElemList *dataList,
                    PresParamListOS2 *presparams )
/***************************************************************************/
{
    /* unused parameters */ (void)presparams;

    if( list == NULL ) {
        list = SemOS2EmptyDialogCtrlList();
    }
    if( ctrl != NULL ) {
        ctrl->dataListHead = dataList;
//        ctrl->presParams   = presparams;
        ResAddLLItemAtEnd( (void **)&(list->head), (void **)&(list->tail), ctrl );
        list->numctrls++;
    }
    return( list );
}

static FullDialogBoxControlOS2 *SemOS2InitDialogCtrl( void )
/**********************************************************/
{
    FullDialogBoxControlOS2     *newctrl;

    newctrl = MemAllocSafe( sizeof( FullDialogBoxControlOS2 ) );
    newctrl->next = NULL;
    newctrl->prev = NULL;
    newctrl->children = NULL;
    newctrl->framectl = 0;
    newctrl->presParams = NULL;

    return( newctrl );
}

/*
 * These are the default styles used for OS/2 dialog box controls
 * statments except the CONTROL statement (see rcos2.y for that).
 */
#define DEF_AUTOCHECKBOX     (OS2_BS_AUTOCHECKBOX|OS2_WS_VISIBLE|OS2_WS_TABSTOP)
#define DEF_AUTORADIOBUTTON  (OS2_BS_AUTORADIOBUTTON|OS2_WS_VISIBLE)
#define DEF_CHECKBOX         (OS2_BS_CHECKBOX|OS2_WS_VISIBLE|OS2_WS_TABSTOP)
#define DEF_COMBOBOX         (OS2_CBS_SIMPLE|OS2_WS_VISIBLE|OS2_WS_TABSTOP)
#define DEF_CONTAINER        (OS2_WS_VISIBLE|OS2_WS_TABSTOP)
#define DEF_CTEXT            (OS2_SS_TEXT|OS2_DT_CENTER|OS2_WS_VISIBLE|OS2_WS_GROUP)
#define DEF_DEFPUSHBUTTON    (OS2_BS_DEFAULT|OS2_BS_PUSHBUTTON|OS2_WS_VISIBLE|OS2_WS_TABSTOP)
#define DEF_EDITTEXT         (OS2_ES_AUTOSCROLL|OS2_WS_VISIBLE|OS2_WS_TABSTOP)
#define DEF_GROUPBOX         (OS2_SS_GROUPBOX|OS2_WS_VISIBLE|OS2_WS_GROUP)
#define DEF_ICON             (OS2_SS_ICON|OS2_WS_VISIBLE)
#define DEF_LISTBOX          (OS2_WS_VISIBLE|OS2_WS_TABSTOP)
#define DEF_LTEXT            (OS2_SS_TEXT|OS2_DT_LEFT|OS2_WS_VISIBLE|OS2_WS_GROUP)
#define DEF_MLE              (OS2_MLS_BORDER|OS2_WS_VISIBLE|OS2_WS_TABSTOP)
#define DEF_NOTEBOOK         (OS2_WS_VISIBLE|OS2_WS_TABSTOP)
#define DEF_PUSHBUTTON       (OS2_BS_PUSHBUTTON|OS2_WS_VISIBLE|OS2_WS_TABSTOP)
#define DEF_RADIOBUTTON      (OS2_BS_RADIOBUTTON|OS2_WS_VISIBLE)
#define DEF_RTEXT            (OS2_SS_TEXT|OS2_DT_RIGHT|OS2_WS_VISIBLE|OS2_WS_GROUP)
#define DEF_SLIDER           (OS2_WS_VISIBLE|OS2_WS_TABSTOP)
#define DEF_SPINBUTTON       (OS2_WS_VISIBLE|OS2_WS_TABSTOP)
#define DEF_VALUESET         (OS2_WS_VISIBLE|OS2_WS_TABSTOP)

static ResNameOrOrdinal *OS2CanonicalControlClass( ResNameOrOrdinal *cclass )
{
    ResNameOrOrdinal    *new_cclass;

    if( cclass->ord.fFlag == 0xff ) {
        new_cclass = ResNumToNameOrOrdinal( cclass->ord.wOrdinalID );
    } else {
        /*
         * Code for converting from a Control class name to an ordinal
         * can be placed here.
         */
        new_cclass = ResStrToNameOrOrdinal( cclass->name );
    }
    return( new_cclass );
}

FullDialogBoxControlOS2 *SemOS2NewDialogCtrl( YYTOKENTYPE token,
                                    FullDialogCtrlOptionsOS2 opts,
                                    PresParamListOS2 *presparams )
/****************************************************************/
{
    FullDialogBoxControlOS2     *newctrl;
    uint_32                     style_mask; /* for the style of the control */
    uint_32                     style_value;
    uint_32                     defstyle;
    uint_32                     style;
    uint_16                     ctlClass;
    ResNameOrOrdinal            *cclass;

    switch( token ) {
    case Y_AUTOCHECKBOX:
        ctlClass = OS2_WC_BUTTON;
        defstyle = DEF_AUTOCHECKBOX;
        break;
    case Y_AUTORADIOBUTTON:
        ctlClass = OS2_WC_BUTTON;
        defstyle = DEF_AUTORADIOBUTTON;
        break;
    case Y_CHECKBOX:
        ctlClass = OS2_WC_BUTTON;
        defstyle = DEF_CHECKBOX;
        break;
    case Y_COMBOBOX:
        ctlClass = OS2_WC_COMBOBOX;
        defstyle = DEF_COMBOBOX;
        break;
    case Y_CONTAINER:
        ctlClass = OS2_WC_CONTAINER;
        defstyle = DEF_CONTAINER;
        break;
    case Y_CTEXT:
        ctlClass = OS2_WC_STATIC;
        defstyle = DEF_CTEXT;
        break;
    case Y_DEFPUSHBUTTON:
        ctlClass = OS2_WC_BUTTON;
        defstyle = DEF_DEFPUSHBUTTON;
        break;
    case Y_EDITTEXT:
        ctlClass = OS2_WC_ENTRYFIELD;
        defstyle = DEF_EDITTEXT;
        break;
    case Y_GROUPBOX:
        ctlClass = OS2_WC_STATIC;
        defstyle = DEF_GROUPBOX;
        break;
    case Y_ICON:
        ctlClass = OS2_WC_STATIC;
        defstyle = DEF_ICON;
        break;
    case Y_LISTBOX:
        ctlClass = OS2_WC_LISTBOX;
        defstyle = DEF_LISTBOX;
        break;
    case Y_LTEXT:
        ctlClass = OS2_WC_STATIC;
        defstyle = DEF_LTEXT;
        break;
    case Y_MLE:
        ctlClass = OS2_WC_MLE;
        defstyle = DEF_MLE;
        break;
    case Y_NOTEBOOK:
        ctlClass = OS2_WC_NOTEBOOK;
        defstyle = DEF_NOTEBOOK;
        break;
    case Y_PUSHBUTTON:
        ctlClass = OS2_WC_BUTTON;
        defstyle = DEF_PUSHBUTTON;
        break;
    case Y_RTEXT:
        ctlClass = OS2_WC_STATIC;
        defstyle = DEF_RTEXT;
        break;
    case Y_RADIOBUTTON:
        ctlClass = OS2_WC_BUTTON;
        defstyle = DEF_RADIOBUTTON;
        break;
    case Y_SLIDER:
        ctlClass = OS2_WC_SLIDER;
        defstyle = DEF_SLIDER;
        break;
    case Y_SPINBUTTON:
        ctlClass = OS2_WC_SPINBUTTON;
        defstyle = DEF_SPINBUTTON;
        break;
    case Y_VALUESET:
        ctlClass = OS2_WC_VALUESET;
        defstyle = DEF_VALUESET;
        break;
    default:
        assert( 0 );
        ctlClass = defstyle = 0;
    }

    newctrl = SemOS2InitDialogCtrl();
    cclass = ResNumToNameOrOrdinal( ctlClass );

    style_mask  = opts.Style.Mask;
    style_value = opts.Style.Value;
    style = (style_mask & style_value) | (~style_mask & defstyle);

    newctrl->ctrl.ID         = opts.ID;
    newctrl->ctrl.SizeInfo   = opts.SizeInfo;
    newctrl->ctrl.Text       = opts.Text;
    newctrl->ctrl.ClassID    = cclass;
    newctrl->ctrl.Style      = style;
    /*
     * ExtraBytes is 0 for all predefined controls
     */
    newctrl->ctrl.ExtraBytes = 0;
    newctrl->presParams      = presparams;

    return( newctrl );
} /* SemOS2NewDialogCtrl */


static void SemOS2FreePresParamList( PresParamListOS2 *list )
/***********************************************************/
{
    PresParamsOS2       *currparam;

    if( list == NULL )
        return;

    while( (currparam = list->head) != NULL ) {
        list->head = currparam->next;
        MemFree( currparam->Name );
        SemFreeDataElemList( currparam->dataList );
        MemFree( currparam );
    }
    MemFree( list );
}

static void SemOS2FreeDialogCtrlList( FullDialogCtrlListOS2 *list )
/*****************************************************************/
{
    FullDialogBoxControlOS2     *ctrl;

    while( (ctrl = list->head) != NULL ) {
        list->head = ctrl->next;
        /*
         * free the contents of pointers within the structure
         */
        if( ctrl->ctrl.ClassID != NULL ) {
            MemFree( ctrl->ctrl.ClassID );
        }
        if( ctrl->ctrl.Text != NULL ) {
            MemFree( ctrl->ctrl.Text );
        }
        if( ctrl->children != NULL )
            SemOS2FreeDialogCtrlList( ctrl->children );

        SemFreeDataElemList( ctrl->dataListHead );
        SemOS2FreePresParamList( ctrl->presParams );
        MemFree( ctrl );
    }
    MemFree( list );

} /* SemOS2FreeDialogCtrlList */

static size_t SemOS2CountBytes( DataElemList *list )
/**************************************************/
{
    DataElemList        *travptr;
    size_t              bytes;
    unsigned            i;

    bytes = 0;
    for( travptr = list; travptr != NULL; travptr = travptr->next ) {
        for( i = 0; i < travptr->count; i++ ) {
            if( travptr->data[i].IsString ) {
                bytes += travptr->data[i].StrLen + 1;
            } else {
                bytes += 2;
            }
        }
    }
    return( bytes );
}

static size_t SemOS2CountPresParams( PresParamListOS2 *list )
/***********************************************************/
{
    PresParamsOS2       *presparams;
    DataElemList        *travptr;
    size_t              bytes;
    unsigned            i;

    if( list == NULL )
        return( 0 );

    bytes = 0;
    for( presparams = list->head; presparams != NULL; presparams = presparams->next ) {
        size_t  parmsize;

        bytes += 4; // Presparam ID or name length
        if( presparams->Name->ord.fFlag != 0xFF )         // Presparam has name
            bytes += strlen( presparams->Name->name ) + 1 + 8;

        bytes += 4; // Size of presparams data that follow
        parmsize = 0;
        for( travptr = presparams->dataList; travptr != NULL; travptr = travptr->next ) {
            for( i = 0; i < travptr->count; i++ ) {
                if( travptr->data[i].IsString ) {
                    parmsize += travptr->data[i].StrLen + 1;
                } else {
                    parmsize += 4;  // Data elements are ULONGs
                }
            }
        }
        bytes += parmsize;
        presparams->size = parmsize;
    }
    list->size = bytes;

    return( bytes + 4 );    // Add an ULONG for presparams size
}

static size_t SemOS2DumpPresParams( char *ptr, PresParamListOS2 *list )
/*********************************************************************/
{
    PresParamsOS2       *presparams;
    DataElemList        *travptr;
    size_t              bytes;
    unsigned            i;
    size_t              len;


    if( list == NULL )
        return( 0 );

    // Total size of presparams
    MPUT_32_UN( ptr, list->size );
    bytes = 4;
    ptr  += 4;

    for( presparams = list->head; presparams != NULL; presparams = presparams->next ) {
        // Presparam ID or name length
        if( presparams->Name->ord.fFlag != 0xFF ) {       // Presparam has name
            len     = strlen( presparams->Name->name ) + 1;
            MPUT_32_UN( ptr, 0 );           // First ULONG is 0 to indicate this isn't numeric ID
            ptr += 4;
            MPUT_32_UN( ptr, len );         // Next is string len
            ptr += 4;
            strcpy( ptr, presparams->Name->name );
            ptr += len;
            /*
             * A named presentation parameter is stored as a name prefix
             * followed by the normal PARAM structure.  PARAM.id is
             * initialized to -1; the preceding name is converted to a
             * string atom when the dialog template is loaded.
             */
            MPUT_32_UN( ptr, (uint_32)-1 );
            ptr    += 4;
            bytes  += len + 12;
        } else {
            MPUT_32_UN( ptr, presparams->Name->ord.wOrdinalID );
            ptr    += 4;
            bytes  += 4;
        }

        // Following is the size of presparam data
        MPUT_32_UN( ptr, presparams->size );
        ptr   += 4;
        bytes += 4;

        for( travptr = presparams->dataList; travptr != NULL; travptr = travptr->next ) {
            for( i = 0; i < travptr->count; i++ ) {
                if( travptr->data[i].IsString ) {
                    len    = travptr->data[i].StrLen + 1;
                    strncpy( ptr, travptr->data[i].Item.String, len ); // String is next
                    ptr   += len;
                    bytes += len;
                } else {
                    MPUT_32_UN( ptr, travptr->data[i].Item.Num );
                    ptr   += 4;
                    bytes += 4;         // Data elements are ULONGs
                }
            }
        }
    }
    list->size = bytes;

    return( bytes );
}

static size_t SemOS2DumpCtlData( char *ptr, DataElemList *list )
/**************************************************************/
{
    DataElemList        *travptr;
    size_t              bytes;
    size_t              len;
    unsigned            i;

    bytes = 0;
    for( travptr = list; travptr != NULL; travptr = travptr->next ) {
        for( i = 0; i < travptr->count; i++ ) {
            if( travptr->data[i].IsString ) {
                len = travptr->data[i].StrLen + 1;
                strncpy( ptr, travptr->data[i].Item.String, len );
                bytes += len;
                ptr   += len;
            } else {
                MPUT_16_UN( ptr, travptr->data[i].Item.Num );
                bytes += 2;
                ptr   += 2;
            }
        }
    }

    return( bytes );
}

static size_t SemOS2CalcControlSize( FullDialogCtrlListOS2 *ctrls )
/*****************************************************************/
{
    FullDialogBoxControlOS2 *ctrl;
    DialogBoxControl        *control;
    size_t                  size;

    size = 0;
    for( ctrl = ctrls->head; ctrl != NULL; ctrl = ctrl->next ) {
        control = &(ctrl->ctrl);
        size += sizeof( DialogTemplateItemOS2 );
        if( control->ClassID->ord.fFlag != 0xff )   // Class name length if provided
            size += strlen( control->ClassID->name ) + 1;
        if( control->Text != NULL ) {               // Conrol text if provided
            if( control->Text->ord.fFlag == 0xFF ) {        // We have ID
                size += 3;
            } else {
                size += strlen( control->Text->name ) + 1;  // We have name
            }
        } else {
            size += 1;
        }
        size += control->ExtraBytes;
        size += SemOS2CountBytes( ctrl->dataListHead );
        size += SemOS2CountPresParams( ctrl->presParams );

        if( ctrl->children != NULL ) {          // Add size of all children
            size += SemOS2CalcControlSize( ctrl->children );
        }
    }
    return( size );
}

static char *SemOS2BuildTemplateItemsArray( char *ptr, FullDialogCtrlListOS2 *ctrls )
/***********************************************************************************/
{
    FullDialogBoxControlOS2     *ctrl;
    DialogBoxControl            *control;
    DialogTemplateItemOS2       *tmpl;

    /*
     * Create the DLGTITEM array and fill in whatever data
     * we know at this point.
     */
    tmpl = (DialogTemplateItemOS2 *)ptr;
    for( ctrl = ctrls->head; ctrl != NULL; ctrl = ctrl->next ) {
        control = &(ctrl->ctrl);
        tmpl->fsItemStatus  = 0;
        tmpl->offClassName  = 0;
        tmpl->offText       = 0;
        tmpl->flStyle       = control->Style;
        tmpl->x             = control->SizeInfo.x;
        tmpl->y             = control->SizeInfo.y;
        tmpl->cx            = control->SizeInfo.width;
        tmpl->cy            = control->SizeInfo.height;
        tmpl->id            = control->ID;
        tmpl->offPresParams = (uint_16)-1;
        tmpl->offCtlData    = (uint_16)-1;

        if( control->ClassID->ord.fFlag != 0xff ) {
            tmpl->cchClassName = strlen( control->ClassID->name );
        } else {
            tmpl->cchClassName = 0;
            tmpl->offClassName = control->ClassID->ord.wOrdinalID;
        }

        if( control->Text != NULL ) {
            if( control->Text->ord.fFlag == 0xFF ) {
                tmpl->cchText = 3;
            } else {
                tmpl->cchText = strlen( control->Text->name );
            }
        } else {
            tmpl->cchText = 0;
        }
        ctrl->tmpl = tmpl;  // Save the pointer to DLGTITEM so we can update it later

        ptr += sizeof( DialogTemplateItemOS2 );
        if( ctrl->children != NULL ) {   // Process all children
            ptr = SemOS2BuildTemplateItemsArray( ptr, ctrl->children );
            tmpl->cChildren = ctrl->children->numctrls;
        } else {
            tmpl->cChildren = 0;
        }
        tmpl = (DialogTemplateItemOS2 *)ptr;
    }

    return( ptr );
}

static char *SemOS2DumpTemplateItemsData( char *base, char *ptr,
                                FullDialogCtrlListOS2 *ctrls )
/***************************************************************/
{
    FullDialogBoxControlOS2     *ctrl;
    DialogBoxControl            *control;
    DialogTemplateItemOS2       *tmpl;

    /*
     * Dump all strings etc. into the resource image and update the
     * offsets as appropriate.
     */
    for( ctrl = ctrls->head; ctrl != NULL; ctrl = ctrl->next ) {
        control = &(ctrl->ctrl);
        tmpl    = ctrl->tmpl;
        /*
         * Write out class name if provided
         */
        if( control->ClassID->ord.fFlag != 0xff ) {
            strcpy( ptr, control->ClassID->name );
            tmpl->offClassName = (uint_16)( ptr - base + DialogHeaderOS2_FILESIZE );
            ptr += tmpl->cchClassName + 1;
        }
        /*
         * IBM's RC always stores at least one character of text
         * even if no text is provided; it could be a buglet but we'll
         * do the same for compatibility.
         */
        tmpl->offText = (uint_16)( ptr - base + DialogHeaderOS2_FILESIZE );
        if( control->Text != NULL ) {
            if( control->Text->ord.fFlag == 0xFF ) {
                memcpy( ptr, control->Text->name, 3 );
                ptr += 3;
            } else {
                strcpy( ptr, control->Text->name );
                ptr += tmpl->cchText + 1;
            }
        } else {
            *ptr++ = '\0';
        }

        // Write out class data if provided
        if( control->ExtraBytes ) {
            memcpy( ptr, &ctrl->framectl, sizeof( uint_32 ) );
            tmpl->offCtlData = (uint_16)( ptr - base + DialogHeaderOS2_FILESIZE );
            ptr += control->ExtraBytes;
            // Write out class data if provided
            ptr += SemOS2DumpCtlData( ptr, ctrl->dataListHead );
        } else {
            if( ctrl->dataListHead != NULL ) {
                tmpl->offCtlData = (uint_16)( ptr - base + DialogHeaderOS2_FILESIZE );
                ptr += SemOS2DumpCtlData( ptr, ctrl->dataListHead );
            }
        }

        if( ctrl->presParams != NULL ) {
            tmpl->offPresParams = (uint_16)( ptr - base + DialogHeaderOS2_FILESIZE );
            ptr += SemOS2DumpPresParams( ptr, ctrl->presParams );
        }

        if( ctrl->children != NULL ) {  // Process all children
            ptr = SemOS2DumpTemplateItemsData( base, ptr, ctrl->children );
        }
    }

    return( ptr );
}

/*
 * The OS/2 dialog templates present us with a problem because the
 * template items contain a number of offsets that are not known until
 * the template is processed; this means we cannot just start spitting
 * the data into a file. Instead we build an in-memory image of the
 * resource (the size must be < 64K) and then dump the entire resource
 * into the file - which certainly shouldn't hurt performance either.
 */
void SemOS2WriteDialogTemplate( WResID *res_id, ResMemFlags res_flags,
                                       uint_32 codepage,
                                       FullDialogCtrlListOS2 *ctrls )
/*********************************************************************/
{
    ResLocation              loc;
    int                      err_code;
    bool                     error;
    size_t                   size;
    DialogHeaderOS2          head;
    char                     *tmpl;
    char                     *ptr;

    size = SemOS2CalcControlSize( ctrls );
    if( size + DialogHeaderOS2_FILESIZE > 65536 ) {
        // TODO: Error, template is too big
    }
    InitOS2DialogBoxHeader( &head, codepage, size );

    // Create the DLGTITEM array in memory
    ptr = tmpl = MemAllocSafe( size );

    ptr = SemOS2BuildTemplateItemsArray( ptr, ctrls );

    // Dump all other data into memory and update the offsets
    SemOS2DumpTemplateItemsData( tmpl, ptr, ctrls );

    // Write the resource to file
    loc.start = SemStartResource();

    error = WriteOS2DialogBoxHeader( &head, CurrResFile.fp );
    if( !error ) {
        error = WriteOS2DialogBoxItems( tmpl, size, CurrResFile.fp );
    }
    if( error ) {
        err_code = LastWresErr();
        RcError( RCMSG_WRITTING_RES, CurrResFile.filename, strerror( err_code )  );
        ErrorHasOccured = true;
    } else {
        loc.len = SemEndResource( loc.start );
        SemAddResourceAndFree( res_id, WResIDFromNum( OS2_RT_DIALOG ), res_flags, loc );
    }
    MemFree( tmpl );
    SemOS2FreeDialogCtrlList( ctrls );

} /* SemOS2WriteDialogTemplate */


FullDialogBoxControlOS2 *SemOS2SetControlData( ResNameOrOrdinal *name,
                    uint_16 id, DialogSizeInfo SizeInfo, ResNameOrOrdinal *ctlclassname,
                    IntMask style, FullDialogCtrlListOS2 *childctls,
                    PresParamListOS2 *presparams )
/**************************************************************************************/
{
    FullDialogBoxControlOS2     *control;

    control = SemOS2InitDialogCtrl();

    control->ctrl.ID         = id;
    control->ctrl.SizeInfo   = SizeInfo;
    control->ctrl.Text       = name;
    control->ctrl.ClassID    = OS2CanonicalControlClass( ctlclassname );
    control->ctrl.Style      = style.Value;
    control->children        = childctls;
    control->ctrl.ExtraBytes = 0;
    control->presParams      = presparams;
    MemFree( ctlclassname );

    return( control );
}

FullDialogBoxControlOS2 *SemOS2SetWndData( ResNameOrOrdinal *name,
                    uint_32 id, DialogSizeInfo SizeInfo, ResNameOrOrdinal *ctlclassname,
                    IntMask style, IntMask framectl, PresParamListOS2 *presparams,
                    FullDialogCtrlListOS2 *childctls )
/**************************************************************************************/
{
    FullDialogBoxControlOS2     *control;

    control = SemOS2InitDialogCtrl();

    control->ctrl.ID         = id;
    control->ctrl.SizeInfo   = SizeInfo;
    control->ctrl.Text       = name;
    control->ctrl.ClassID    = OS2CanonicalControlClass( ctlclassname );
    control->ctrl.Style      = style.Value;
    control->children        = childctls;
    control->ctrl.ExtraBytes = 4;
    control->framectl        = framectl.Value;
    control->presParams      = presparams;
    MemFree( ctlclassname );

    return( control );
}

FullDialogBoxControlOS2 *SemOS2SetWindowData( FullDialogCtrlOptionsOS2 opts,
                    IntMask framectl, PresParamListOS2 *presparams,
                    FullDialogCtrlListOS2 *childctls, YYTOKENTYPE token )
/**************************************************************************/
{
    FullDialogBoxControlOS2 *control;
    uint_32                 style;
    uint_32                 defstyle;
    uint_32                 style_mask; /* for the style of the control */
    uint_32                 style_value;

    control = SemOS2InitDialogCtrl();

    if( token == Y_FRAME ) {
        defstyle = OS2_WS_VISIBLE;
    } else {
        /*
         * it's gotta be a Y_DIALOG
         */
        defstyle = OS2_WS_CLIPSIBLINGS | OS2_WS_SAVEBITS | OS2_FS_DLGBORDER;
    }
    style_mask  = opts.Style.Mask;
    style_value = opts.Style.Value;
    style = (style_mask & style_value) | (~style_mask & defstyle);
    /*
     * IBM's RC is trying to be clever
     */
    if( framectl.Value & OS2_FCF_SIZEBORDER )
        style &= ~OS2_FS_DLGBORDER;

    control->ctrl.ID         = opts.ID;
    control->ctrl.SizeInfo   = opts.SizeInfo;
    control->ctrl.Text       = opts.Text;
    control->ctrl.ClassID    = ResNumToNameOrOrdinal( OS2_WC_FRAME );
    control->ctrl.Style      = style;
    control->children        = childctls;
    control->ctrl.ExtraBytes = 4;   // Frame control data
    control->framectl        = framectl.Value;
    control->presParams      = presparams;

    return( control );
}

void SemOS2AddDlgincResource( WResID *res_id, char *filename )
/************************************************************/
{
    ResLocation loc;
    bool        error;
    int         err_code;

    loc.start = SemStartResource();
    error = ResWriteString( filename, CurrResFile.fp );
    if( error ) {
        err_code = LastWresErr();
        RcError( RCMSG_WRITTING_RES, CurrResFile.filename, strerror( err_code ) );
        ErrorHasOccured = true;
    } else {
        loc.len = SemEndResource( loc.start );
        SemAddResourceAndFree( res_id, WResIDFromNum( OS2_RT_DLGINCLUDE ), DEFAULT_FLAGS_MDP, loc );
    }
    MemFree( filename );
}

PresParamListOS2 *SemOS2AppendPresParam( PresParamListOS2 *list, PresParamsOS2 presparams )
/*****************************************************************************************/
{
    PresParamsOS2       *params;

    if( list == NULL ) {
        list = MemAllocSafe( sizeof( PresParamListOS2 ) );
        list->head = NULL;
        list->tail = NULL;
    }
    params = MemAllocSafe( sizeof( PresParamsOS2 ) );
    *params = presparams;
    ResAddLLItemAtEnd( (void **)&(list->head), (void **)&(list->tail), params );
    return( list );
}
