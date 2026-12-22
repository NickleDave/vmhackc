#define _GNU_SOURCE  // for asprintf

#include <glob.h>
#include <libgen.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "translate.h"


int isdir(const char* path) {
    struct stat path_stat;
    if (stat(path, &path_stat) != 0) {
        return 0;  // Error or path does not exist
    }
    return S_ISDIR(path_stat.st_mode); // Non-zero if dir; zero otherwise
}


int is_regular_file(const char *path) {
    struct stat path_stat;
    if (stat(path, &path_stat) != 0) {
        return 0;
    }
    return S_ISREG(path_stat.st_mode);
}


int has_vm_extension(const char *path) {
    // `strrchr` function (note two `r`s) to find *last* occurrence of '.'
    const char *dot = strrchr(path, '.');
    // Ensure a dot exists and is not the first character (e.g. '.gitignore')
    if (!dot || dot == path) {
        return 0;
    }
    return strcmp(dot, ".vm") == 0;
}


char* VM_EXT = "*.vm";
char* ASM_EXT = ".asm";


int main(int argc, char* argv[]) {
    if (argc > 3) {
        fprintf(stderr, "Expected usage: VMTranslator --verbose <PATH to .vm file or directory of .vm files>\n");
        exit(EXIT_FAILURE);
    }

    bool verbose = false;
    bool write_init_flag = true;
    // we can make this simpler if we only check when argc == 3
    for (int i = 1; i < argc - 1; i++) {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose = true;
        } else if (strcmp(argv[i], "--no-write-init") == 0) write_init_flag = false;
   }

   char* in_path = argv[argc - 1];
   int in_path_len = strlen(in_path);
   char* in_path_copy = strdup(in_path);
   char** vm_paths;
   int num_vm_paths;
   char* out_path;
   int c;

   // ---- if `in_path` is a directory ---------------------------------------------------------------
   if (isdir(in_path)) {
        // ---- glob for .vm files ----------------------------------------------------------------------
        // add "/" to end of `in_path` if it's not there already
        if (in_path[in_path_len - 1] != '/') {
            char* in_path_tmp = malloc(in_path_len + 1);
            if (in_path_tmp == NULL)  {
                fprintf(stderr, "malloc allocation failure");
                exit(EXIT_FAILURE);
            }
            strcpy(in_path_tmp, in_path);
            strcat(in_path_tmp, "/");
            in_path = in_path_tmp;
            in_path_len += 1;
        }

        glob_t glob_struct;
        char* glob_pattern = malloc(in_path_len + strlen(VM_EXT) + 1);
        if (glob_pattern == NULL) {
            fprintf(stderr, "malloc allocation failure");
            exit(EXIT_FAILURE);
        }
        strcpy(glob_pattern, in_path);
        strcat(glob_pattern, VM_EXT);
        int ret = glob(glob_pattern, 0, NULL, &glob_struct);
        if (ret != 0) {
            if (ret == GLOB_NOMATCH)
                fprintf(stderr, "No .vm files found in directory: %s\n", in_path);
            else
                fprintf(stderr, "Glob error on directory: %s\n", in_path);
            exit(EXIT_FAILURE);
        }
        vm_paths = glob_struct.gl_pathv;
        num_vm_paths = glob_struct.gl_pathc;

        // ---- construct `out_path` --------------------------------------------------------------------
        // as: in_path / in_path_basename + ".vm": e.g., `./tests/data/Fib/" -> "./tests/data/Fib/Fib.asm"
        out_path = strdup(in_path);
        strcat(out_path, basename(strdup(out_path)));
        strcat(out_path, ASM_EXT);
    } else {  // ---- if `in_path` is not a dir, but a file ---------------------------------------------
        if (! is_regular_file(in_path)) {
            fprintf(stderr, "Path not found or is not a regular file: %s\n", in_path);
            exit(EXIT_FAILURE);
        }
        int is_vm_file = has_vm_extension(in_path);
        if (! is_vm_file) {
            fprintf(stderr, "Path does not have a .vm extension: %s\n", in_path);
        }
        vm_paths = malloc(1 * sizeof(char *));
        vm_paths[0] = in_path;
        num_vm_paths = 1;

        // ---- construct `out_path` --------------------------------------------------------------------
        char* name_without_ext = basename(strdup(in_path));
        // we already checked above this is a path that ends with '.vm'
        // so we can just go ahead and find the dot to remove the extension
        char* dot = strrchr(name_without_ext, '.');
        *dot = '\0';
        c = asprintf(
            &out_path,
            "%s/%s%s",
            dirname(strdup(in_path)),
            name_without_ext,
            ASM_EXT
        );
    }

    if (verbose) {
        puts("Found the following files:");
        for (int vm_path_num = 0; vm_path_num < num_vm_paths; vm_path_num++) {
            fprintf(stdout, ".vm path %d: %s\n", vm_path_num, vm_paths[vm_path_num]);
        }
    }

    printf("Translating %d .vm files\n", num_vm_paths);
    translate(vm_paths, num_vm_paths, out_path, write_init_flag);

    // free all the things
    free(in_path_copy);
    free(vm_paths);
    
    return EXIT_SUCCESS;
}
