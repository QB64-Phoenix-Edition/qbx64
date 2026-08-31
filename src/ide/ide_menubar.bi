$INCLUDEONCE

'$INCLUDE:'ide_shortcut.bi'

CONST MNUBAR_MAX_ITEMS = 16

DIM SHARED __MnuBar_Count AS LONG
DIM SHARED __MnuBar_ItemId(1 TO MNUBAR_MAX_ITEMS) AS LONG
DIM SHARED __MnuBar_Caption(1 TO MNUBAR_MAX_ITEMS) AS STRING
DIM SHARED __MnuBar_X(1 TO MNUBAR_MAX_ITEMS) AS LONG
DIM SHARED __MnuBar_W(1 TO MNUBAR_MAX_ITEMS) AS LONG

SUB MnuBar_Init
    __MnuBar_Count = 0
END SUB

SUB MnuBar_AddItem (BYVAL itemId AS LONG, BYVAL caption AS STRING)
    DIM idx AS LONG
    DIM itemWidth AS LONG

    idx = __MnuBar_Count + 1
    IF idx > MNUBAR_MAX_ITEMS THEN EXIT SUB

    itemWidth = LEN(Tui_AccelStrip(caption)) + 2
    IF idx = 1 THEN
        __MnuBar_X(idx) = 2
    ELSE
        __MnuBar_X(idx) = __MnuBar_X(idx - 1) + __MnuBar_W(idx - 1)
    END IF

    __MnuBar_Count = idx
    __MnuBar_ItemId(idx) = itemId
    __MnuBar_Caption(idx) = caption
    __MnuBar_W(idx) = itemWidth
END SUB

FUNCTION MnuBar_FindIndexById& (BYVAL itemId AS LONG)
    DIM idx AS LONG

    FOR idx = 1 TO __MnuBar_Count
        IF __MnuBar_ItemId(idx) = itemId THEN
            MnuBar_FindIndexById = idx
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

FUNCTION MnuBar_ItemXById& (BYVAL itemId AS LONG)
    DIM idx AS LONG

    idx = MnuBar_FindIndexById(itemId)
    IF idx > 0 THEN MnuBar_ItemXById = __MnuBar_X(idx)
END FUNCTION

FUNCTION MnuBar_ItemWById& (BYVAL itemId AS LONG)
    DIM idx AS LONG

    idx = MnuBar_FindIndexById(itemId)
    IF idx > 0 THEN MnuBar_ItemWById = __MnuBar_W(idx)
END FUNCTION

FUNCTION MnuBar_FindByAccel& (BYVAL accelLetter AS STRING)
    DIM idx AS LONG

    accelLetter = UCASE$(accelLetter)
    FOR idx = 1 TO __MnuBar_Count
        IF UCASE$(Tui_AccelChar(__MnuBar_Caption(idx))) = accelLetter THEN
            MnuBar_FindByAccel = __MnuBar_ItemId(idx)
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

FUNCTION MnuBar_HitTest& (BYVAL mouseCol AS LONG)
    DIM idx AS LONG

    FOR idx = 1 TO __MnuBar_Count
        IF mouseCol >= __MnuBar_X(idx) _ANDALSO mouseCol < __MnuBar_X(idx) + __MnuBar_W(idx) THEN
            MnuBar_HitTest = __MnuBar_ItemId(idx)
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

SUB MnuBar_Draw (BYVAL activeItemId AS LONG, BYVAL altHighlight AS _BYTE, BYVAL screenW AS LONG)
    DIM idx AS LONG
    DIM fg AS LONG
    DIM bg AS LONG
    DIM accelFg AS LONG

    Tui_WriteAt 1, 1, SPACE$(screenW), 0, 7

    accelFg = _IIF(altHighlight, 15, 4)
    FOR idx = 1 TO __MnuBar_Count
        IF __MnuBar_ItemId(idx) = activeItemId THEN
            fg = 7
            bg = 0
        ELSE
            fg = 0
            bg = 7
        END IF

        Tui_WriteAt __MnuBar_X(idx), 1, SPACE$(__MnuBar_W(idx)), fg, bg
        Tui_DrawAccelLabel __MnuBar_X(idx) + 1, 1, __MnuBar_Caption(idx), fg, accelFg, bg
    NEXT
END SUB
