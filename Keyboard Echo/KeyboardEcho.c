#include <Uefi.h>

EFI_STATUS Write(EFI_SYSTEM_TABLE *SystemTable, CHAR16 *texto)
{
    return SystemTable->ConOut->OutputString(SystemTable->ConOut, texto);
}

EFI_STATUS Wait(EFI_SYSTEM_TABLE *SystemTable)
{
    EFI_EVENT evento = SystemTable->ConIn->WaitForKey;
    UINTN indice = 0;
    EFI_INPUT_KEY key;
    EFI_STATUS status;

    do {
        
        status = SystemTable->BootServices->WaitForEvent(1, &evento, &indice);
        if (EFI_ERROR(status)) {
            return status;
        }

        status = SystemTable->ConIn->ReadKeyStroke(SystemTable->ConIn, &key);
    } while (status == EFI_NOT_READY);

    if (EFI_ERROR(status)) {
        return status;
    }

    CHAR16 letra = key.UnicodeChar;
    CHAR16 texto[2] = {letra, L'\0'};
    return Write(SystemTable, texto);
}

EFI_STATUS EFIAPI UefiMain(
    IN EFI_HANDLE ImageHandle,
    IN EFI_SYSTEM_TABLE *SystemTable
)
{
    return Wait(SystemTable);
}
