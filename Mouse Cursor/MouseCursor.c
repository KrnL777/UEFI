#include <Uefi.h>
#include <Protocol/SimplePointer.h>
#include <Protocol/AbsolutePointer.h>
#include <Library/UefiLib.h>

#define MAX_MICE 16

EFI_STATUS
EFIAPI
UefiMain(
    IN EFI_HANDLE        ImageHandle,
    IN EFI_SYSTEM_TABLE  *SystemTable
) {
    EFI_BOOT_SERVICES *BS = SystemTable->BootServices;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *Out = SystemTable->ConOut;
    EFI_SIMPLE_POINTER_PROTOCOL *Mice[MAX_MICE];
    EFI_SIMPLE_POINTER_STATE State;
    EFI_INPUT_KEY Key;
    EFI_HANDLE *Handles = NULL;
    EFI_STATUS Status;
    INT64 AccX[MAX_MICE], AccY[MAX_MICE];
    INT64 UnitX, UnitY, StepX, StepY;
    UINTN Columns, Rows, Count, i;
    UINTN MouseCount = 0, AbsCount = 0, Events = 0;
    INT32 X = 0, Y = 0, NewX, NewY;
    BOOLEAN GotEvent;

    Status = BS->LocateHandleBuffer(AllHandles, NULL, NULL, &Count, &Handles);
    if (!EFI_ERROR(Status))
    {
        for (i = 0; i < Count; i++)
        {
            BS->ConnectController(Handles[i], NULL, NULL, TRUE);
        }
        BS->FreePool(Handles);
    }


    Status = BS->LocateHandleBuffer(ByProtocol, &gEfiSimplePointerProtocolGuid, NULL, &Count, &Handles);
    if (!EFI_ERROR(Status))
    {
        for (i = 0; i < Count && MouseCount < MAX_MICE; i++)
        {
            Status = BS->HandleProtocol(Handles[i], &gEfiSimplePointerProtocolGuid, (VOID **)&Mice[MouseCount]);
            if (!EFI_ERROR(Status))
            {
                Mice[MouseCount]->Reset(Mice[MouseCount], FALSE);
                AccX[MouseCount] = 0;
                AccY[MouseCount] = 0;
                MouseCount++;
            }
        }
        BS->FreePool(Handles);
    }

    Status = BS->LocateHandleBuffer(ByProtocol, &gEfiAbsolutePointerProtocolGuid, NULL, &Count, &Handles);
    if (!EFI_ERROR(Status))
    {
        AbsCount = Count;
        BS->FreePool(Handles);
    }

    Status = Out->QueryMode(Out, Out->Mode->Mode, &Columns, &Rows);
    if (EFI_ERROR(Status))
    {
        return Status;
    }

    Out->ClearScreen(Out);
    Out->EnableCursor(Out, FALSE);

    Out->SetCursorPosition(Out, 0, Rows - 1);
    Print(L"Simple: %d  Absolute: %d  Eventos: %d", MouseCount, AbsCount, Events);

    Out->SetCursorPosition(Out, X, Y);
    Out->OutputString(Out, L"*");

    while (TRUE)
    {
        Status = SystemTable->ConIn->ReadKeyStroke(SystemTable->ConIn, &Key);
        if (!EFI_ERROR(Status) && Key.ScanCode == SCAN_ESC)
        {
            break;
        }

        GotEvent = FALSE;
        NewX = X;
        NewY = Y;

        for (i = 0; i < MouseCount; i++)
        {
            Status = Mice[i]->GetState(Mice[i], &State);
            if (EFI_ERROR(Status))
            {
                continue;
            }

            GotEvent = TRUE;
            Events++;

            UnitX = (INT64)Mice[i]->Mode->ResolutionX;
            UnitY = (INT64)Mice[i]->Mode->ResolutionY * 2;
            if (UnitX <= 0) { UnitX = 1; }
            if (UnitY <= 0) { UnitY = 1; }

            AccX[i] += State.RelativeMovementX;
            AccY[i] += State.RelativeMovementY;

            StepX = AccX[i] / UnitX;
            StepY = AccY[i] / UnitY;

            AccX[i] -= StepX * UnitX;
            AccY[i] -= StepY * UnitY;

            NewX += (INT32)StepX;
            NewY += (INT32)StepY;
        }

        if (!GotEvent)
        {
            BS->Stall(10000);
            continue;
        }

        if (NewX < 0) { NewX = 0; }
        if (NewY < 0) { NewY = 0; }
        if (NewX >= (INT32)Columns)  { NewX = (INT32)Columns - 1; }
        if (NewY >= (INT32)Rows - 1) { NewY = (INT32)Rows - 2; }

        Out->SetCursorPosition(Out, 0, Rows - 1);
        Print(L"Simple: %d  Absolute: %d  Eventos: %d", MouseCount, AbsCount, Events);

        if (NewX != X || NewY != Y)
        {
            Out->SetCursorPosition(Out, X, Y);
            Out->OutputString(Out, L" ");
            X = NewX;
            Y = NewY;
            Out->SetCursorPosition(Out, X, Y);
            Out->OutputString(Out, L"*");
        }
    }

    Out->ClearScreen(Out);
    Out->EnableCursor(Out, TRUE);
    return EFI_SUCCESS;
}