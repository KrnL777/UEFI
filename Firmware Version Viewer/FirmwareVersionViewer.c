#include <Uefi.h>

EFI_STATUS Write(EFI_SYSTEM_TABLE *SystemTable, CHAR16 *texto)
{
    return SystemTable->ConOut->OutputString(SystemTable->ConOut, texto);
}

EFI_STATUS WriteNumber(EFI_SYSTEM_TABLE *SystemTable, UINT32 numero)
{
  CHAR16 texto[11];
  UINTN inicio = 10;
  texto[inicio] = L'\0';

  do{

    UINT32 digito = numero % 10;
    inicio--;
    texto[inicio] = (CHAR16)(L'0' + digito);
    numero = numero / 10;

  } while (numero != 0);

  return Write(SystemTable, &texto[inicio]);
}


EFI_STATUS FirmwareVendor(EFI_SYSTEM_TABLE *SystemTable)
{
  CHAR16 *nome = SystemTable->FirmwareVendor;
  if (nome == NULL || nome[0] == L'\0') {
    return Write(SystemTable, L"Fornecedor indisponivel");
  }

  return Write(SystemTable, nome);
}

EFI_STATUS VersaoUEFI(EFI_SYSTEM_TABLE *SystemTable)
{
  UINT32 revision = SystemTable->Hdr.Revision;
  UINT32 principal = revision >> 16;
  UINT32 secundaria = revision & 0xFFFF;

  WriteNumber(SystemTable, principal);
  Write(SystemTable, L".");
  
   return WriteNumber(SystemTable, secundaria);
}

EFI_STATUS FirmwareRevision(EFI_SYSTEM_TABLE *SystemTable)
{
  UINT32 revision = SystemTable->FirmwareRevision;
  return WriteNumber(SystemTable, revision);
}


EFI_STATUS
EFIAPI

UefiMain (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  Write(SystemTable, L"Firmware Vendor: ");
  FirmwareVendor(SystemTable);

  Write(SystemTable, L"\r\nUEFI Version: ");
  VersaoUEFI(SystemTable);

  Write(SystemTable, L"\r\nFirmware Revision: ");
  FirmwareRevision(SystemTable);

  Write(SystemTable, L"\r\n");

  return EFI_SUCCESS;
}
