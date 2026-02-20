#include "Anovine.h"

#define YELLOW "\033[33m"
#define BLUE   "\033[34m"
#define RESET  "\033[0m"

void print_help(const char* program_name){
    printf(BLUE);
    printf("Anovine Programming Language Compiler v1.0\n\n");
    printf("Usage:\n");
    printf("  %s script.anv        Compile and run a script\n", program_name);
    printf("Description:\n");
    printf("  Anovine is a lightweight scripting language\n");
    printf("  supporting classes, functions, and call stacks.\n");
    printf(RESET);
}

int main(int argc, char* argv[]) {

    /* ===== No script provided ===== */
    if(argc == 1){
        printf(YELLOW "No script loaded!\n");
        printf("Use: anovine script.anv to start the script\n\n" RESET);

        print_help(argv[0]);  // Automatically show help in blue
        return 0;
    }

    /* ===== Help Command ===== */
    if(strcmp(argv[1], "--help") == 0){
        print_help(argv[0]);
        return 0;
    }

    /* ===== Validate extension ===== */
    char* filename = argv[1];
    char* ext = strrchr(filename, '.');

    if(!ext || strcmp(ext, ".anv") != 0){
        printf("Error: Invalid file type. Only .anv files are supported.\n");
        return 1;
    }

    /* ===== Run Script ===== */
    run_anovine_file(filename);

    return 0;
}
