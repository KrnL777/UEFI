#include <Uefi.h>
#include <Library/UefiLib.h>

EFI_STATUS QueryVariableSize(EFI_RUNTIME_SERVICES *RT, CHAR16 *Nome , EFI_GUID *Guid , UINTN *Bytes)
{
    *Bytes = 0;
    return RT->GetVariable(Nome, Guid, NULL, Bytes, NULL);
}

EFI_STATUS GetVariable(EFI_RUNTIME_SERVICES *RT , CHAR16 *Nome , EFI_GUID *Guid, UINT32 *attribute , UINTN *Bytes , VOID *Data)
{
    return RT->GetVariable(Nome, Guid, attribute, Bytes, Data);
}

EFI_STATUS GetNextVariableName(EFI_RUNTIME_SERVICES *RT, UINTN *Bytes , CHAR16 *Nome , EFI_GUID *Guid)
{
    return RT->GetNextVariableName(Bytes, Nome, Guid);
}

EFI_STATUS
EFIAPI

UefiMain(
    IN EFI_HANDLE ImageHandle,
    IN EFI_SYSTEM_TABLE *SystemTable
) {
    CHAR16 Name[256] = { 0 };
    UINTN Bytes = sizeof(Name);
    EFI_GUID Guid = { 0 };
    UINT32 Attributes = 0;
    UINTN DataBytes = 0;
    VOID *Data = NULL;

    while (TRUE)
    {
        Bytes = sizeof(Name);

        EFI_STATUS Status = GetNextVariableName(SystemTable->RuntimeServices, &Bytes, Name, &Guid);
        if(Status == EFI_NOT_FOUND) { break; }
        if(EFI_ERROR(Status)) { return Status; }

        Status = QueryVariableSize(SystemTable->RuntimeServices, Name, &Guid, &DataBytes);
        if(Status != EFI_BUFFER_TOO_SMALL) { return Status; }

        Status = SystemTable->BootServices->AllocatePool(EfiLoaderData, DataBytes, &Data);
        if(EFI_ERROR(Status)) { return Status; }

        Status = GetVariable(SystemTable->RuntimeServices, Name, &Guid, &Attributes, &DataBytes, Data);
        if(EFI_ERROR(Status)) { SystemTable->BootServices->FreePool(Data); return Status; }

        Print(L"Name: ");
        SystemTable->ConOut->OutputString(SystemTable->ConOut, Name);
        Print(L"\r\n");
        Print(L"DataBytes: %u\r\n\r\n", DataBytes);
        Print(L"Attributes: 0x%08x\r\n", Attributes);
        Print(L"Data: ");
        for(UINTN i = 0; i < DataBytes; i++)
        {
            Print(L"%02x ", (UINT32)((UINT8*)Data)[i]);
        }

        Print(L"\r\n");
        Print(L"GUID: %08x-%04x-%04x-",
        Guid.Data1, Guid.Data2, Guid.Data3);

        for(UINTN i = 0; i < 8; i++)
        {
            if(i == 2) { Print(L"-"); }

            Print(L"%02x", (UINT32)Guid.Data4[i]);
        }
        Print(L"\r\n\r\n");


        SystemTable->BootServices->FreePool(Data);
        Data = NULL;
    }

    return EFI_SUCCESS; 
}
