#include <Uefi.h>
#include <Protocol/SimpleFileSystem.h>
#include <Protocol/GraphicsOutput.h>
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

EFI_STATUS OpenRoot(EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Volume, EFI_FILE_PROTOCOL **Root)
{
    return Volume->OpenVolume(Volume, Root);
}

EFI_STATUS OpenImage(EFI_FILE_PROTOCOL *Folder, CHAR16 *Nome, EFI_FILE_PROTOCOL **File)
{
    return Folder->Open(Folder, File, Nome, EFI_FILE_MODE_READ, 0);
}

EFI_STATUS FileSize(EFI_FILE_PROTOCOL *File , UINT64 *Bytes)
{
    EFI_STATUS status = File->SetPosition(File, MAX_UINT64);
    if(EFI_ERROR(status)) { return status; }
    return File->GetPosition(File, Bytes);
}

EFI_STATUS GoToByte(EFI_FILE_PROTOCOL *File , UINT64 Position)
{
    return File->SetPosition(File, Position);
}

EFI_STATUS ReadBlock(EFI_FILE_PROTOCOL *File, VOID *Destination , UINTN Size)
{
    UINTN Read = Size;
    EFI_STATUS Status =  File->Read(File, &Read , Destination);
    if(EFI_ERROR(Status)) { return Status; }
    return Read == Size ? EFI_SUCCESS : EFI_END_OF_FILE;
}

UINT32 Read32(const UINT8 *P)
{
    return (UINT32)P[0] | ((UINT32)P[1] << 8) | ((UINT32)P[2] << 16) | ((UINT32)P[3] << 24);
}

UINT16 Read16(const UINT8 *P)
{
    return (UINT16)(P[0] | ((UINT16)P[1] << 8));
}

UINTN BytesPerLine(UINT32 Width)
{
    UINTN Bytes = (UINTN)Width * 3;
    return (Bytes + 3) & ~(UINTN)3;
}

BOOLEAN FitsInFile(UINT64 Size, UINT32 Start, UINTN Step, UINTN Lines)
{
    if (Start < 54 || Start > Size || !Step || !Lines) return FALSE;
    return Lines <= (Size - Start) / Step;
}

EFI_STATUS GetVideo(EFI_BOOT_SERVICES *bs, EFI_GRAPHICS_OUTPUT_PROTOCOL **video)
{
    EFI_GUID id = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    return bs->LocateProtocol(&id, NULL, (VOID **)video);
}

EFI_STATUS AllocateBlock(EFI_BOOT_SERVICES *BS, UINTN Bytes, VOID **Output)
{
    if (!Output || !Bytes) return EFI_INVALID_PARAMETER;
    return BS->AllocatePool(EfiLoaderData, Bytes, Output);
}

EFI_STATUS FreeUpMemory(EFI_BOOT_SERVICES *BS, VOID *Memoria)
{
    return BS->FreePool(Memoria);
}

EFI_STATUS DiskRowIndex(INT32 Height, UINTN Y, UINTN *Index)
{
    UINTN Total = Height < 0 ? (UINTN)(-(INT64)Height) : (UINTN)Height;
    if (!Index || Y >= Total) return EFI_INVALID_PARAMETER;
    *Index = Height > 0 ? Total - 1 - Y : Y;
    return EFI_SUCCESS;
}

EFI_STATUS ConverterPixel(const UINT8 *Line, UINTN Bytes, UINT32 Width, UINT32 X, EFI_GRAPHICS_OUTPUT_BLT_PIXEL *Pixel)
{
    if (!Line || !Pixel || X >= Width) return EFI_INVALID_PARAMETER;
    UINTN I = (UINTN)X * 3;
    if (Bytes < I + 3) return EFI_BAD_BUFFER_SIZE;
    Pixel->Blue = Line[I];
    Pixel->Green = Line[I + 1];
    Pixel->Red = Line[I + 2];
    Pixel->Reserved = 0;
    return EFI_SUCCESS;
}

EFI_STATUS DrawLine(EFI_GRAPHICS_OUTPUT_PROTOCOL *Video, EFI_GRAPHICS_OUTPUT_BLT_PIXEL *Pixels, UINTN X, UINTN Y, UINTN Quantity)
{
    if (!Video || !Pixels || !Quantity) return EFI_INVALID_PARAMETER;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Modo = Video->Mode->Info;
    if (X >= Modo->HorizontalResolution || Y >= Modo->VerticalResolution || Quantity > Modo->HorizontalResolution - X) return EFI_INVALID_PARAMETER;
    return Video->Blt(Video, Pixels, EfiBltBufferToVideo, 0, 0, X, Y, Quantity, 1, 0);
}

EFI_STATUS
EFIAPI

UefiMain(
    IN EFI_HANDLE ImageHandle,
    IN EFI_SYSTEM_TABLE *SystemTable
) {
    EFI_BOOT_SERVICES *BS = SystemTable->BootServices;
    EFI_HANDLE Device;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Volume;
    EFI_FILE_PROTOCOL *Root = NULL;
    EFI_FILE_PROTOCOL *Image = NULL;
    EFI_GRAPHICS_OUTPUT_PROTOCOL *Video;

    UINT64 Bytes = 0;
    UINT8 Header[54];

    UINT8 *Line = NULL;
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL *Pixels = NULL;

    EFI_STATUS Status = GetSource(BS, ImageHandle, &Device);
    if (EFI_ERROR(Status)) { return Status; }
    Status = GetVolume(BS, Device, &Volume);
    if (EFI_ERROR(Status)) { return Status; }
    Status = OpenRoot(Volume, &Root);
    if (EFI_ERROR(Status)) { return Status; }
    Status = OpenImage(Root, L"image.bmp", &Image);
    if (EFI_ERROR(Status)) { goto Cleanup; }
    Status = FileSize(Image, &Bytes);
    if (EFI_ERROR(Status)) { goto Cleanup; }
    Status = GoToByte(Image, 0);
    if (EFI_ERROR(Status)) { goto Cleanup; }
    Status = ReadBlock(Image, Header, sizeof(Header));
    if (EFI_ERROR(Status)) { goto Cleanup; }

    UINT32 Start = Read32(Header + 10);
    UINT32 HeaderSize = Read32(Header + 14);
    INT32 Width = (INT32)Read32(Header + 18);
    INT32 Height = (INT32)Read32(Header + 22);
    UINT16 Planes = Read16(Header + 26);
    UINT16 Bits = Read16(Header + 28);
    UINT32 Compression = Read32(Header + 30);

    if (Read16(Header) != 0x4D42 || HeaderSize < 40 || (UINT64)Start < 14ULL + HeaderSize || Width <= 0 || Height == 0 || Planes != 1 || Bits != 24 || Compression != 0)
    {
        Status = EFI_UNSUPPORTED;
        goto Cleanup;
    }

    UINTN Lines = Height < 0 ? (UINTN)(-(INT64)Height) : (UINTN)Height;
    UINTN Step = BytesPerLine((UINT32)Width);

    if (!FitsInFile(Bytes, Start, Step, Lines))
    {
        Status = EFI_LOAD_ERROR;
        goto Cleanup;
    }

    Status = GetVideo(BS, &Video);
    if (EFI_ERROR(Status)) { goto Cleanup; }

    if ((UINTN)Width > Video->Mode->Info->HorizontalResolution || Lines > Video->Mode->Info->VerticalResolution)
    {
        Status = EFI_UNSUPPORTED;
        goto Cleanup;
    }

    Status = AllocateBlock(BS, Step, (VOID **)&Line);
    if (EFI_ERROR(Status)) { goto Cleanup; }

    Status = AllocateBlock(BS, (UINTN)Width * sizeof(EFI_GRAPHICS_OUTPUT_BLT_PIXEL), (VOID **)&Pixels);

    if (EFI_ERROR(Status)) { goto Cleanup; }

    for (UINTN Y = 0; Y < Lines; Y++)
    {
        UINTN Index;

        Status = DiskRowIndex(Height, Y, &Index);
        if (EFI_ERROR(Status)) { goto Cleanup; }

        Status = GoToByte(Image, Start + (UINT64)Index * Step);
        if (EFI_ERROR(Status)) { goto Cleanup; }

        Status = ReadBlock(Image, Line, Step);
        if (EFI_ERROR(Status)) { goto Cleanup; }

        for (UINT32 X = 0; X < (UINT32)Width; X++)
        {
            Status = ConverterPixel(Line, Step, (UINT32)Width, X, &Pixels[X]);
            if (EFI_ERROR(Status)) { goto Cleanup; }
        }

        Status = DrawLine(Video, Pixels, 0, Y, (UINTN)Width);
        if (EFI_ERROR(Status)) { goto Cleanup; }
    }

    Status = EFI_SUCCESS;

Cleanup:

    if (Pixels) { FreeUpMemory(BS, Pixels); }
    if (Line)   { FreeUpMemory(BS, Line); }
    if (Image)  { Image->Close(Image); }
    if (Root)   { Root->Close(Root); }

    return Status;
}