#include <Uefi.h>

EFI_STATUS Write(EFI_SYSTEM_TABLE *SystemTable, CHAR16 *Text) {
    return SystemTable->ConOut->OutputString(SystemTable->ConOut, Text);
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


UINTN CurrentColor(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *Screen) {
  return Screen->Mode->Attribute;
}

EFI_STATUS CheckSize(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *Screen, UINTN *Columns , UINTN *Rows) {
    return Screen->QueryMode(Screen, Screen->Mode->Mode, Columns, Rows);
}

EFI_STATUS ChangeColor(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *Screen, UINTN Attribute) {
    return Screen->SetAttribute(Screen, Attribute);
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

EFI_STATUS ConvertDigit(CHAR16 character, INT32 *Value) {
    if(!Value || character < L'0' || character > L'9') 
        return EFI_INVALID_PARAMETER; 

    *Value = character - L'0';
    return  EFI_SUCCESS;
}

EFI_STATUS ReadDigit(EFI_SYSTEM_TABLE *SystemTable, CHAR16 Number1 , CHAR16 Number2, INT32 *N1 , INT32 *N2) {

    EFI_STATUS Status = Wait(SystemTable, &Number1);

    if (EFI_ERROR(Status)) {
        return Status;
    }

    Status = Wait(SystemTable, &Number2);

    if (EFI_ERROR(Status)) {
        return Status;
    }

    Status = ConvertDigit(Number1, N1);

    if (EFI_ERROR(Status)) {
        return Status;
    }

    Status = ConvertDigit(Number2, N2);

    if (EFI_ERROR(Status)) {
        return Status;
    }

    return EFI_SUCCESS;
}

void ShowResult(EFI_SYSTEM_TABLE *SystemTable, INT32 result){
    Write(SystemTable, L" \r\n");
    Write(SystemTable, L"Result: ");

    if(result < 0) { Write(SystemTable, L"-"); result = result * -1;}

    WriteNumber(SystemTable, result);
}


EFI_STATUS
EFIAPI

UefiMain(
    IN EFI_HANDLE ImageHandle,
    IN EFI_SYSTEM_TABLE *SystemTable
){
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

    Write(SystemTable, L"Calculator\n");

    UINTN TitleRow = 5;
    UINTN FunctionRow = TitleRow + 2;

    Status = SystemTable->ConOut->SetCursorPosition(SystemTable->ConOut, 0, FunctionRow);

    Write(SystemTable, L"Function:\n");

    UINTN OptionRow = FunctionRow + 2;
    UINTN OptionColumn = 5;
  
    Status = SystemTable->ConOut->SetCursorPosition(SystemTable->ConOut, OptionColumn, OptionRow);

    Write(SystemTable, L"[1] Adicao\n");

    UINTN OptionRow1 = OptionRow + 2;
    UINTN OptionColumn1 = 5;

    Status = SystemTable->ConOut->SetCursorPosition(SystemTable->ConOut, OptionColumn1, OptionRow1);

    Write(SystemTable, L"[2] subtração\n");

    UINTN OptionRow2 = OptionRow1 + 2;
    UINTN OptionColumn2 = 5;

    Status = SystemTable->ConOut->SetCursorPosition(SystemTable->ConOut, OptionColumn2, OptionRow2);

    Write(SystemTable, L"[3] multiplicação\n");

    UINTN OptionRow3 = OptionRow2 + 2;
    UINTN OptionColumn3 = 5;

    Status = SystemTable->ConOut->SetCursorPosition(SystemTable->ConOut, OptionColumn3, OptionRow3);

    Write(SystemTable, L"[4] divisão\n");

    UINTN OptionRow4 = OptionRow3 + 2;
    UINTN OptionColumn4 = 1;

    Status = SystemTable->ConOut->SetCursorPosition(SystemTable->ConOut, OptionColumn4, OptionRow4);

    Write(SystemTable, L"> ");

    CHAR16 Key;

    Status = Wait(SystemTable, &Key);

    if (EFI_ERROR(Status)) {
        return Status;
    }

    CHAR16 Tecla[2] = {Key, 0};
    
    Write(SystemTable, Tecla);

    switch (Key) {
        case L'1':
            CHAR16 Number1 , Number2;
            INT32 N1 ,N2;

            Status = ReadDigit(SystemTable, Number1, Number2, &N1 , &N2);

            if (EFI_ERROR(Status)) {
                return Status;
            }

            INT32 result1 = N1 + N2;

            ShowResult(SystemTable, result1);
        break;
        case L'2':
            Status = ReadDigit(SystemTable, Number1, Number2, &N1 , &N2);

            if (EFI_ERROR(Status)) {
                return Status;
            }

            INT32 result2 = N1 - N2;

            ShowResult(SystemTable, result2);
        break;
        case L'3':
            Status = ReadDigit(SystemTable, Number1, Number2, &N1 , &N2);

            if (EFI_ERROR(Status)) {
                return Status;
            }

            INT32 result3 = N1 * N2;

            ShowResult(SystemTable, result3);
        break;
        case L'4':
            Status = ReadDigit(SystemTable, Number1, Number2, &N1 , &N2);

            if (EFI_ERROR(Status)) {
                return Status;
            }

            if(N2 == 0) { break; }

            INT32 result4 = N1 / N2;

            ShowResult(SystemTable, result4);
        break;
            default:
                break;
    }


    return EFI_SUCCESS;
}