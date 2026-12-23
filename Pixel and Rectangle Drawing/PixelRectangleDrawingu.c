#include <Uefi.h>
#include <Protocol/GraphicsOutput.h>

VOID Resolution(EFI_GRAPHICS_OUTPUT_PROTOCOL *video, UINT32 *Width, UINT32 *Height)
{
    *Width = video->Mode->Info->HorizontalResolution;
    *Height = video->Mode->Info->VerticalResolution;
}

EFI_STATUS GetVideo(EFI_BOOT_SERVICES *bs, EFI_GRAPHICS_OUTPUT_PROTOCOL **video)
{
    EFI_GUID id = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    return bs->LocateProtocol(&id, NULL, (VOID **)video);
}

EFI_STATUS DrawRectangle(EFI_GRAPHICS_OUTPUT_PROTOCOL *video, UINTN x, UINTN y, UINTN Width, UINTN Height, EFI_GRAPHICS_OUTPUT_BLT_PIXEL Color)
{
    return video->Blt(video, &Color, EfiBltVideoFill, 0, 0, x, y, Width, Height, 0);
}

EFI_STATUS ClearScreen(EFI_GRAPHICS_OUTPUT_PROTOCOL *video, UINTN Width, UINTN Height)
{
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL Black = {0, 0, 0, 0};
    return DrawRectangle(video, 0, 0, Width, Height, Black);
}

EFI_STATUS Delay(EFI_BOOT_SERVICES *bs, UINTN Microseconds)
{
    return bs->Stall(Microseconds);
}

VOID DrawCharacter(EFI_GRAPHICS_OUTPUT_PROTOCOL *Video,UINTN x,UINTN y,UINT8 Character[7][5],EFI_GRAPHICS_OUTPUT_BLT_PIXEL Color)
{
    for (UINTN Row = 0; Row < 7; Row++)
    {
        for (UINTN Col = 0; Col < 5; Col++)
        {
            if (Character[Row][Col] == 1)
            {
                DrawRectangle(Video, x + Col * 3, y + Row * 3, 3, 3, Color);
            }
        }
    }
}

typedef struct
{
    UINTN x;
    UINTN y;
    UINTN Speed;
} MATRIX_LETTER;

VOID DrawTrail(EFI_GRAPHICS_OUTPUT_PROTOCOL *Video, MATRIX_LETTER Letter, UINT8 Character[7][5], BOOLEAN Erase)
{
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL Green = {0, 255, 0, 0};
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL MediumGreen = {0, 120, 0, 0};
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL DarkGreen = {0, 40, 0, 0};
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL Black = {0, 0, 0, 0};

    DrawCharacter(Video, Letter.x, Letter.y, Character, Erase ? Black : Green);

    if (Letter.y >= 25)
    {
        DrawCharacter(Video, Letter.x, Letter.y - 25, Character, Erase ? Black : MediumGreen);
    }

    if (Letter.y >= 50)
    {
        DrawCharacter(Video, Letter.x, Letter.y - 50, Character, Erase ? Black : DarkGreen);
    }
}

UINT32 Random(UINT32 *Seed, UINT32 Max)
{
    *Seed = (*Seed * 1664525U) + 1013904223U;

    if (Max == 0)
    {
        return 0;
    }

    return *Seed % Max;
}

UINT8 (*GetCharacter(UINTN Index))[5]
{
    static UINT8 Characters[4][7][5] =
    {
        {
            {0,1,1,1,0},
            {1,0,0,0,1},
            {1,0,0,0,1},
            {1,1,1,1,1},
            {1,0,0,0,1},
            {1,0,0,0,1},
            {1,0,0,0,1}
        },
        {
            {1,1,1,1,0},
            {1,0,0,0,1},
            {1,0,0,0,1},
            {1,1,1,1,0},
            {1,0,0,0,1},
            {1,0,0,0,1},
            {1,1,1,1,0}
        },
        {
            {0,1,1,1,0},
            {1,0,0,0,1},
            {1,0,0,0,1},
            {1,0,0,0,1},
            {1,0,0,0,1},
            {1,0,0,0,1},
            {0,1,1,1,0}
        },
        {
            {0,0,1,0,0},
            {0,1,1,0,0},
            {0,0,1,0,0},
            {0,0,1,0,0},
            {0,0,1,0,0},
            {0,0,1,0,0},
            {0,1,1,1,0}
        }
    };

    return Characters[Index % 4];
}

UINTN InitializeLetters(MATRIX_LETTER *Letters, UINTN Capacity, UINTN Width, UINTN Height, UINT32 *Seed)
{
    if (Width < 15 || Height < 21)
    {
        return 0;
    }

    UINTN Count = (Width - 15) / 25 + 1;

    if (Count > Capacity)
    {
        Count = Capacity;
    }

    for (UINTN i = 0; i < Count; i++)
    {
        Letters[i].x = i * 25;
        Letters[i].y = Random(Seed, Height - 20);
        Letters[i].Speed = 2 + Random(Seed, 10);
    }

    return Count;
}

EFI_STATUS
EFIAPI

UefiMain(
    IN EFI_HANDLE        ImageHandle,
    IN EFI_SYSTEM_TABLE  *SystemTable
) {
    EFI_GRAPHICS_OUTPUT_PROTOCOL *Video = NULL;
    UINT32 Width = 0;
    UINT32 Height = 0;
    UINT32 Seed = 12345;
    EFI_INPUT_KEY Key;
    EFI_TIME Time;

    EFI_STATUS Status = GetVideo(SystemTable->BootServices, &Video);
    if(EFI_ERROR(Status))
    {
        return Status;
    }

    Resolution(Video, &Width, &Height);

    if (Width < 15 || Height < 21)
    {
        return EFI_UNSUPPORTED;
    }

    if (SystemTable->RuntimeServices->GetTime(&Time, NULL) == EFI_SUCCESS)
    {
        Seed = Time.Hour * 3600U + Time.Minute * 60U + Time.Second;
    }

    ClearScreen(Video, Width, Height);

    MATRIX_LETTER Letters[200];
    UINTN CharacterIndex[200];

    UINTN Count = InitializeLetters(Letters, 200, Width, Height, &Seed);

    for (UINTN i = 0; i < Count; i++)
    {
        CharacterIndex[i] = Random(&Seed, 4);
    }

    while (TRUE)
    {
        for (UINTN i = 0; i < Count; i++)
        {
            DrawTrail(Video, Letters[i], GetCharacter(CharacterIndex[i]), FALSE);
        }

        Delay(SystemTable->BootServices, 50000);

        for (UINTN i = 0; i < Count; i++)
        {
            DrawTrail(Video, Letters[i], GetCharacter(CharacterIndex[i]), TRUE);

            Letters[i].y += Letters[i].Speed;

            if (Letters[i].y + 21 > Height)
            {
                Letters[i].y = 0;
                Letters[i].Speed = 2 + Random(&Seed, 10);
                CharacterIndex[i] = Random(&Seed, 4);
            }
        }

        if (SystemTable->ConIn->ReadKeyStroke(SystemTable->ConIn, &Key) == EFI_SUCCESS)
        {
            break;
        }
    }

    ClearScreen(Video, Width, Height);

    return EFI_SUCCESS;
}