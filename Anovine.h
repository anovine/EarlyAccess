#ifndef ANOVINE_H
#define ANOVINE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_LINE 1024
#define MAX_FUNCS 100
#define MAX_FUNC_NAME 64
#define MAX_FUNC_BODY 4096
#define MAX_CLASSES 50
#define MAX_CLASS_NAME 64
#define MAX_CLASS_BODY 8192
#define MAX_CALLSTACK 50

typedef struct {
    char name[MAX_CLASS_NAME];
    char body[MAX_CLASS_BODY];
} AnovineClass;

typedef struct {
    char name[MAX_FUNC_NAME];
    char body[MAX_FUNC_BODY];
} AnovineFunc;

static AnovineFunc functions[MAX_FUNCS];
static int func_count = 0;

static AnovineClass classes[MAX_CLASSES];
static int class_count = 0;

static char callstack[MAX_CALLSTACK][128];
static int callstack_level = 0;

/* ================= CORE UTILITIES ================= */

static char* trim(char* str) {
    while(*str==' ' || *str=='\t') str++;
    char* end = str + strlen(str) - 1;
    while(end > str && (*end==' '||*end=='\t'||*end=='\n')) *end-- = '\0';
    return str;
}

static void push_stack(const char* name) {
    if(callstack_level < MAX_CALLSTACK)
        strncpy(callstack[callstack_level++], name, 127);
}

static void pop_stack() {
    if(callstack_level > 0) callstack_level--;
}

static void print_callstack(const char* message) {
    printf("Call Stack At:\n");
    for(int i = callstack_level-1; i >= 0; i--)
        printf("    %s\n", callstack[i]);
    printf("Error: %s\n", message);
}

static void check_incorrect_language(const char* line) {
    char buffer[MAX_LINE];
    strcpy(buffer, line);
    char* tline = trim(buffer);
    if(strlen(tline)==0) return;

    if(strncmp(tline,"def ",4)==0)
        { print_callstack("This is Python and not Anovine."); exit(1); }
    if(strncmp(tline,"class ",6)==0)
        { print_callstack("This is Java/C# and not Anovine."); exit(1); }
    if(strstr(tline,"Console.WriteLine("))
        { print_callstack("This is C# and not Anovine."); exit(1); }
    if(strstr(tline,"System.out.println("))
        { print_callstack("This is Java and not Anovine."); exit(1); }
    if(strstr(tline,"function "))
        { print_callstack("This is JavaScript and not Anovine."); exit(1); }
}

/* ============== FORWARD DECLARATIONS ============== */
static void call_function(const char* name);
static void start_class(const char* name);

/* ================= EXECUTION ================= */

static void execute_line(char* tline) {

    /* ===== call function ===== */
    if(strncmp(tline,"call ",5)==0){
        char fname[256];
        sscanf(tline,"call %s",fname);
        call_function(fname);
    }

    /* ===== StartClass ===== */
    else if(strncmp(tline,"StartClass ",11)==0){
        char cls[128];
        sscanf(tline,"StartClass %127s",cls);
        start_class(cls);
    }

    /* ===== IO.Print ===== */
    else if(strstr(tline,"IO.Print=")){
        char msg[512];
        sscanf(tline,"IO.Print=\"%[^\"]",msg);
        printf("%s\n",msg);
    }

    /* ===== StartProcess ===== */
    else if(strncmp(tline,"StartProcess=",13)==0){
        char process[512];
        if(sscanf(tline,"StartProcess=\"%511[^\"]\"",process)==1){

            // Determine if user provided full path
            int has_path = strchr(process,'\\') != NULL || strchr(process,'/') != NULL;
            if(has_path){
                struct stat path_stat;
                if(stat(process,&path_stat)==0){
                    if(S_ISDIR(path_stat.st_mode)){
                        print_callstack("This is a folder, not an executable.");
                        return;
                    }
                } else {
                    print_callstack("Executable not found at full path.");
                    return;
                }
            }

            // Launch process using system()
            int ret = system(process);
            if(ret != 0){
                print_callstack("Failed to start the process. Make sure it is an executable.");
            }

        } else {
            print_callstack("Invalid StartProcess syntax.");
        }
    }
}

/* ================= FUNCTION ================= */

static void call_function(const char* name) {
    push_stack(name);
    for(int i=0;i<func_count;i++) {
        if(strcmp(functions[i].name,name)==0) {
            char* copy = strdup(functions[i].body);
            char* line = strtok(copy,"\n");
            while(line){
                check_incorrect_language(line);
                execute_line(trim(line));
                line = strtok(NULL,"\n");
            }
            free(copy);
            pop_stack();
            return;
        }
    }
    print_callstack("Function not found.");
    pop_stack();
}

/* ================= CLASS ================= */

static void start_class(const char* name) {
    push_stack(name);
    for(int i=0;i<class_count;i++) {
        if(strcmp(classes[i].name,name)==0) {
            char* copy = strdup(classes[i].body);
            char* line = strtok(copy,"\n");
            while(line){
                check_incorrect_language(line);
                execute_line(trim(line));
                line = strtok(NULL,"\n");
            }
            free(copy);
            pop_stack();
            return;
        }
    }
    print_callstack("Class not found.");
    pop_stack();
}

/* ================= FILE RUNNER ================= */

static void run_anovine_file(const char* filename) {
    push_stack(filename);

    FILE* file = fopen(filename,"r");
    if(!file){
        print_callstack("Cannot open .anv file.");
        pop_stack();
        return;
    }

    char line[MAX_LINE];

    while(fgets(line,sizeof(line),file)){
        check_incorrect_language(line);
        char* tline = trim(line);

        if(strncmp(tline,"bytes.",6)==0){
            char cname[64];
            sscanf(tline,"bytes.%s",cname);
            strcpy(classes[class_count].name,cname);
            classes[class_count].body[0]='\0';

            while(fgets(line,sizeof(line),file)){
                if(strstr(line,"end()")) break;
                strcat(classes[class_count].body,line);
            }
            class_count++;
        }
        else if(strncmp(tline,"global ",7)==0){
            char fname[64];
            sscanf(tline,"global %s",fname);
            strcpy(functions[func_count].name,fname);
            functions[func_count].body[0]='\0';

            while(fgets(line,sizeof(line),file)){
                if(strstr(line,"end()")) break;
                strcat(functions[func_count].body,line);
            }
            func_count++;
        }
        else{
            execute_line(tline);
        }
    }

    fclose(file);
    pop_stack();
}

#endif