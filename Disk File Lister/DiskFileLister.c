#include <Uefi.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/SimpleFileSystem.h>
#include <Guid/FileInfo.h>

EFI_STATUS GetSource(EFI_BOOT_SERVICES *BS, EFI_HANDLE ImageHandle, EFI_HANDLE *Device)
{
    EFI_GUID Id = EFI_LOADED_IMAGE_PROTOCOL_GUID;
    EFI_LOADED_IMAGE_PROTOCOL *Imagem;
    EFI_STATUS Status = BS->HandleProtocol(ImageHandle, &Id, (VOID **)&Imagem);
    if(EFI_ERROR(Status)) { return Status; }
    if(Imagem->DeviceHandle == NULL) { return EFI_NOT_FOUND; }
    *Device = Imagem->DeviceHandle;
    return EFI_SUCCESS;
}

EFI_STATUS GetVolume(EFI_BOOT_SERVICES *BS, EFI_HANDLE Device, EFI_SIMPLE_FILE_SYSTEM_PROTOCOL **Volume)
{
    EFI_GUID Id = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
    return BS->HandleProtocol(Device, &Id, (VOID **)Volume);
}

EFI_STATUS FreeUpMemory(EFI_BOOT_SERVICES *BS, VOID *Memoria)
{
    return BS->FreePool(Memoria);
}

BOOLEAN AhFolder(const EFI_FILE_INFO *Input)
{
    return (Input->Attribute & EFI_FILE_DIRECTORY) != 0;
}

EFI_STATUS DisplayName(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *Console, EFI_FILE_INFO *Input)
{
    EFI_STATUS Status;
    if(AhFolder(Input)) { Status = Console->OutputString(Console, L"[DIR]  "); }
    else { Status = Console->OutputString(Console, L"[FILE] "); }
    if(EFI_ERROR(Status)) { return Status; }
    Status = Console->OutputString(Console, Input->FileName);
    if(EFI_ERROR(Status)) { return Status; }
    return Console->OutputString(Console, L"\r\n");
}

EFI_STATUS OpenRoot(EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Volume, EFI_FILE_PROTOCOL **Root)
{
    return Volume->OpenVolume(Volume, Root);
}

EFI_STATUS CloseFolder(EFI_FILE_PROTOCOL *Folder)
{
    return Folder->Close(Folder);
}

EFI_STATUS ReadInput(EFI_FILE_PROTOCOL *Folder, EFI_FILE_INFO *Input, UINTN *Bytes)
{
    return Folder->Read(Folder, Bytes, Input);
}

EFI_STATUS BookTicket(EFI_BOOT_SERVICES *BS, UINTN Capacity, EFI_FILE_INFO **Input)
{
    return BS->AllocatePool(EfiLoaderData, Capacity, (VOID **)Input);
}

EFI_STATUS
EFIAPI
UefiMain(
    IN EFI_HANDLE        ImageHandle,
    IN EFI_SYSTEM_TABLE  *SystemTable
) {

    EFI_HANDLE Device;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Volume;
    EFI_FILE_PROTOCOL *Root;
    EFI_FILE_INFO *Input;
    UINTN Capacity = 1024;
    UINTN Bytes = Capacity;

    EFI_STATUS Status = GetSource(SystemTable->BootServices, ImageHandle, &Device);
    if(EFI_ERROR(Status)) { return Status; }
    Status = GetVolume(SystemTable->BootServices, Device, &Volume);
    if(EFI_ERROR(Status)) { return Status; }
    Status = OpenRoot(Volume, &Root);
    if(EFI_ERROR(Status)) { return Status; }
    Status = BookTicket(SystemTable->BootServices, Capacity, &Input);
    if(EFI_ERROR(Status)) { CloseFolder(Root); return Status; }

    while(TRUE)
    {
        Bytes = Capacity;
        Status = ReadInput(Root, Input, &Bytes);
        if(EFI_ERROR(Status)) { FreeUpMemory(SystemTable->BootServices, Input); CloseFolder(Root); return Status; }
        if(Bytes == 0) { break; }
        Status = DisplayName(SystemTable->ConOut, Input);
        if(EFI_ERROR(Status)) { FreeUpMemory(SystemTable->BootServices, Input); CloseFolder(Root); return Status; }
    }

    FreeUpMemory(SystemTable->BootServices, Input);
    CloseFolder(Root);
    return EFI_SUCCESS;
}