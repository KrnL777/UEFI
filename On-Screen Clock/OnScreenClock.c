#include <Uefi.h>

EFI_STATUS Write(EFI_SYSTEM_TABLE *SystemTable, CHAR16 *Text)
{
    return SystemTable->ConOut->OutputString(SystemTable->ConOut, Text);
}

EFI_STATUS Hora(EFI_SYSTEM_TABLE *SystemTable)
{
    EFI_TIME Now;
    EFI_STATUS status = SystemTable->RuntimeServices->GetTime(&Now, NULL);
    if (EFI_ERROR(status)) {
        return status;
    }

    CHAR16 hora[9]; 
    hora[0] = (CHAR16)(L'0' + Now.Hour / 10);
    hora[1] = (CHAR16)(L'0' + Now.Hour % 10);
    hora[2] = L':';
    hora[3] = (CHAR16)(L'0' + Now.Minute / 10);
    hora[4] = (CHAR16)(L'0' + Now.Minute % 10);
    hora[5] = L':';
    hora[6] = (CHAR16)(L'0' + Now.Second / 10);
    hora[7] = (CHAR16)(L'0' + Now.Second % 10);
    hora[8] = L'\0';

    status = SystemTable->ConOut->SetCursorPosition(SystemTable->ConOut, 0, 3);
    
    if (EFI_ERROR(status)) {
        return status;
    }

    return Write(SystemTable, hora);
 
}

void Pause(EFI_SYSTEM_TABLE *SystemTable)
{
    SystemTable->BootServices->Stall(500000);
}


EFI_STATUS
EFIAPI

UefiMain(
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
)
{

    EFI_INPUT_KEY Key;

    while(1)
    {
        EFI_STATUS status = Hora(SystemTable);
        if (EFI_ERROR(status)) {
            return status;
        }

        Pause(SystemTable);

        if(!EFI_ERROR(SystemTable->ConIn->ReadKeyStroke(SystemTable->ConIn, &Key))) 
        {
            break;
        }
    }


    return EFI_SUCCESS;
}