#ifndef ANOVINE_H
#define ANOVINE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_LINE 1024
#define MAX_FUNCS 100
#define MAX_FUNC_NAME 64
#define MAX_MODULE_NAME 64
#define MAX_FUNC_BODY 4096
#define MAX_CALLSTACK 50

typedef struct {
    char name[MAX_FUNC_NAME];
    char module[MAX_MODULE_NAME]; // Module name
    char body[MAX_FUNC_BODY];
} AnovineFunc;

static AnovineFunc functions[MAX_FUNCS];
static int func_count = 0;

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

/* ============== FORWARD DECLARATIONS ============== */
static void call_function(const char* name, const char* module);
static void run_anovine_file(const char* filename, const char* module_name);

/* ================= EXECUTION ================= */

static void execute_line(char* tline, const char* current_module) {

    /* ===== call function ===== */
    if(strncmp(tline,"call ",5)==0){
        char fname[256], modname[128];
        if(sscanf(tline,"call %255s from (%127[^)])",fname,modname)==2){
            call_function(fname, modname);
        } else {
            call_function(tline+5, current_module); // call within current module or global
        }
    }

    /* ===== IO.Print ===== */
    else if(strstr(tline,"IO.Print=")){
        char msg[512];
        sscanf(tline,"IO.Print=\"%[^\"]",msg);
        printf("%s\n",msg);
    }

    /* ===== require(module.anh) ===== */
    else if(strncmp(tline,"require(",8)==0){
        char module[256];
        if(sscanf(tline,"require(\"%255[^\"]\")",module)==1){
            if(strstr(module,".anh")==NULL)
                strcat(module,".anh");
            run_anovine_file(module,module);
        } else {
            print_callstack("Invalid require syntax.");
        }
    }
}

/* ================= FUNCTION ================= */

static void call_function(const char* name, const char* module) {
    push_stack(name);
    for(int i=0;i<func_count;i++){
        if(strcmp(functions[i].name,name)==0 &&
           ((module==NULL) || strcmp(functions[i].module,module)==0)){
            char* copy = strdup(functions[i].body);
            char* line = strtok(copy,"\n");
            while(line){
                execute_line(trim(line), functions[i].module);
                line = strtok(NULL,"\n");
            }
            free(copy);
            pop_stack();
            return;
        }
    }
    print_callstack("Function not found in module.");
    pop_stack();
}

/* ================= FILE RUNNER ================= */

static void run_anovine_file(const char* filename, const char* module_name){
    FILE* file = fopen(filename,"r");
    if(!file){
        print_callstack("Cannot open file.");
        return;
    }

    char line[MAX_LINE];
    char current_func[MAX_FUNC_NAME];
    int in_function = 0;

    while(fgets(line,sizeof(line),file)){
        char* tline = trim(line);

        /* ===== automatically register top-level lines as functions ===== */
        if(!in_function && strlen(tline)>0){
            strcpy(current_func,tline); // function name = line itself
            functions[func_count].body[0]='\0';
            strcpy(functions[func_count].name,current_func);
            strcpy(functions[func_count].module,module_name?module_name:"");
            in_function = 1;
            continue;
        }

        /* Collect function body until end() */
        if(in_function){
            if(strstr(tline,"end()")){
                func_count++;
                in_function = 0;
            } else {
                strcat(functions[func_count].body,line);
            }
        } else {
            execute_line(tline,module_name);
        }
    }

    fclose(file);
}

#endif
