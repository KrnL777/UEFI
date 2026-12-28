#include <Uefi.h>
#include <Protocol/PciIo.h>
#include <IndustryStandard/Pci22.h>

EFI_STATUS LocatePci(EFI_BOOT_SERVICES *BS, UINTN *Quantity , EFI_HANDLE **List)
{
    EFI_GUID Id = EFI_PCI_IO_PROTOCOL_GUID;
    return BS->LocateHandleBuffer(ByProtocol, &Id, NULL, Quantity, List);
}

EFI_STATUS GetInterface(EFI_BOOT_SERVICES *BS, EFI_HANDLE Devices, EFI_PCI_IO_PROTOCOL **Pci)
{
    EFI_GUID Id = EFI_PCI_IO_PROTOCOL_GUID;
    return BS->HandleProtocol(Devices, &Id , (VOID**)Pci);
}

EFI_STATUS GetLocation(EFI_PCI_IO_PROTOCOL *Pci, UINTN *Segment, UINTN *Bus, UINTN *Devices, UINTN *Function)
{
    return Pci->GetLocation(Pci, Segment, Bus, Devices, Function);
}

EFI_STATUS ReadVendorId(EFI_PCI_IO_PROTOCOL *Pci, UINT16 *Id)
{
    return Pci->Pci.Read(Pci, EfiPciIoWidthUint16, PCI_VENDOR_ID_OFFSET, 1, Id);
}

EFI_STATUS ReadDeviceId(EFI_PCI_IO_PROTOCOL *Pci, UINT16 *Id)
{
    return Pci->Pci.Read(Pci, EfiPciIoWidthUint16, PCI_DEVICE_ID_OFFSET, 1, Id);   
}

EFI_STATUS ReadRevision(EFI_PCI_IO_PROTOCOL *Pci, UINT8 *Revision)
{
    return Pci->Pci.Read(Pci, EfiPciIoWidthUint8, PCI_REVISION_ID_OFFSET, 1, Revision);
}

EFI_STATUS ReadClass(EFI_PCI_IO_PROTOCOL *Pci, UINT8 Classe[3])
{

    return Pci->Pci.Read(Pci, EfiPciIoWidthUint8, PCI_CLASSCODE_OFFSET, 3, Classe);
}

const CHAR16 *ClassToText(UINT8 Classe)
{
    switch (Classe) {
        case 0x01: return L"Armazenamento";
        case 0x02: return L"Rede";
        case 0x03: return L"Video";
        case 0x04: return L"Multimidia";
        case 0x06: return L"Ponte";
        case 0x0C: return L"Barramento serial";
        default:   return L"Outra classe";
    }
}

EFI_STATUS ReadHeaderType(EFI_PCI_IO_PROTOCOL *Pci, UINT8 *Tipo)
{
    return Pci->Pci.Read(Pci, EfiPciIoWidthUint8, PCI_HEADER_TYPE_OFFSET, 1, Tipo);
}

BOOLEAN IsMultifunction(UINT8 HeaderType)
{
    return (HeaderType & 0x80) != 0;
}

EFI_STATUS FormatarHex(UINT64 Value, UINTN Digits, CHAR16 *Texto, UINTN Capacity)
{
    if (!Texto || Digits == 0 || Digits > 16) return EFI_INVALID_PARAMETER;
    if (Capacity <= Digits) return EFI_BUFFER_TOO_SMALL;
    if (Digits < 16 && (Value >> (Digits * 4)) != 0) return EFI_BAD_BUFFER_SIZE;
    Texto[Digits] = 0;
    while (Digits > 0) {
        Texto[--Digits] = L"0123456789ABCDEF"[Value & 0xF];
        Value >>= 4;
    }
    return EFI_SUCCESS;
}

EFI_STATUS Write(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *Tela, const CHAR16 *Texto)
{
    return Tela->OutputString(Tela, (CHAR16 *)Texto);
}

EFI_STATUS FreeList(EFI_BOOT_SERVICES *BS, EFI_HANDLE *List)
{
    return BS->FreePool(List);
}


EFI_STATUS
EFIAPI
UefiMain(
    IN EFI_HANDLE ImageHandle,
    IN EFI_SYSTEM_TABLE *SystemTable
) {

    EFI_HANDLE *List = NULL;
    UINTN Quantity = 0;
    EFI_PCI_IO_PROTOCOL *Pci = NULL;
    UINTN Segment;
    UINTN Bus;
    UINTN Device;
    UINTN Function;
    UINT16 VendorId;
    UINT16 DeviceId;
    UINT8 Revision;
    UINT8 HeaderType;
    UINT8 Class[3] = { 0 };
    CHAR16 VendorText[5] = {0};
    CHAR16 DeviceText[5] = {0};
    CHAR16 SegmentText[5];
    CHAR16 BusText[3];
    CHAR16 LocationDeviceText[3];
    CHAR16 FunctionText[2];
    CHAR16 RevisionText[3];

    EFI_STATUS Status = LocatePci(SystemTable->BootServices, &Quantity, &List);
    if(EFI_ERROR(Status)) { return Status; }

    for(UINTN i = 0; i < Quantity; i++)
    {
        Status = GetInterface(SystemTable->BootServices, List[i], &Pci);
        if(EFI_ERROR(Status)) { continue; }

        Status = GetLocation(Pci, &Segment, &Bus, &Device, &Function);
        if(EFI_ERROR(Status)) { continue; }

        Status = ReadVendorId(Pci, &VendorId);
        if(EFI_ERROR(Status)) { continue; }

        Status = ReadDeviceId(Pci, &DeviceId);
        if(EFI_ERROR(Status)) { continue; }

        Status = ReadRevision(Pci, &Revision);
        if(EFI_ERROR(Status)) { continue; }

        Status = ReadClass(Pci, Class);
        if(EFI_ERROR(Status)) { continue; }

        const CHAR16 *ClassText = ClassToText(Class[2]);

        Status = ReadHeaderType(Pci, &HeaderType);
        if(EFI_ERROR(Status)) { continue; }

        BOOLEAN Multifunction = IsMultifunction(HeaderType);

        Write(SystemTable->ConOut, L"Multifunction: ");

        if (Multifunction) {
            Write(SystemTable->ConOut, L"Yes");
        } else {
            Write(SystemTable->ConOut, L"No");
        }

        Write(SystemTable->ConOut, L"\r\n\r\n");

        Status = FormatarHex(VendorId , 4 , VendorText, 5);
        if(EFI_ERROR(Status)) { continue; }
        Status = FormatarHex(DeviceId, 4, DeviceText, 5);
        if(EFI_ERROR(Status)) { continue; }
        Status = FormatarHex(Segment, 4, SegmentText, 5);
        if (EFI_ERROR(Status)) { continue; }
        Status = FormatarHex(Bus, 2, BusText, 3);
        if (EFI_ERROR(Status)) { continue; }
        Status = FormatarHex(Device, 2, LocationDeviceText, 3);
        if (EFI_ERROR(Status)) { continue; }
        Status = FormatarHex(Function, 1, FunctionText, 2);
        if (EFI_ERROR(Status)) { continue; }
        Status = FormatarHex(Revision, 2, RevisionText, 3);
        if (EFI_ERROR(Status)) { continue; }

        Write(SystemTable->ConOut, L"Vendor ID: ");
        Write(SystemTable->ConOut, VendorText);
        Write(SystemTable->ConOut, L"\r\n");

        Write(SystemTable->ConOut, L"Device ID: ");
        Write(SystemTable->ConOut, DeviceText);
        Write(SystemTable->ConOut, L"\r\n\r\n");

        Write(SystemTable->ConOut, L"Class: ");
        Write(SystemTable->ConOut, ClassText);
        Write(SystemTable->ConOut, L"\r\n");
        Write(SystemTable->ConOut, L"PCI Location: ");

        Write(SystemTable->ConOut, SegmentText);
        Write(SystemTable->ConOut, L":");
        Write(SystemTable->ConOut, BusText);
        Write(SystemTable->ConOut, L":");
        Write(SystemTable->ConOut, LocationDeviceText);
        Write(SystemTable->ConOut, L".");
        Write(SystemTable->ConOut, FunctionText);
        Write(SystemTable->ConOut, L"\r\n");

        Write(SystemTable->ConOut, L"Revision: ");
        Write(SystemTable->ConOut, RevisionText);
        Write(SystemTable->ConOut, L"\r\n");
    }

    FreeList(SystemTable->BootServices, List);
    return EFI_SUCCESS;
}