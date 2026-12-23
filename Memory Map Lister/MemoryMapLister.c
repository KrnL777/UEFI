#include <Uefi.h>
#include <Library/PrintLib.h>

EFI_STATUS Write(EFI_SYSTEM_TABLE *SystemTable, CHAR16 *Text) {
  return SystemTable->ConOut->OutputString(SystemTable->ConOut, Text);
}

EFI_STATUS ConsultMap(EFI_BOOT_SERVICES *BootServices, EFI_MEMORY_DESCRIPTOR *Map, UINTN *Size, UINTN *Key, UINTN *DescriptorSize) {
  UINT32 Version;
  return BootServices->GetMemoryMap(Size, Map, Key, DescriptorSize, &Version);
}

EFI_STATUS FreeBuffer(EFI_BOOT_SERVICES *BootServices, VOID *Buffer) {
  return BootServices->FreePool(Buffer);
}

EFI_MEMORY_DESCRIPTOR *RegionAtIndex(EFI_MEMORY_DESCRIPTOR *Map, UINTN Size, UINTN DescriptorSize, UINTN Index) {
  if (!Map || DescriptorSize < sizeof(*Map) || Index >= Size / DescriptorSize) {
    return NULL;
  }
  return (EFI_MEMORY_DESCRIPTOR *)((UINT8 *)Map + Index * DescriptorSize);
}

EFI_STATUS
EFIAPI

UefiMain (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
    UINTN Size = 0;
    UINTN Key = 0;
    UINTN DescriptorSize = 0;
    EFI_MEMORY_DESCRIPTOR *Map = NULL;
    EFI_STATUS Status = ConsultMap(SystemTable->BootServices, Map, &Size, &Key, &DescriptorSize);

    if (Status != EFI_BUFFER_TOO_SMALL) {
        return Status;
    }

    do {
        Size += DescriptorSize * 2;
        Status = SystemTable->BootServices->AllocatePool(EfiLoaderData, Size, (VOID**)&Map);

        if (EFI_ERROR(Status)) {
            return Status;
        }

        Status = ConsultMap(SystemTable->BootServices, Map, &Size, &Key, &DescriptorSize);

        if (Status == EFI_BUFFER_TOO_SMALL) {
            FreeBuffer(SystemTable->BootServices, Map);
            Map = NULL;
        }
        else if (EFI_ERROR(Status)) {
            FreeBuffer(SystemTable->BootServices, Map);
            Map = NULL;
            return Status;
        }

    } while (Status == EFI_BUFFER_TOO_SMALL);

    if (DescriptorSize < sizeof(EFI_MEMORY_DESCRIPTOR)) {
        FreeBuffer(SystemTable->BootServices, Map);
        return EFI_COMPROMISED_DATA;
    }

    UINTN Count = Size / DescriptorSize;
    EFI_MEMORY_DESCRIPTOR *Region;

    for (UINTN Index = 0; Index < Count; Index++) {
        Region = RegionAtIndex(Map, Size, DescriptorSize, Index);

        if (Region != NULL) {
            UINT64 RegionSize = Region->NumberOfPages * EFI_PAGE_SIZE;
            CHAR16 Buffer[512];

            UnicodeSPrint(
                Buffer,
                sizeof(Buffer),
                L"Type: %u\r\n"
                L"Physical: 0x%016lx\r\n"
                L"Virtual:  0x%016lx\r\n"
                L"Pages: %Lu\r\n"
                L"Size: %Lu bytes\r\n"
                L"Attributes: 0x%016lx\r\n"
                L"-----------------------------\r\n",
                Region->Type,
                Region->PhysicalStart,
                Region->VirtualStart,
                Region->NumberOfPages,
                RegionSize,
                Region->Attribute
            );

            Write(SystemTable, Buffer);
        }
    }

    FreeBuffer(SystemTable->BootServices, Map);

    return EFI_SUCCESS;
}