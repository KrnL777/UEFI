#include <Uefi.h>

EFI_STATUS Write(EFI_SYSTEM_TABLE *SystemTable, CHAR16 *Text) {
  return SystemTable->ConOut->OutputString(SystemTable->ConOut, Text);
}

UINTN CurrentColor(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *Screen) {
  return Screen->Mode->Attribute;
}

EFI_STATUS CheckSize(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *Screen, UINTN *Columns, UINTN *Rows) {
  return Screen->QueryMode(Screen, Screen->Mode->Mode, Columns, Rows);
}

EFI_STATUS ChangeColor(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *Screen, UINTN Attribute) {
  return Screen->SetAttribute(Screen, Attribute);
}

void Pause(EFI_SYSTEM_TABLE *SystemTable)
{
    SystemTable->BootServices->Stall(500000);
}

EFI_STATUS Clock(EFI_SYSTEM_TABLE *SystemTable,UINTN Column,
    UINTN Row)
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

  status = SystemTable->ConOut->SetCursorPosition(SystemTable->ConOut, Column, Row);
  
  if (EFI_ERROR(status)) {
      return status;
  }

  return Write(SystemTable, hora);
}

EFI_STATUS FunctionClock(EFI_SYSTEM_TABLE *SystemTable,UINTN ClockColumn,UINTN ClockRow)
{
  EFI_INPUT_KEY Key;

  while(1)
  {
      EFI_STATUS status = Clock(SystemTable, ClockColumn, ClockRow);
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

EFI_STATUS Wait(EFI_SYSTEM_TABLE *SystemTable, CHAR16 *Key)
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

  *Key = key.UnicodeChar;

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI

UefiMain(
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
) {

  UINTN Columns, Rows;
  UINTN OldColor = CurrentColor(SystemTable->ConOut);

  CheckSize(SystemTable->ConOut, &Columns, &Rows);
  ChangeColor(SystemTable->ConOut, EFI_WHITE | EFI_BACKGROUND_BLUE);

  SystemTable->ConOut->ClearScreen(SystemTable->ConOut);

  UINTN Position = (Columns - 10) / 2;

  EFI_STATUS Status = SystemTable->ConOut->SetCursorPosition(SystemTable->ConOut, Position, 5);
  if(EFI_ERROR(Status)) {
    return Status;
  }

  Write(SystemTable, L"FirmwareUI\n");

  UINTN TitleRow = 5;
  UINTN FunctionRow = TitleRow + 2;

  Status = SystemTable->ConOut->SetCursorPosition(SystemTable->ConOut, 0, FunctionRow);

  Write(SystemTable, L"Function:\n");

  UINTN OptionRow = FunctionRow + 2;
  UINTN OptionColumn = 5;
  UINTN ClockColumn = OptionColumn + 3;
  UINTN ClockRow = OptionRow + 1;

  Status = SystemTable->ConOut->SetCursorPosition(SystemTable->ConOut, OptionColumn, OptionRow);

  Write(SystemTable, L"[1] Clock\n");

  CHAR16 Key;

  Status = Wait(SystemTable, &Key);

  if (EFI_ERROR(Status)) {
      return Status;
  }

  switch (Key) {
    case L'1':
        Status = FunctionClock(SystemTable, ClockColumn, ClockRow);
      break;
    default:
      break;
  }

  return Status;
}
