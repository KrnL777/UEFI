#include <Uefi.h> /* = 
    EFI_STATUS
*/
#include <Library/UefiLib.h> /* = 
    Print()
*/

EFI_STATUS /* = 
    EFI_SUCCESS
*/

EFIAPI // Indicates the calling convention used by UEFI
UefiMain( // UEFI app entry point
    IN EFI_HANDLE ImageHandle, 
    IN EFI_SYSTEM_TABLE *SystemTable 
)
{
    Print(L"Hello World By UEFI :)\n"); // Prints the message to the UEFI console.
    return EFI_SUCCESS; // Returns success to the firmware.
}
