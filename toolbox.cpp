#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Print menu if args are empty
void print_help(const char* program_name) {
    printf("Usage: %s <file_path> <xor_key>\n", program_name);
    printf("Encrypts the specified file using the provided XOR key and saves the encrypted file with '_encrypted.bin' suffix.\n");
    printf("\nArguments:\n");
    printf("  <file_path>  Path to the file to be encrypted.\n");
    printf("  <xor_key>    XOR key to use for encryption.\n");
}

// Start of main
int main(int argc, char* argv[]) {
    printf("Program started. Argument count: %d\n", argc); // Debug print

    if (argc != 3) {
        printf("Incorrect number of arguments.\n"); // Debug print
        print_help(argv[0]);
        return 1;
    }

    const char* filePath = argv[1];
    const char* xorKey = argv[2];

    // Read the payload from the file
    HANDLE hFile = CreateFileA(filePath, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        printf("Failed to open file: %s\n", filePath);
        return 1;
    }

    // Get file size
    DWORD fileSize = GetFileSize(hFile, NULL);
    if (fileSize == INVALID_FILE_SIZE) {
        printf("Failed to get file size: %s\n", filePath);
        CloseHandle(hFile);
        return 1;
    }

    // Allocate buffer for payload
    char* buffer = (char*)malloc(fileSize);
    if (buffer == NULL) {
        printf("Failed to allocate memory.\n");
        CloseHandle(hFile);
        return 1;
    }

    // Read file into buffer
    DWORD bytesRead;
    if (!ReadFile(hFile, buffer, fileSize, &bytesRead, NULL) || bytesRead != fileSize) {
        printf("Failed to read file: %s\n", filePath);
        free(buffer);
        CloseHandle(hFile);
        return 1;
    }

    // Close the file
    CloseHandle(hFile);

    // Encrypt the payload using XOR
    size_t key_len = strlen(xorKey);
    for (size_t i = 0; i < fileSize; i++) {
        buffer[i] ^= xorKey[i % key_len];
    }

    // Create the new file name with "_encrypted.bin" suffix
    char newFileName[MAX_PATH];
    snprintf(newFileName, MAX_PATH, "%s_encrypted.bin", filePath);

    // Write the encrypted payload to a new file
    HANDLE hEncFile = CreateFileA(newFileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hEncFile == INVALID_HANDLE_VALUE) {
        printf("Failed to create encrypted file: %s\n", newFileName);
        free(buffer);
        return 1;
    }

    DWORD bytesWritten;
    if (!WriteFile(hEncFile, buffer, fileSize, &bytesWritten, NULL) || bytesWritten != fileSize) {
        printf("Failed to write to encrypted file: %s\n", newFileName);
        free(buffer);
        CloseHandle(hEncFile);
        return 1;
    }

    // Close the encrypted file
    CloseHandle(hEncFile);

    // Clean up
    free(buffer);

    printf("File encrypted and saved as %s\n", newFileName);

    return 0;
}
/*
int main(int argc, char* argv[]) {


    const char* filePath = argv[1];
    const char* xorKey = argv[2];

    // Read the payload from the file
    HANDLE hFile = CreateFileA(filePath, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

    // Get file size
    DWORD fileSize = GetFileSize(hFile, NULL);

    // Allocate buffer for payload
    char* buffer = (char*)malloc(fileSize);

    // Read file into buffer
    DWORD bytesRead;
    ReadFile(hFile, buffer, fileSize, &bytesRead, NULL);

    // Close the file
    CloseHandle(hFile);

    // Encrypt the payload using XOR
    xor_encrypt_decrypt(buffer, fileSize, xorKey);

    // Create the new file name with "_encrypted.bin" suffix
    char newFileName[MAX_PATH];
    snprintf(newFileName, MAX_PATH, "%s_encrypted.bin", filePath);

    // Write the encrypted payload to a new file
    HANDLE hEncFile = CreateFileA(newFileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD bytesWritten;
    WriteFile(hEncFile, buffer, fileSize, &bytesWritten, NULL);
    CloseHandle(hEncFile);

    // Clean up
    free(buffer);

    printf("File encrypted and saved as %s\n", newFileName);

    return 0;
}
*/