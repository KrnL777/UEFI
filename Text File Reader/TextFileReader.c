#include <Uefi.h>
#include <Protocol/SimpleFileSystem.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/SimpleFileSystem.h>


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

EFI_STATUS OpenRoot(EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Volume, EFI_FILE_PROTOCOL **Root)
{
    return Volume->OpenVolume(Volume, Root);
}

EFI_STATUS OpenFile(EFI_FILE_PROTOCOL *Folder, CHAR16 *Nome, EFI_FILE_PROTOCOL **File)
{
    return Folder->Open(Folder, File, Nome, EFI_FILE_MODE_READ, 0);
}

EFI_STATUS ReadChunk(EFI_FILE_PROTOCOL *File , UINT8 *Buffer, UINTN Capacity , UINTN *Read)
{
    if(!File || !Buffer || !Capacity || !Read) { return EFI_INVALID_PARAMETER; }
    *Read = Capacity;
    return File->Read(File, Read, Buffer);
}

UINTN Utf8BomSize(const UINT8 *Start, UINTN Bytes)
{
    if (Bytes >= 3 && Start[0] == 0xEF && Start[1] == 0xBB && Start[2] == 0xBF) { return 3; }
    return 0;
}

EFI_STATUS DecodeUtf8(const UINT8 *P, UINTN Remaining, CHAR16 *Character, UINTN *Used)
{
    if (!P || !Character || !Used) { return EFI_INVALID_PARAMETER; }
    if (!Remaining) { return EFI_NOT_READY; }

    UINTN N;
    UINT32 Value;

    if (P[0] < 0x80) {
        N = 1;
        Value = P[0];
    } else if (P[0] >= 0xC2 && P[0] <= 0xDF) {
        N = 2;
        Value = P[0] & 0x1F;
    } else if (P[0] >= 0xE0 && P[0] <= 0xEF) {
        N = 3;
        Value = P[0] & 0x0F;
    } else if (P[0] >= 0xF0 && P[0] <= 0xF4) {
        return EFI_UNSUPPORTED;
    } else {
        return EFI_COMPROMISED_DATA;
    }

    if (Remaining < N) { return EFI_NOT_READY; }

    for (UINTN I = 1; I < N; I++) {
        if ((P[I] & 0xC0) != 0x80) { return EFI_COMPROMISED_DATA; }
        Value = (Value << 6) | (P[I] & 0x3F);
    }

    if ((N == 3 && Value < 0x800) || (Value >= 0xD800 && Value <= 0xDFFF)) { return EFI_COMPROMISED_DATA; }

    *Character = (CHAR16)Value;
    *Used = N;

    return EFI_SUCCESS;
}

VOID FormatCharacter(CHAR16 Current, CHAR16 Previous , CHAR16 Output[3])
{
    if (Current == L'\n' && Previous != L'\r') {
        Output[0] = L'\r';
        Output[1] = L'\n';
        Output[2] = 0;
    } else {
        Output[0] = Current ? Current : L'?';
        Output[1] = 0;
    }
}

EFI_STATUS TestText(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *Tela, CHAR16 *Text)
{
    return Tela->TestString(Tela, Text);
}

EFI_STATUS
EFIAPI

UefiMain(
    IN EFI_HANDLE ImageHandle,
    IN EFI_SYSTEM_TABLE  *SystemTable
) {
    EFI_HANDLE Device;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Volume;
    EFI_FILE_PROTOCOL *Root = NULL;
    EFI_FILE_PROTOCOL *Image = NULL;
    BOOLEAN FirstChunk = TRUE;
    UINT8 Buffer[64];
    UINTN Pending = 0;
    UINTN Read;
    UINTN Used;
    CHAR16 Character;
    CHAR16 Previous = 0;
    CHAR16 Output[3];

    EFI_STATUS Status = GetSource(SystemTable->BootServices, ImageHandle, &Device);
    if(EFI_ERROR(Status)) { return Status; }
    Status = GetVolume(SystemTable->BootServices, Device, &Volume);
    if(EFI_ERROR(Status)) { return Status; }
    Status = OpenRoot(Volume, &Root);
    if(EFI_ERROR(Status)) { return Status; }
    Status = OpenFile(Root, L"Text.txt", &Image);
    if(EFI_ERROR(Status)) { goto Cleanup; }

   

    while (TRUE)
    {
        Status = ReadChunk(Image, Buffer + Pending, sizeof(Buffer) - Pending, &Read);
        if(EFI_ERROR(Status)) { goto Cleanup; }

        if (Read == 0)
        {
            if (Pending != 0)
            {
                Status = EFI_COMPROMISED_DATA;
            }
            break;
        }

        Read += Pending;
        Pending = 0;

        UINTN Index = 0;
        if(FirstChunk) { Index = Utf8BomSize(Buffer, Read); FirstChunk = FALSE; }

        while(Index < Read)
        {
            Status = DecodeUtf8(Buffer + Index, Read - Index, &Character, &Used);

            if (Status == EFI_NOT_READY)
            {
                Pending = Read - Index;

                for (UINTN I = 0; I < Pending; I++)
                {
                    Buffer[I] = Buffer[Index + I];
                }

                break;
            }

            if (EFI_ERROR(Status)) { goto Cleanup; }

            Index += Used;
            FormatCharacter(Character, Previous, Output);
            Previous = Character;
            SystemTable->ConOut->OutputString(SystemTable->ConOut, Output);
        }
    }

Cleanup:
    if (Image) { Image->Close(Image); }
    if (Root)  { Root->Close(Root); }

    return Status;
}