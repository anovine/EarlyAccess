#ifndef ANH_H
#define ANH_H

#include "anovine.h"  // Use existing Anovine interpreter
#include <stdbool.h>

#define MAX_MODULES 50

// Keep track of loaded modules
static char loaded_modules[MAX_MODULES][128];
static int loaded_count = 0;

// Check if module is already loaded
static bool module_loaded(const char* name) {
    for(int i=0;i<loaded_count;i++){
        if(strcmp(loaded_modules[i], name)==0)
            return true;
    }
    return false;
}

// Require/import module
static void require(const char* module_name){
    if(module_loaded(module_name)){
        // Module already loaded, skip
        return;
    }

    char filename[256];
    snprintf(filename, sizeof(filename), "%s.anh", module_name);

    FILE* f = fopen(filename,"r");
    if(!f){
        char err[256];
        snprintf(err,sizeof(err),"Cannot load module '%s'",module_name);
        print_callstack(err);
        return;
    }
    fclose(f);

    // Run the module (it’s basically an Anovine file)
    run_anovine_file(filename);

    // Mark as loaded
    if(loaded_count < MAX_MODULES){
        strncpy(loaded_modules[loaded_count++], module_name, 127);
    }
}

#endif
